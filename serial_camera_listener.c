/*
 * serial_camera_listener.c - Serial Command Listener with Camera Control
 * 
 * This program listens on a serial port for commands and executes camera operations.
 * Commands are expected in the format [cmd]:command-name
 * 
 * Usage: ./serial_camera_listener <device> <baud> [--crlf] [--no-echo]
 * 
 * Example: ./serial_camera_listener /dev/cu.usbserial-1410 115200
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <termios.h>
#include <dirent.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <sys/stat.h>


// EDSDK includes (with compatibility wrapper)
#include "edsdk_wrapper.h"

// Global variables for cleanup
static volatile sig_atomic_t keep_running = 1;
static struct termios old_serial_tio;
static struct termios old_stdin_tio;
static int g_fd = -1;
static EdsCameraRef g_camera = NULL;
static EdsCameraListRef g_cameraList = NULL;

// Set to 1 to display image after taking each photo
static int display_image = 0;

// Function prototypes
static void handle_sigint(int sig);
static speed_t baud_to_constant(long baud);
static int configure_serial(int fd, long baudrate);
static void set_stdin_raw(void);
static void restore_all(void);
static int make_gif(const char *input_dir, const char *output_file, time_t curr_time);
static int compare_strings(const void *a, const void *b);
static int is_image_file(const char *filename);
EdsError downloadAndDisplayImage(EdsCameraRef camera);
static EdsError initialize_camera(void);
static EdsError take_photo(void);
static EdsError cleanup_camera(void);
static void send_response(const char *response);
static void parse_and_execute_command(const char *message);
static void printError(EdsError error, const char *operation);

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
    
    // Parse command line options
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--crlf") == 0) use_crlf = 1;
        else if (strcmp(argv[i], "--no-echo") == 0) local_echo = 0;
        else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
    }
    
    // Set up signal handlers
    struct sigaction sa = {0};
    sa.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    atexit(restore_all);
    
    // Open serial port
    g_fd = open(dev, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (g_fd == -1) { 
        perror("open"); 
        return 1; 
    }
    
    if (ioctl(g_fd, TIOCEXCL) == -1) perror("TIOCEXCL");
    
    if (configure_serial(g_fd, baud) == -1) { 
        restore_all(); 
        return 1; 
    }
    
    // Make serial fd blocking after open
    int flags = fcntl(g_fd, F_GETFL);
    if (flags != -1) fcntl(g_fd, F_SETFL, flags & ~O_NONBLOCK);
    
    // Set up raw stdin
    set_stdin_raw();
    
    // Initialize camera
    printf("Initializing camera system...\n");
    if (initialize_camera() != EDS_ERR_OK) {
        fprintf(stderr, "Failed to initialize camera system\n");
        restore_all();
        return 1;
    }
    printf("Camera system ready\n");
    
    printf("Serial Camera Listener Started\n");
    printf("==============================\n");
    printf("Listening on %s @ %ld baud\n", dev, baud);
    printf("Send commands in format: [cmd]:command-name\n");
    printf("Send messages in format: [msg]:message-content\n");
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
    printf("Press Ctrl-C to quit\n\n");
    
    // Send ready message
    send_response("[cmd]:ready");
    
    // Main loop
    char buffer[1024];
    size_t buffer_pos = 0;
    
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
                // Echo received data
                if (local_echo) {
                    write(STDOUT_FILENO, buf, (size_t)n);
                }
                
                // Process received data
                for (ssize_t i = 0; i < n; i++) {
                    if (buffer_pos < sizeof(buffer) - 1) {
                        buffer[buffer_pos++] = buf[i];
                        
                        // Check for complete message (ends with newline)
                        if (buf[i] == '\n' || buf[i] == '\r') {
                            buffer[buffer_pos] = '\0';
                            buffer_pos = 0;
                            
                            // Remove trailing whitespace
                            char *end = buffer + strlen(buffer) - 1;
                            while (end > buffer && (*end == '\n' || *end == '\r' || *end == ' ' || *end == '\t')) {
                                *end = '\0';
                                end--;
                            }
                            
                            if (strlen(buffer) > 0) {
                                printf("\nReceived: %s\n", buffer);
                                parse_and_execute_command(buffer);
                            }
                        }
                    } else {
                        // Buffer overflow, reset
                        buffer_pos = 0;
                    }
                }
            } else if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                perror("read(serial)");
                break;
            }
        }
        
        // Stdin -> serial (for manual commands)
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
                    write(g_fd, obuf, j);
                } else {
                    write(g_fd, ibuf, (size_t)m);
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
    
    cleanup_camera();
    return 0;
}

/*
 * Signal handler for clean shutdown
 */
