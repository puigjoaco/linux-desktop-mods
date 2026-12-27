// Clipboard formats and encoders for screenshots; no desktop/session dependencies.
#pragma once

#include <QBuffer>
#include <QElapsedTimer>
#include <QImage>
#include <QImageWriter>
#include <QStringList>
#include <functional>
#include <utility>

namespace ClipboardImage {

inline const QString png = QStringLiteral("image/png");
inline const QString qtImage = QStringLiteral("application/x-qt-image");
// Like Spectacle, explicitly copied screenshots belong in Klipper even with its default IgnoreImages=true. Klipper
// tests the presence of this format; it has no payload.
inline const QString historyMarker = QStringLiteral("x-kde-force-image-copy");

// The formats KSystemClipboard offers for an image: Qt's own type, the marker and every encoding Qt writes, PNG first.
inline const QStringList &offeredFormats() {
    static const QStringList formats = [] {
        QStringList result{qtImage, historyMarker, png};
        for (const QByteArray &type : QImageWriter::supportedImageFormats()) {
            const QString format = QStringLiteral("image/") + QString::fromLatin1(type.toLower());
            if (!result.contains(format)) result << format;
        }
        return result;
    }();
    return formats;
}

// Receives encoded bytes in order, on the encoding thread; complete marks the last block.
using Deliver = std::function<void(const QByteArray &block, bool complete)>;

// Passes on what Qt has compressed so far instead of holding it until the image is finished.
class BlockDevice final : public QIODevice {
public:
    explicit BlockDevice(const Deliver &deliver) : deliver(deliver) { open(QIODevice::WriteOnly | QIODevice::Unbuffered); sinceBlock.start(); }
    bool isSequential() const override { return true; }
    void finish() { deliver(block, true); }
protected:
    qint64 readData(char *, qint64) override { return -1; }
    qint64 writeData(const char *data, qint64 size) override {
        block.append(data, size);
        if (block.size() >= 65536 || sinceBlock.elapsed() >= 50) { deliver(std::exchange(block, {}), false); sinceBlock.restart(); }
        return size;
    }
private:
    const Deliver &deliver;
    QByteArray block;
    QElapsedTimer sinceBlock;
};

inline bool opaque(const QImage &image) {
    if (image.format() != QImage::Format_ARGB32_Premultiplied && image.format() != QImage::Format_ARGB32) return false;
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        QRgb alpha = 0xff000000;
        for (int x = 0; x < image.width(); ++x) alpha &= line[x];
        if (alpha != 0xff000000) return false;
    }
    return true;
}

// PNG arrives in blocks while Qt compresses it: Klipper, for one, blocks its shell and drops a capture whose owner
// sends nothing for a second. zlib level 2 (Qt's quality 70) without the unused alpha channel of a desktop takes a
// fifth of the time of Qt's defaults for files 4–8 % larger. Other encoders may need to seek, so they
// deliver one block.
inline bool encode(const QImage &image, const QString &format, const Deliver &deliver) {
    if (format == png) {
        const QImage pixels = opaque(image) ? QImage(image.constBits(), image.width(), image.height(), image.bytesPerLine(), QImage::Format_RGB32) : image;
        BlockDevice device(deliver);
        const bool ok = pixels.save(&device, "PNG", 70);
        device.finish();
        return ok;
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    const bool ok = image.save(&buffer, format.mid(6).toLatin1().constData());
    deliver(bytes, true);
    return ok;
}

} // namespace ClipboardImage
