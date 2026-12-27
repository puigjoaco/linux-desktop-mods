// The nested compositor's fake keyboard does not exist in /dev/input. Mask the live user's held modifiers,
// or model Ctrl+Alt held on a test keyboard. Evdev writes are denied or forwarded to the test's fake-input FIFO.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <linux/input.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <fcntl.h>
#include <stdio.h>

static void save_barrier(void) {
    // A deterministic disk barrier verifies that the wheel keeps animating during persistence.
    const char *gate = getenv("QRO_STACK_SAVE_GATE");
    const char *display = getenv("WAYLAND_DISPLAY");
    if (gate && display && strncmp(display, "qro-stack-test-", 15) == 0)
        for (int i = 0; i < 500 && access(gate, F_OK) == 0; ++i) usleep(10000);
}
int fsync(int fd) {
    save_barrier();
    int (*real_fsync)(int) = dlsym(RTLD_NEXT, "fsync");
    return real_fsync(fd);
}
int fdatasync(int fd) {
    save_barrier();
    int (*real_fdatasync)(int) = dlsym(RTLD_NEXT, "fdatasync");
    return real_fdatasync(fd);
}

int deflate(void *stream, int flush) {
    // While the gate exists, every row of a PNG takes 4 ms more, as on a slow or busy machine.
    const char *gate = getenv("QRO_STACK_SLOW_GATE");
    if (gate && access(gate, F_OK) == 0) usleep(4000);
    int (*real_deflate)(void *, int) = dlsym(RTLD_NEXT, "deflate");
    return real_deflate(stream, flush);
}

int ioctl(int fd, unsigned long request, ...) {
    va_list arguments;
    va_start(arguments, request);
    void *argument = va_arg(arguments, void *);
    va_end(arguments);
    const char *display = getenv("WAYLAND_DISPLAY");
    if (_IOC_TYPE(request) == 'E' && _IOC_NR(request) == _IOC_NR(EVIOCGKEY(1)) &&
        display && strncmp(display, "qro-stack-test-", 15) == 0) {
        memset(argument, 0, _IOC_SIZE(request));
        const char *held = getenv("QRO_STACK_HELD_GATE");
        if (held && access(held, F_OK) == 0 && _IOC_SIZE(request) > KEY_LEFTALT / 8) {
            unsigned char *bits = argument;
            bits[KEY_LEFTCTRL / 8] |= 1U << (KEY_LEFTCTRL % 8);
            bits[KEY_LEFTALT / 8] |= 1U << (KEY_LEFTALT % 8);
        }
        return 0;
    }
    int (*real_ioctl)(int, unsigned long, ...) = dlsym(RTLD_NEXT, "ioctl");
    return real_ioctl(fd, request, argument);
}

ssize_t write(int fd, const void *buffer, size_t count) {
    // The isolated daemon must never write keys into the live desktop's /dev/input devices (char major 13).
    const char *display = getenv("WAYLAND_DISPLAY");
    struct stat info;
    ssize_t (*real_write)(int, const void *, size_t) = dlsym(RTLD_NEXT, "write");
    if (display && strncmp(display, "qro-stack-test-", 15) == 0 && fstat(fd, &info) == 0 && S_ISCHR(info.st_mode)
        && major(info.st_rdev) == 13) {
        // Held-modifier tests forward the batch to that test's persistent fake keyboard, never to evdev.
        const char *path = getenv("QRO_STACK_INPUT_FIFO");
        const int pipe = path ? open(path, O_WRONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW) : -1;
        if (pipe >= 0) {
            struct stat target;
            char batch[4096];
            size_t size = 0;
            const struct input_event *events = buffer;
            int ok = fstat(pipe, &target) == 0 && S_ISFIFO(target.st_mode) && target.st_uid == getuid()
                && count % sizeof(*events) == 0;
            for (size_t i = 0; ok && i < count / sizeof(*events); ++i) {
                if (events[i].type != EV_KEY) continue;
                int length = snprintf(batch + size, sizeof(batch) - size, "%u:%d ", events[i].code, events[i].value);
                if (length < 0 || (size_t)length >= sizeof(batch) - size - 1) ok = 0;
                else size += length;
            }
            if (ok) { batch[size++] = '\n'; ok = real_write(pipe, batch, size) == (ssize_t)size; }
            close(pipe);
            if (ok) return count;
        }
        errno = EPERM;
        return -1;
    }
    return real_write(fd, buffer, count);
}