static void handle_sigint(int sig) { 
    (void)sig; 
    keep_running = 0; 
}

/*
 * Convert baud rate to termios constant
 */
static speed_t baud_to_constant(long baud) {
    switch (baud) {
        case 50: return B50; case 75: return B75; case 110: return B110; case 134: return B134;
        case 150: return B150; case 200: return B200; case 300: return B300; case 600: return B600;
        case 1200: return B1200; case 1800: return B1800; case 2400: return B2400; case 4800: return B4800;
        case 9600: return B9600; case 19200: return B19200; case 38400: return B38400; case 57600: return B57600;
        case 115200: return B115200; case 230400: return B230400; default: return 0;
    }
}

/*
 * Configure serial port
 */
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

/*
 * Set stdin to raw mode
 */
static void set_stdin_raw(void) {
    struct termios tio;
    if (tcgetattr(STDIN_FILENO, &old_stdin_tio) == -1) return;

    tio = old_stdin_tio;
    tio.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    tio.c_oflag &= ~(OPOST);
    tio.c_cflag |= (CS8);
    tio.c_lflag &= ~(ECHO | ICANON | IEXTEN);
    tio.c_cc[VMIN]  = 1;
    tio.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &tio);
}

/*
 * Restore all settings and close resources
 */
static void restore_all(void) {
    if (g_fd != -1) {
        ioctl(g_fd, TIOCNXCL);
        tcsetattr(g_fd, TCSANOW, &old_serial_tio);
        close(g_fd);
        g_fd = -1;
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &old_stdin_tio);
}

/*
 * Initialize camera system
 */
static EdsError initialize_camera(void) {
    EdsError error;
    
    // Initialize EDSDK
    error = EdsInitializeSDK();
    if (error != EDS_ERR_OK) {
        printError(error, "EDSDK initialization");
        return error;
    }
    
    // Get camera list
    error = EdsGetCameraList(&g_cameraList);
    if (error != EDS_ERR_OK) {
        printError(error, "Getting camera list");
        EdsTerminateSDK();
        return error;
    }
    
    // Check if cameras are found
    EdsUInt32 cameraCount = 0;
    error = EdsGetChildCount(g_cameraList, &cameraCount);
    if (error != EDS_ERR_OK || cameraCount == 0) {
        printf("No cameras found\n");
        EdsRelease(g_cameraList);
        EdsTerminateSDK();
        return EDS_ERR_DEVICE_NOT_FOUND;
    }
    
    // Get the first camera
    error = EdsGetChildAtIndex(g_cameraList, 0, &g_camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Getting camera reference");
        EdsRelease(g_cameraList);
        EdsTerminateSDK();
        return error;
    }
    
    // Open camera session
    error = EdsOpenSession(g_camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Opening camera session");
        EdsRelease(g_camera);
        EdsRelease(g_cameraList);
        EdsTerminateSDK();
        return error;
    }
    
    return EDS_ERR_OK;
}

/*
 * Take a photo
 */
static EdsError take_photo(void) {
    EdsError error;
    
    printf("Taking photo...\n");
    error = EdsSendCommand(g_camera, kEdsCameraCommand_TakePicture, 0);
    
    if (error == EDS_ERR_OK) {
        // Wait for camera to process
        sleep(2);
        printf("Photo captured successfully\n");
        
        // Force refresh by closing and reopening session
        printf("Refreshing camera file system...\n");
        EdsCloseSession(g_camera);
        sleep(1);
        error = EdsOpenSession(g_camera);
        if (error != EDS_ERR_OK) {
            printf("Warning: Failed to reopen camera session (0x%08lX)\n", (unsigned long)error);
        }
    }

    
        error = downloadAndDisplayImage(g_camera);
        if (error != EDS_ERR_OK) {
            printError(error, "Downloading image");
            EdsCloseSession(g_camera);
            EdsRelease(g_camera);
            EdsTerminateSDK();
            return 1;
        }

    
    return error;
}

/*
 * Clean up camera resources
 */
static EdsError cleanup_camera(void) {
    EdsError error = EDS_ERR_OK;
    
    if (g_camera) {
        EdsCloseSession(g_camera);
        EdsRelease(g_camera);
        g_camera = NULL;
    }
    
    if (g_cameraList) {
        EdsRelease(g_cameraList);
        g_cameraList = NULL;
    }
    
    EdsTerminateSDK();
    return error;
}

