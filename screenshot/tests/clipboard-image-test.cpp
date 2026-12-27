#include "../clipboard-image.h"
#include <QRandomGenerator>
#include <QTest>

class ClipboardImageTest final : public QObject {
    Q_OBJECT
    static QByteArray collect(const QImage &image, const QString &format, QList<qsizetype> *blocks = nullptr) {
        QByteArray bytes;
        int completed = 0;
        const bool ok = ClipboardImage::encode(image, format, [&](const QByteArray &block, bool complete) {
            bytes += block;
            completed += complete;
            if (blocks) *blocks << block.size();
        });
        return ok && completed == 1 ? bytes : QByteArray();
    }
private slots:
    void offersEveryFormatOfKSystemClipboard() {
        const QStringList formats = ClipboardImage::offeredFormats();
        // Klipper keeps an image offered with the marker even when image history is off, and skips offers above 50 formats.
        QCOMPARE(formats.first(3), (QStringList{QStringLiteral("application/x-qt-image"), QStringLiteral("x-kde-force-image-copy"), QStringLiteral("image/png")}));
        for (const auto &type : QImageWriter::supportedImageFormats()) QVERIFY(formats.contains(QStringLiteral("image/") + QString::fromLatin1(type)));
        QCOMPARE(QSet<QString>(formats.begin(), formats.end()).size(), formats.size());
        QVERIFY(formats.size() <= 50);
    }
    void opaqueDesktopLosesOnlyItsAlphaChannel() {
        QImage image(301, 203, QImage::Format_ARGB32_Premultiplied);
        for (int y = 0; y < image.height(); ++y)
            for (int x = 0; x < image.width(); ++x) image.setPixel(x, y, qRgb(x * 7, y * 5, x ^ y));
        const QImage decoded = QImage::fromData(collect(image, ClipboardImage::png), "PNG");
        QVERIFY(!decoded.hasAlphaChannel());
        QCOMPARE(decoded.convertToFormat(QImage::Format_RGB32), image.convertToFormat(QImage::Format_RGB32));
        // One see-through pixel, as between monitors of different height, keeps the channel.
        image.setPixel(300, 202, 0);
        const QImage translucent = QImage::fromData(collect(image, ClipboardImage::png), "PNG");
        QVERIFY(translucent.hasAlphaChannel());
        QCOMPARE(translucent.convertToFormat(QImage::Format_ARGB32), image.convertToFormat(QImage::Format_ARGB32));
    }
    void pngArrivesWhileItIsEncoded() {
        QImage noise(1200, 900, QImage::Format_RGB32);
        for (int y = 0; y < noise.height(); ++y)
            for (int x = 0; x < noise.width(); ++x) noise.setPixel(x, y, QRandomGenerator::global()->generate() | 0xff000000);
        QList<qsizetype> blocks;
        const QByteArray bytes = collect(noise, ClipboardImage::png, &blocks);
        QVERIFY(blocks.size() > 10);
        QVERIFY(std::all_of(blocks.cbegin(), blocks.cend(), [](qsizetype size) { return size < 200000; }));
        QCOMPARE(QImage::fromData(bytes, "PNG").convertToFormat(QImage::Format_RGB32), noise);
    }
    void otherEncodingsStayAvailable() {
        QImage image(40, 30, QImage::Format_ARGB32_Premultiplied);
        image.fill(qRgb(10, 200, 30));
        const QImage decoded = QImage::fromData(collect(image, QStringLiteral("image/bmp")), "BMP");
        QCOMPARE(decoded.convertToFormat(QImage::Format_RGB32), image.convertToFormat(QImage::Format_RGB32));
        QVERIFY(collect(image, QStringLiteral("image/unknown")).isEmpty());
    }
};

QTEST_GUILESS_MAIN(ClipboardImageTest)
#include "clipboard-image-test.moc"
