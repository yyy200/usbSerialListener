/*
 * image_to_gif.c - Convert directory of images to animated GIF
 * 
 * This program takes a directory of images and creates an animated GIF.
 * It uses ImageMagick's MagickWand API for image processing.
 * 
 * Usage: ./image_to_gif <input_directory> <output_gif> [options]
 * 
 * Options:
 *   --delay <ms>     - Delay between frames in milliseconds (default: 100)
 *   --loop <count>   - Number of loops (0 = infinite, default: 0)
 *   --resize <size>  - Resize images (e.g., 800x600, default: original size)
 *   --quality <1-100> - JPEG quality for optimization (default: 80)
 *   --reverse        - Play animation in reverse as well
 *   --help           - Show this help message
 * 
 * Example: ./image_to_gif ./images output.gif --delay 200 --resize 800x600
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <MagickWand/MagickWand.h>

// Global variables
static int g_delay = 100;           // Default delay in milliseconds
static int g_loop_count = 0;       // 0 = infinite loop
static char g_resize[64] = "";      // Resize specification
static int g_quality = 80;          // JPEG quality
static int g_reverse = 0;           // Play in reverse too
static char g_input_dir[512] = "";  // Input directory
static char g_output_file[512] = ""; // Output GIF file

// Function prototypes
static void show_help(const char *program_name);
static int parse_arguments(int argc, char *argv[]);
static int is_image_file(const char *filename);
static int compare_strings(const void *a, const void *b);
static int create_gif(void);
static void cleanup_magick(void);

int main(int argc, char *argv[]) {
    // Initialize ImageMagick
    MagickWandGenesis();
    
    // Parse command line arguments
    if (parse_arguments(argc, argv) != 0) {
        show_help(argv[0]);
        cleanup_magick();
        return 1;
    }
    
    // Check if input directory exists
    struct stat st;
    if (stat(g_input_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Error: Input directory '%s' does not exist or is not a directory\n", g_input_dir);
        cleanup_magick();
        return 1;
    }
    
    // Create the GIF
    printf("Creating GIF from images in '%s'...\n", g_input_dir);
    printf("Output file: %s\n", g_output_file);
    printf("Delay: %d ms\n", g_delay);
    printf("Loop count: %s\n", g_loop_count == 0 ? "infinite" : "once");
    if (strlen(g_resize) > 0) {
        printf("Resize: %s\n", g_resize);
    }
    printf("Quality: %d%%\n", g_quality);
    if (g_reverse) {
        printf("Reverse: enabled\n");
    }
    printf("\n");
    
    if (create_gif() != 0) {
        cleanup_magick();
        return 1;
    }
    
    printf("✓ GIF created successfully: %s\n", g_output_file);
    cleanup_magick();
    return 0;
}

/*
 * Show help message
 */
static void show_help(const char *program_name) {
    printf("Usage: %s <input_directory> <output_gif> [options]\n\n", program_name);
    printf("Convert a directory of images to an animated GIF.\n\n");
    printf("Options:\n");
    printf("  --delay <ms>     Delay between frames in milliseconds (default: 100)\n");
    printf("  --loop <count>   Number of loops (0 = infinite, default: 0)\n");
    printf("  --resize <size>  Resize images (e.g., 800x600, default: original size)\n");
    printf("  --quality <1-100> JPEG quality for optimization (default: 80)\n");
    printf("  --reverse        Play animation in reverse as well\n");
    printf("  --help           Show this help message\n\n");
    printf("Examples:\n");
    printf("  %s ./images output.gif\n", program_name);
    printf("  %s ./images output.gif --delay 200 --resize 800x600\n", program_name);
    printf("  %s ./images output.gif --delay 100 --loop 3 --quality 90\n", program_name);
    printf("  %s ./images output.gif --reverse --delay 150\n", program_name);
}

/*
 * Parse command line arguments
 */
static int parse_arguments(int argc, char *argv[]) {
    if (argc < 3) {
        return -1;
    }
    
    strcpy(g_input_dir, argv[1]);
    strcpy(g_output_file, argv[2]);
    
    // Parse options
    for (int i = 3; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0) {
            return -1;
        }
        else if (strcmp(argv[i], "--delay") == 0) {
            if (i + 1 < argc) {
                g_delay = atoi(argv[++i]);
                if (g_delay < 1) g_delay = 1;
            } else {
                fprintf(stderr, "Error: --delay requires a value\n");
                return -1;
            }
        }
        else if (strcmp(argv[i], "--loop") == 0) {
            if (i + 1 < argc) {
                g_loop_count = atoi(argv[++i]);
                if (g_loop_count < 0) g_loop_count = 0;
            } else {
                fprintf(stderr, "Error: --loop requires a value\n");
                return -1;
            }
        }
        else if (strcmp(argv[i], "--resize") == 0) {
            if (i + 1 < argc) {
                strcpy(g_resize, argv[++i]);
            } else {
                fprintf(stderr, "Error: --resize requires a value\n");
                return -1;
            }
        }
        else if (strcmp(argv[i], "--quality") == 0) {
            if (i + 1 < argc) {
                g_quality = atoi(argv[++i]);
                if (g_quality < 1) g_quality = 1;
                if (g_quality > 100) g_quality = 100;
            } else {
                fprintf(stderr, "Error: --quality requires a value\n");
                return -1;
            }
        }
        else if (strcmp(argv[i], "--reverse") == 0) {
            g_reverse = 1;
        }
        else {
            fprintf(stderr, "Error: Unknown option '%s'\n", argv[i]);
            return -1;
        }
    }
    
    return 0;
}