/*
 * Send response to serial port
 */
static void send_response(const char *response) {
    if (g_fd != -1) {
        write(g_fd, response, strlen(response));
        write(g_fd, "\n", 1);
        printf("Sent: %s\n", response);
    }
}

/*
 * Parse and execute commands or handle messages
 */
static void parse_and_execute_command(const char *message) {
    // Check if message starts with [cmd]:
    if (strncmp(message, "[cmd]:", 6) == 0) {
        const char *command = message + 6; // Skip "[cmd]:"
        
        if (strcmp(command, "capture-start") == 0) {
            printf("Executing: capture-start\n");
            EdsError error = take_photo();
            if (error == EDS_ERR_OK) {
                send_response("[cmd]:capture-done");
            } else {
                printError(error, "Taking photo");
                send_response("[cmd]:capture-error");
            }
        }
        else if(strcmp(command, "make-gif") == 0) {
            printf("Executing: make-gif\n");
            char output_gif[128];
            time_t curr_time = time(NULL);
            snprintf(output_gif, sizeof(output_gif), "output_%ld.gif", curr_time);
            make_gif("./images", output_gif, curr_time);
        }

    }
    // Check if message starts with [msg]:
    else if (strncmp(message, "[msg]:", 6) == 0) {
        const char *msg_content = message + 6; // Skip "[msg]:"
        printf("Received message: %s\n", msg_content);
        
        // Echo the message back with acknowledgment
        char response[512];
        snprintf(response, sizeof(response), "[msg]:ack:%s", msg_content);
        send_response(response);
        
        // Handle specific message types
        if (strcmp(msg_content, "ping") == 0) {
            send_response("[msg]:pong");
        }
        else if (strcmp(msg_content, "hello") == 0) {
            send_response("[msg]:hello-back");
        }
        else if (strncmp(msg_content, "log:", 4) == 0) {
            // Handle log messages
            printf("Log message: %s\n", msg_content + 4);
            send_response("[msg]:log-received");
        }
        else if (strncmp(msg_content, "data:", 5) == 0) {
            // Handle data messages
            printf("Data message: %s\n", msg_content + 5);
            send_response("[msg]:data-received");
        }
        else {
            // Generic message acknowledgment
            send_response("[msg]:message-received");
        }
    }
    else {
        printf("Invalid message format. Expected [cmd]:command or [msg]:message\n");
        printf("Received: %s\n", message);
    }
}

