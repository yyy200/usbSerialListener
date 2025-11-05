/*
 * serial_command_sender.c - Test program to send commands to serial listener
 * 
 * This program demonstrates how to send commands to the serial camera listener.
 * 
 * Usage: ./serial_command_sender <device> <baud>
 * Example: ./serial_command_sender /dev/cu.usbserial-1410 115200
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/ioctl.h>

static speed_t baud_to_constant(long baud);
static int configure_serial(int fd, long baudrate);

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <device> <baud>\n", argv[0]);
        fprintf(stderr, "Example: %s /dev/cu.usbserial-1410 115200\n", argv[0]);
        return 1;
    }
    
    const char *dev = argv[1];
    long baud = strtol(argv[2], NULL, 10);
    int fd;
    
    // Open serial port
    fd = open(dev, O_RDWR | O_NOCTTY);
    if (fd == -1) { 
        perror("open"); 
        return 1; 
    }
    
    if (configure_serial(fd, baud) == -1) { 
        close(fd);
        return 1; 
    }
    
    printf("Serial Command Sender\n");
    printf("========================\n");
    printf("Connected to %s @ %ld baud\n", dev, baud);
    printf("Type commands and press Enter to send\n");
    printf("Available commands:\n");
    printf("  [cmd]:capture-start - Take a photo\n");
    printf("  [cmd]:status - Get system status\n");
    printf("  [cmd]:quit - Exit program\n");
    printf("Available messages:\n");
    printf("  [msg]:ping - Ping test\n");
    printf("  [msg]:hello - Hello message\n");
    printf("  [msg]:log:message - Log message\n");
    printf("  [msg]:data:content - Data message\n");
    printf("  [msg]:any-text - Generic message\n");
    printf("Type 'quit' to exit\n\n");
    
    char input[256];
    char response[1024];
    
    while (1) {
        printf("Enter command: ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Remove newline
        input[strcspn(input, "\n")] = '\0';
        
        if (strcmp(input, "quit") == 0) {
            break;
        }
        
        // Send command
        strcat(input, "\n");
        write(fd, input, strlen(input));
        printf("Sent: %s", input);
        
        // Wait for response
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(fd, &rfds);
        
        struct timeval timeout;
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;
        
        int rv = select(fd + 1, &rfds, NULL, NULL, &timeout);
        if (rv > 0) {
            ssize_t n = read(fd, response, sizeof(response) - 1);
            if (n > 0) {
                response[n] = '\0';
                printf("Response: %s", response);
            }
        } else {
            printf("No response received\n");
        }
    }
    
    close(fd);
    return 0;
}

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
    memset(&tio, 0, sizeof(tio));

    tio.c_cflag = CLOCAL | CREAD | CS8;
    tio.c_iflag = IGNPAR;
    tio.c_oflag = 0;
    tio.c_lflag = 0;
    tio.c_cc[VMIN] = 1;
    tio.c_cc[VTIME] = 0;

    speed_t spd = baud_to_constant(baudrate);
    if (!spd) { fprintf(stderr, "Unsupported baud: %ld\n", baudrate); return -1; }
    if (cfsetispeed(&tio, spd) == -1 || cfsetospeed(&tio, spd) == -1) { perror("cfset[io]speed"); return -1; }

    if (tcsetattr(fd, TCSANOW, &tio) == -1) { perror("tcsetattr"); return -1; }
    return 0;
}
