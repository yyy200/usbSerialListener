// serial_bridge_echo.c — serial <-> stdin/stdout bridge for macOS with local echo
// Usage: ./serial_bridge_echo /dev/cu.usbserial-1410 115200 [--crlf] [--no-echo]
//   --crlf    : send CRLF when you press Enter (translate '\n' -> "\r\n")
//   --no-echo : disable local echo (echo is ON by default)

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/ioctl.h>

static volatile sig_atomic_t keep_running = 1;
static struct termios old_serial_tio;
static struct termios old_stdin_tio;
static int g_fd = -1;

static void handle_sigint(int sig) { (void)sig; keep_running = 0; }

static speed_t baud_to_constant(long baud) {
    switch (baud) {
        case 50: return B50; case 75: return B75; case 110: return B110; case 134: return B134;
        case 150: return B150; case 200: return B200; case 300: return B300; case 600: return B600;
        case 1200: return B1200; case 1800: return B1800; case 2400: return B2400; case 4800: return B4800;
        case 9600: return B9600; case 19200: return B19200; case 38400: return B38400; case 57600: return B57600;
        case 115200: return B115200; case 230400: return B230400; default: return 0;
    }
}

static int configure_serial(int fd, long baudrate) {
    struct termios tio;
    if (tcgetattr(fd, &old_serial_tio) == -1) { perror("tcgetattr(serial)"); return -1; }
    memset(&tio, 0, sizeof(tio));

    // 8N1, raw, no flow control
    tio.c_cflag = CLOCAL | CREAD | CS8;
    tio.c_iflag = IGNPAR;
    tio.c_oflag = 0;
    tio.c_lflag = 0;

    // Non-canonical, quick returns
    tio.c_cc[VMIN]  = 0;
    tio.c_cc[VTIME] = 1; // 0.1 s timeout

    speed_t spd = baud_to_constant(baudrate);
    if (!spd) { fprintf(stderr, "Unsupported baud: %ld\n", baudrate); return -1; }
    if (cfsetispeed(&tio, spd) == -1 || cfsetospeed(&tio, spd) == -1) { perror("cfset[io]speed"); return -1; }

    tcflush(fd, TCIOFLUSH);
    if (tcsetattr(fd, TCSANOW, &tio) == -1) { perror("tcsetattr(serial)"); return -1; }
    return 0;
}

// Put stdin in raw mode, but *no* local echo here — we echo manually so it's consistent.
static void set_stdin_raw(void) {
    struct termios tio;
    if (tcgetattr(STDIN_FILENO, &old_stdin_tio) == -1) return;

    tio = old_stdin_tio;
    // Equivalent to cfmakeraw, expanded for portability:
    tio.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    tio.c_oflag &= ~(OPOST);
    tio.c_cflag |= (CS8);
    tio.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    tio.c_cc[VMIN]  = 1;
    tio.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &tio);
}

static void restore_all(void) {
    if (g_fd != -1) {
        ioctl(g_fd, TIOCNXCL);
        tcsetattr(g_fd, TCSANOW, &old_serial_tio);
        close(g_fd);
        g_fd = -1;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &old_stdin_tio);
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <device> <baud> [--crlf] [--no-echo]\n", argv[0]);
        fprintf(stderr, "Example: %s /dev/cu.usbserial-1410 115200 --crlf\n", argv[0]);
        return 1;
    }
    const char *dev = argv[1];
    long baud = strtol(argv[2], NULL, 10);
    int use_crlf = 0;
    int local_echo = 1; // default ON

    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--crlf") == 0) use_crlf = 1;
        else if (strcmp(argv[i], "--no-echo") == 0) local_echo = 0;
        else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    g_fd = open(dev, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (g_fd == -1) { perror("open"); return 1; }

    if (ioctl(g_fd, TIOCEXCL) == -1) perror("TIOCEXCL");

    if (configure_serial(g_fd, baud) == -1) { restore_all(); return 1; }

    // Make serial fd blocking after open
    int flags = fcntl(g_fd, F_GETFL);
    if (flags != -1) fcntl(g_fd, F_SETFL, flags & ~O_NONBLOCK);

    // Signals + cleanup
    struct sigaction sa = {0};
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    atexit(restore_all);

    // Raw stdin (no kernel echo; we handle echo ourselves)
    set_stdin_raw();

    fprintf(stderr, "Bridging %s @ %ld baud. Type to send; Ctrl-C to quit. (echo=%s)\n",
            dev, baud, local_echo ? "on" : "off");

    while (keep_running) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(g_fd, &rfds);
        FD_SET(STDIN_FILENO, &rfds);
        int maxfd = (g_fd > STDIN_FILENO ? g_fd : STDIN_FILENO) + 1;

        int rv = select(maxfd, &rfds, NULL, NULL, NULL);
        if (rv < 0) {
            if (errno == EINTR) continue;
            perror("select");
            break;
        }

        // Serial -> stdout
        if (FD_ISSET(g_fd, &rfds)) {
            char buf[1024];
            ssize_t n = read(g_fd, buf, sizeof(buf));
            if (n > 0) {
                (void)!write(STDOUT_FILENO, buf, (size_t)n);
            } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                perror("read(serial)");
                break;
            }
        }

        // Stdin -> serial (with optional local echo and CRLF expansion)
        if (FD_ISSET(STDIN_FILENO, &rfds)) {
            char ibuf[512];
            ssize_t m = read(STDIN_FILENO, ibuf, sizeof(ibuf));
            if (m > 0) {
                if (use_crlf) {
                    // Build output for serial with '\n' -> "\r\n"
                    char obuf[1024];
                    size_t j = 0;
                    for (ssize_t i = 0; i < m && j < sizeof(obuf) - 1; i++) {
                        if (ibuf[i] == '\n') {
                            if (j < sizeof(obuf) - 2) obuf[j++] = '\r';
                            obuf[j++] = '\n';
                        } else {
                            obuf[j++] = ibuf[i];
                        }
                    }
                    (void)!write(g_fd, obuf, j);
                } else {
                    (void)!write(g_fd, ibuf, (size_t)m);
                }

                if (local_echo) {
                    // Echo what user typed, but keep it *visually* nice with --crlf
                    if (use_crlf) {
                        // Show just '\n' locally even if we sent "\r\n" to device
                        for (ssize_t i = 0; i < m; i++) {
                            if (ibuf[i] == '\n') {
                                char nl = '\n';
                                (void)!write(STDOUT_FILENO, &nl, 1);
                            } else {
                                (void)!write(STDOUT_FILENO, &ibuf[i], 1);
                            }
                        }
                    } else {
                        (void)!write(STDOUT_FILENO, ibuf, (size_t)m);
                    }
                }
            } else if (m == 0) {
                // stdin closed
                break;
            } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
                perror("read(stdin)");
                break;
            }
        }
    }
    return 0;
}