static int compare_strings(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

static int is_image_file(const char *filename) {
    const char *ext = strrchr(filename, '.');
    if (!ext) return 0;
    
    // Convert to lowercase for comparison
    char lower_ext[16];
    strcpy(lower_ext, ext);
    for (int i = 0; lower_ext[i]; i++) {
        if (lower_ext[i] >= 'A' && lower_ext[i] <= 'Z') {
            lower_ext[i] = lower_ext[i] - 'A' + 'a';
        }
    }
    
    return (strcmp(lower_ext, ".jpg") == 0 || strcmp(lower_ext, ".jpeg") == 0 ||
            strcmp(lower_ext, ".png") == 0 || strcmp(lower_ext, ".gif") == 0 ||
            strcmp(lower_ext, ".bmp") == 0 || strcmp(lower_ext, ".tiff") == 0 ||
            strcmp(lower_ext, ".tif") == 0);
}

static int make_gif(const char *input_dir_no_time, const char *output_file, time_t curr_time) {
    DIR *dir;
    struct dirent *entry;
    char **image_files = NULL;
    int image_count = 0;
    int capacity = 100;
    char input_dir[128];

    // snprintf(input_dir, sizeof(input_dir), "%s_%ld", input_dir_no_time, curr_time);
    snprintf(input_dir, sizeof(input_dir), "%s", input_dir_no_time);
    // Default values [GIF OPTIONS]
    int delay = 100;
    int loop_count = 0;
    char resize[64] = "";
    int quality = 80;
    // Check if input_dir exists; if not, try to create it
    struct stat st;
    if (stat(input_dir, &st) != 0) {
        // Directory does not exist, try to create it
        if (mkdir(input_dir, 0775) != 0) {
            fprintf(stderr, "Error: Could not create directory '%s': %s\n", input_dir, strerror(errno));
            return -1;
        }
    } else if (!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Error: '%s' exists but is not a directory\n", input_dir);
        return -1;
    }
    // Open directory
    dir = opendir(input_dir);
    if (!dir) {
        fprintf(stderr, "Error: Cannot open directory '%s': %s\n", input_dir, strerror(errno));
        return -1;
    }
    
    // Allocate initial array
    image_files = malloc(capacity * sizeof(char *));
    if (!image_files) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        closedir(dir);
        return -1;
    }
    
    // Read directory and collect image files
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_type == DT_REG && is_image_file(entry->d_name)) {
            // Expand array if needed
            if (image_count >= capacity) {
                capacity *= 2;
                image_files = realloc(image_files, capacity * sizeof(char *));
                if (!image_files) {
                    fprintf(stderr, "Error: Memory allocation failed\n");
                    closedir(dir);
                    return -1;
                }
            }
            
            // Allocate and store filename
            image_files[image_count] = malloc(strlen(entry->d_name) + 1);
            if (!image_files[image_count]) {
                fprintf(stderr, "Error: Memory allocation failed\n");
                closedir(dir);
                return -1;
            }
            strcpy(image_files[image_count], entry->d_name);
            image_count++;
        }
    }
    closedir(dir);
    
    if (image_count == 0) {
        fprintf(stderr, "Error: No image files found in directory '%s'\n", input_dir);
        // Free allocated memory
        for (int i = 0; i < image_count; i++) {
            free(image_files[i]);
        }
        free(image_files);
        return -1;
    }
    
    // Sort filenames for consistent ordering
    qsort(image_files, image_count, sizeof(char *), compare_strings);
    
    printf("Found %d image files:\n", image_count);
    for (int i = 0; i < image_count; i++) {
        printf("  %d: %s\n", i + 1, image_files[i]);
    }
    printf("\n");
    
    // Create temporary directory for processed images
    char temp_dir[512];
    snprintf(temp_dir, sizeof(temp_dir), "/tmp/gif_temp_%d", getpid());
    if (mkdir(temp_dir, 0755) != 0) {
        fprintf(stderr, "Error: Cannot create temporary directory\n");
        // Free allocated memory
        for (int i = 0; i < image_count; i++) {
            free(image_files[i]);
        }
        free(image_files);
        return -1;
    }
    
    printf("Processing images...\n");
    
    // Process each image
    for (int i = 0; i < image_count; i++) {
        char full_path[1024];
        char temp_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", input_dir, image_files[i]);
        snprintf(temp_path, sizeof(temp_path), "%s/frame_%03d.jpg", temp_dir, i);
        
        printf("Processing: %s\n", image_files[i]);
        
        // Check if ImageMagick is available
        if (system("which convert > /dev/null 2>&1") == 0) {
            // Use ImageMagick convert
            char command[2048];
            if (strlen(resize) > 0) {
                snprintf(command, sizeof(command), 
                    "convert '%s' -resize %s -quality %d '%s'", 
                    full_path, resize, quality, temp_path);
            } else {
                snprintf(command, sizeof(command), 
                    "convert '%s' -quality %d '%s'", 
                    full_path, quality, temp_path);
            }
            
            if (system(command) != 0) {
                fprintf(stderr, "Warning: Failed to process image '%s'\n", full_path);
                continue;
            }
        } else {
            // Use macOS sips
            char command[2048];
            if (strlen(resize) > 0) {
                snprintf(command, sizeof(command), 
                    "sips -s format jpeg -s formatOptions %d -z %s '%s' --out '%s'", 
                    quality, resize, full_path, temp_path);
            } else {
                snprintf(command, sizeof(command), 
                    "sips -s format jpeg -s formatOptions %d '%s' --out '%s'", 
                    quality, full_path, temp_path);
            }
            
            if (system(command) != 0) {
                fprintf(stderr, "Warning: Failed to process image '%s'\n", full_path);
                continue;
            }
        }
    }
    
    // Create GIF using available tools
    printf("Creating animated GIF...\n");
    
    // Check if ImageMagick is available
    if (system("which convert > /dev/null 2>&1") == 0) {
        // Use ImageMagick convert
        char gif_command[2048];
        snprintf(gif_command, sizeof(gif_command), 
            "convert -delay %d -loop %d %s/frame_*.jpg '%s'", 
            delay / 10, loop_count, temp_dir, output_file);
        
        if (system(gif_command) != 0) {
            fprintf(stderr, "Error: Failed to create GIF with ImageMagick\n");
            // Clean up temporary directory
            char cleanup_cmd[512];
            snprintf(cleanup_cmd, sizeof(cleanup_cmd), "rm -rf '%s'", temp_dir);
            system(cleanup_cmd);
            // Free allocated memory
            for (int i = 0; i < image_count; i++) {
                free(image_files[i]);
            }
            free(image_files);
            return -1;
        }
    } else {
        // Try alternative approach using ffmpeg if available
        if (system("which ffmpeg > /dev/null 2>&1") == 0) {
            printf("Using ffmpeg to create GIF...\n");
            char ffmpeg_command[2048];
            snprintf(ffmpeg_command, sizeof(ffmpeg_command), 
                "ffmpeg -y -framerate %d -i %s/frame_%%03d.jpg -loop %d '%s'", 
                1000 / delay, temp_dir, loop_count, output_file);
            
            if (system(ffmpeg_command) != 0) {
                fprintf(stderr, "Error: Failed to create GIF with ffmpeg\n");
                // Clean up temporary directory
                char cleanup_cmd[512];
                snprintf(cleanup_cmd, sizeof(cleanup_cmd), "rm -rf '%s'", temp_dir);
                system(cleanup_cmd);
                // Free allocated memory
                for (int i = 0; i < image_count; i++) {
                    free(image_files[i]);
                }
                free(image_files);
                return -1;
            }
        } else {
            fprintf(stderr, "Error: No image processing tools found\n");
            fprintf(stderr, "Please install ImageMagick: brew install imagemagick\n");
            fprintf(stderr, "Or install ffmpeg: brew install ffmpeg\n");
            // Clean up temporary directory
            char cleanup_cmd[512];
            snprintf(cleanup_cmd, sizeof(cleanup_cmd), "rm -rf '%s'", temp_dir);
            system(cleanup_cmd);
            // Free allocated memory
            for (int i = 0; i < image_count; i++) {
                free(image_files[i]);
            }
            free(image_files);
            return -1;
        }
    }
    
    // Clean up temporary directory
    char cleanup_cmd[512];
    snprintf(cleanup_cmd, sizeof(cleanup_cmd), "rm -rf '%s'", temp_dir);
    system(cleanup_cmd);
    
    // Free allocated memory
    for (int i = 0; i < image_count; i++) {
        free(image_files[i]);
    }
    free(image_files);
    
    return 0;
}