/*
 * Check if file is an image
 */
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

/*
 * Compare strings for sorting
 */
static int compare_strings(const void *a, const void *b) {
    return strcmp(*(const char **)a, *(const char **)b);
}

/*
 * Create the animated GIF
 */
static int create_gif(void) {
    DIR *dir;
    struct dirent *entry;
    char **image_files = NULL;
    int image_count = 0;
    int capacity = 100;
    
    // Open directory
    dir = opendir(g_input_dir);
    if (!dir) {
        fprintf(stderr, "Error: Cannot open directory '%s': %s\n", g_input_dir, strerror(errno));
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
        fprintf(stderr, "Error: No image files found in directory '%s'\n", g_input_dir);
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
    
    // Create MagickWand for the GIF
    MagickWand *wand = NewMagickWand();
    if (!wand) {
        fprintf(stderr, "Error: Failed to create MagickWand\n");
        // Free allocated memory
        for (int i = 0; i < image_count; i++) {
            free(image_files[i]);
        }
        free(image_files);
        return -1;
    }
    
    // Set GIF properties
    MagickSetFormat(wand, "GIF");
    MagickSetOption(wand, "loop", g_loop_count == 0 ? "0" : "1");
    MagickSetOption(wand, "dispose", "background");
    
    // Process each image
    for (int i = 0; i < image_count; i++) {
        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", g_input_dir, image_files[i]);
        
        printf("Processing: %s\n", image_files[i]);
        
        // Read image
        MagickWand *frame = NewMagickWand();
        if (!frame) {
            fprintf(stderr, "Error: Failed to create frame MagickWand\n");
            DestroyMagickWand(wand);
            // Free allocated memory
            for (int j = 0; j < image_count; j++) {
                free(image_files[j]);
            }
            free(image_files);
            return -1;
        }
        
        if (MagickReadImage(frame, full_path) == MagickFalse) {
            fprintf(stderr, "Warning: Failed to read image '%s'\n", full_path);
            DestroyMagickWand(frame);
            continue;
        }
        
        // Resize if specified
        if (strlen(g_resize) > 0) {
            if (MagickResizeImage(frame, 0, 0, LanczosFilter, 1.0) == MagickFalse) {
                fprintf(stderr, "Warning: Failed to resize image '%s'\n", full_path);
            }
        }
        
        // Set delay
        MagickSetImageDelay(frame, g_delay / 10); // Convert ms to centiseconds
        
        // Set quality
        MagickSetImageCompressionQuality(frame, g_quality);
        
        // Add frame to GIF
        if (MagickAddImage(wand, frame) == MagickFalse) {
            fprintf(stderr, "Warning: Failed to add frame '%s'\n", full_path);
        }
        
        DestroyMagickWand(frame);
    }
    
    // Add reverse frames if requested
    if (g_reverse && image_count > 1) {
        printf("Adding reverse frames...\n");
        for (int i = image_count - 2; i >= 0; i--) { // Skip last frame to avoid duplication
            char full_path[1024];
            snprintf(full_path, sizeof(full_path), "%s/%s", g_input_dir, image_files[i]);
            
            MagickWand *frame = NewMagickWand();
            if (!frame) {
                fprintf(stderr, "Warning: Failed to create reverse frame MagickWand\n");
                continue;
            }
            
            if (MagickReadImage(frame, full_path) == MagickFalse) {
                fprintf(stderr, "Warning: Failed to read reverse image '%s'\n", full_path);
                DestroyMagickWand(frame);
                continue;
            }
            
            // Resize if specified
            if (strlen(g_resize) > 0) {
                MagickResizeImage(frame, 0, 0, LanczosFilter, 1.0);
            }
            
            // Set delay
            MagickSetImageDelay(frame, g_delay / 10);
            
            // Set quality
            MagickSetImageCompressionQuality(frame, g_quality);
            
            // Add reverse frame to GIF
            MagickAddImage(wand, frame);
            DestroyMagickWand(frame);
        }
    }
    
    // Write the GIF
    printf("Writing GIF to '%s'...\n", g_output_file);
    if (MagickWriteImages(wand, g_output_file, MagickTrue) == MagickFalse) {
        fprintf(stderr, "Error: Failed to write GIF file\n");
        DestroyMagickWand(wand);
        // Free allocated memory
        for (int i = 0; i < image_count; i++) {
            free(image_files[i]);
        }
        free(image_files);
        return -1;
    }
    
    // Clean up
    DestroyMagickWand(wand);
    for (int i = 0; i < image_count; i++) {
        free(image_files[i]);
    }
    free(image_files);
    
    return 0;
}

/*
 * Clean up ImageMagick
 */
static void cleanup_magick(void) {
    MagickWandTerminus();
}
