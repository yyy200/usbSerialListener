// serial_read.c — macOS serial port reader (POSIX/termios)
// Usage: ./serial_read /dev/tty.usbserial-XXXX 115200

#define _XOPEN_SOURCE 700
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>

static volatile sig_atomic_t keep_running = 1;
static struct termios old_tio;

static void handle_sigint(int sig) {
    (void)sig;
    keep_running = 0;
}

static speed_t baud_to_constant(long baud) {
    switch (baud) {
        case 50: return B50; case 75: return B75; case 110: return B110; case 134: return B134;
        case 150: return B150; case 200: return B200; case 300: return B300; case 600: return B600;
        case 1200: return B1200; case 1800: return B1800; case 2400: return B2400; case 4800: return B4800;
        case 9600: return B9600; case 19200: return B19200; case 38400: return B38400; case 57600: default: return 0;
    }
}

static int configure_port(int fd, long baudrate) {
    struct termios tio;
    if (tcgetattr(fd, &old_tio) == -1) {
        perror("tcgetattr");
        return -1;
    }

    memset(&tio, 0, sizeof(tio));

    // 8N1, no parity, no flow control, raw input/output
    tio.c_cflag = CLOCAL | CREAD | CS8;
    tio.c_iflag = IGNPAR;       // ignore framing/parity errors
    tio.c_oflag = 0;
    tio.c_lflag = 0;            // non-canonical, no echo

    // Control chars: return immediately with whatever is available
    tio.c_cc[VMIN]  = 0;
    tio.c_cc[VTIME] = 1;        // 0.1s read timeout

    speed_t spd = baud_to_constant(baudrate);
    if (!spd) {
        fprintf(stderr, "Unsupported baud: %ld\n", baudrate);
        return -1;
    }
    if (cfsetispeed(&tio, spd) == -1 || cfsetospeed(&tio, spd) == -1) {
        perror("cfset[io]speed");
        return -1;
    }

    // Apply immediately
    if (tcflush(fd, TCIOFLUSH) == -1) perror("tcflush"); // non-fatal
    if (tcsetattr(fd, TCSANOW, &tio) == -1) {
        perror("tcsetattr");
        return -1;
    }
    return 0;
}

static void restore_port(int fd) {
    tcsetattr(fd, TCSANOW, &old_tio);
    (void)fd;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <device> <baud>\nExample: %s /dev/tty.usbserial-1430 115200\n", argv[0], argv[0]);
        return 1;
    }
    const char *dev = argv[1];
    long baud = strtol(argv[2], NULL, 10);
    if (baud <= 0) {
        fprintf(stderr, "Invalid baud: %s\n", argv[2]);
        return 1;
    }

    // Open port read-only or read-write? Read-only is enough for printout.
    int fd = open(dev, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd == -1) {
        perror("open");
        return 1;
    }

    if (configure_port(fd, baud) == -1) {
        close(fd);
        return 1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    // Make blocking reads via select (so we can Ctrl-C cleanly)
    // Clear O_NONBLOCK for read() to behave well once select says ready.
    int flags = fcntl(fd, F_GETFL);
    if (flags != -1) fcntl(fd, F_SETFL, flags & ~O_NONBLOCK);

    atexit((void(*)(void))NULL); // placeholder if needed

    fprintf(stderr, "Listening on %s @ %ld baud (Ctrl-C to quit)\n", dev, baud);

    while (keep_running) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
        int rv = select(fd + 1, &rfds, NULL, NULL, &tv);
        if (rv > 0 && FD_ISSET(fd, &rfds)) {
            char buf[1024];
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n > 0) {
                ssize_t w = write(STDOUT_FILENO, buf, (size_t)n);
                (void)w;
            } else if (n == 0) {
                // No data (non-canonical + VTIME/VMIN); continue
                continue;
            } else {
                if (errno == EAGAIN || errno == EWOULDBLOCK) continue;
                perror("read");
                break;
            }
        } else if (rv == -1) {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }
    }

    restore_port(fd);
    close(fd);
    fprintf(stderr, "\nClosed %s\n", dev);
    return 0;
}