/*
 * Download and display the captured image
 */
EdsError downloadAndDisplayImage(EdsCameraRef camera) {
    EdsError error = EDS_ERR_OK;
    EdsVolumeRef volume = NULL;
    EdsDirectoryItemRef dcimDir = NULL;
    EdsDirectoryItemRef folderDir = NULL;
    EdsDirectoryItemRef imageItem = NULL;
    EdsStreamRef stream = NULL;
    EdsUInt64 fileSize = 0;
    char filename[256];
    EdsUInt32 volumeCount = 0;
    EdsUInt32 dcimCount = 0;
    EdsUInt32 folderCount = 0;
    EdsUInt32 imageCount = 0;
    
    printf("   (Searching for latest image...)\n");
    
    // Get the first volume (usually the memory card)
    error = EdsGetChildCount(camera, &volumeCount);
    if (error != EDS_ERR_OK || volumeCount == 0) {
        printf("   ✗ No volumes found on camera\n");
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
    error = EdsGetChildAtIndex(camera, 0, &volume);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get camera volume\n");
        return error;
    }
    
    printf("   (Found volume, searching DCIM directory...)\n");
    
    // Get the DCIM directory
    error = EdsGetChildCount(volume, &dcimCount);
    if (error != EDS_ERR_OK || dcimCount == 0) {
        printf("   ✗ No DCIM directory found\n");
        EdsRelease(volume);
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
    error = EdsGetChildAtIndex(volume, 0, &dcimDir);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get DCIM directory\n");
        EdsRelease(volume);
        return error;
    }
    
    printf("   (Found DCIM, searching for image folders...)\n");
    
    // Get all folders in DCIM
    error = EdsGetChildCount(dcimDir, &folderCount);
    if (error != EDS_ERR_OK || folderCount == 0) {
        printf("   ✗ No folders found in DCIM\n");
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
    printf("   (Found %d folders in DCIM)\n", (int)folderCount);
    
    
    // Try to find the folder with the most recent images
    EdsDirectoryItemRef bestFolder = NULL;
    EdsUInt32 bestImageCount = 0;
    EdsUInt32 bestFolderIndex = 0;
    
    for (EdsUInt32 i = 0; i < folderCount; i++) {
        EdsDirectoryItemRef testFolder = NULL;
        EdsUInt32 testImageCount = 0;
        
        error = EdsGetChildAtIndex(dcimDir, i, &testFolder);
        if (error == EDS_ERR_OK) {
            error = EdsGetChildCount(testFolder, &testImageCount);
            if (error == EDS_ERR_OK && testImageCount > bestImageCount) {
                if (bestFolder) EdsRelease(bestFolder);
                bestFolder = testFolder;
                bestImageCount = testImageCount;
                bestFolderIndex = i;
            } else {
                EdsRelease(testFolder);
            }
        }
    }
    
    if (bestFolder == NULL) {
        printf("   ✗ No folders with images found\n");
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
    folderDir = bestFolder;
    imageCount = bestImageCount;
    
    printf("   (Using folder %d with %d images)\n", (int)bestFolderIndex, (int)imageCount);
    
    // Get the last (most recent) image
    error = EdsGetChildAtIndex(folderDir, imageCount - 1, &imageItem);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get latest image\n");
        EdsRelease(folderDir);
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return error;
    }
    
    printf("   (Found image, getting file size...)\n");
    
    // Wait a moment for the image to be fully written by the camera
    sleep(2);
    
    // Get file size
    error = EdsGetLength(imageItem, &fileSize);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get image size (error: 0x%08lX)\n", (unsigned long)error);
        printf("   (Proceeding without file size...)\n");
        fileSize = 0; // Will use fallback download method
    }
    
    printf("   (Downloading image, size: %llu bytes...)\n", (unsigned long long)fileSize);
    
    // Create a temporary file
    snprintf(filename, sizeof(filename), "/Users/youssefelmays/Desktop/ws/usbSeriallistener/images/camera_image_%ld.jpg", time(NULL));
    
    // Create file stream
    error = EdsCreateFileStream(filename, kEdsFileCreateDisposition_CreateAlways, kEdsAccess_ReadWrite, &stream);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to create file stream\n");
        EdsRelease(imageItem);
        EdsRelease(folderDir);
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return error;
    }
    
    // Download the image
    if (fileSize > 0) {
        error = EdsDownload(imageItem, fileSize, stream);
    } else {
        // If we couldn't get file size, try downloading with a large buffer
        // images don't seem to be larger than 200kb, to be safe I made the buffer 1MB
        printf("   (Trying download without known file size...)\n");
        const int BUFFER_1MB = 1 * 1024 * 1024;
        error = EdsDownload(imageItem, BUFFER_1MB, stream); // 1MB buffer
    }
    
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to download image (error: 0x%08lX)\n", (unsigned long)error);
        EdsRelease(stream);
        EdsRelease(imageItem);
        EdsRelease(folderDir);
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return error;
    }
    
    // Close the stream
    EdsRelease(stream);
    
    printf("   ✓ Image saved to: %s\n", filename);
    
    // Try to display the image using system viewer
    if (display_image == 1) {
        printf("   (Opening image viewer...)\n");
        char command[512];
        snprintf(command, sizeof(command), "open '%s'", filename);
        
        int result = system(command);
        if (result == 0) {
            printf("   ✓ Image opened in default viewer\n");
        } else {
            printf("   ! Could not open image viewer automatically\n");
            printf("   ! Please open: %s\n", filename);
        }
    }
    // Clean up
    EdsRelease(imageItem);
    EdsRelease(folderDir);
    EdsRelease(dcimDir);
    EdsRelease(volume);
    
    return EDS_ERR_OK;
}


/*
 * Print error information
 */
static void printError(EdsError error, const char *operation) {
    printf("Error in %s: ", operation);
    
    switch (error) {
        case EDS_ERR_OK:
            printf("No error");
            break;
        case EDS_ERR_INVALID_HANDLE:
            printf("Invalid handle");
            break;
        case EDS_ERR_INVALID_PARAMETER:
            printf("Invalid parameter");
            break;
        case EDS_ERR_DEVICE_NOT_FOUND:
            printf("Device not found");
            break;
        case EDS_ERR_SESSION_NOT_OPEN:
            printf("Session not open");
            break;
        case EDS_ERR_DEVICE_BUSY:
            printf("Device busy");
            break;
        case EDS_ERR_TAKE_PICTURE_AF_NG:
            printf("Take picture AF failed");
            break;
        case EDS_ERR_TAKE_PICTURE_NO_CARD_NG:
            printf("Take picture no card");
            break;
        case EDS_ERR_TAKE_PICTURE_CARD_NG:
            printf("Take picture card error");
            break;
        default:
            printf("Unknown error (0x%08lX)", (unsigned long)error);
            break;
    }
    printf("\n");
}
