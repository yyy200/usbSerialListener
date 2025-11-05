# Image to GIF Converter

A C program that converts a directory of images into an animated GIF.

## Features

- **Directory Processing**: Processes all images in a directory
- **Multiple Formats**: Supports JPG, PNG, GIF, BMP, TIFF
- **Customizable Options**: Delay, loop count, resize, quality
- **Smart Sorting**: Automatically sorts images by filename
- **Reverse Animation**: Option to play animation in reverse
- **System Integration**: Uses ImageMagick or macOS built-in tools

## Usage

```bash
./image_to_gif <input_directory> <output_gif> [options]
```

### Options

| Option              | Description                          | Default       |
| ------------------- | ------------------------------------ | ------------- |
| `--delay <ms>`      | Delay between frames in milliseconds | 100           |
| `--loop <count>`    | Number of loops (0 = infinite)       | 0             |
| `--resize <size>`   | Resize images (e.g., 800x600)        | original size |
| `--quality <1-100>` | JPEG quality for optimization        | 80            |
| `--reverse`         | Play animation in reverse as well    | disabled      |
| `--help`            | Show help message                    | -             |

## Examples

### Basic Usage

```bash
# Convert all images in ./images to output.gif
./image_to_gif ./images output.gif

# Convert with custom delay
./image_to_gif ./images output.gif --delay 200

# Convert with resize and quality
./image_to_gif ./images output.gif --resize 800x600 --quality 90
```

### Advanced Usage

```bash
# Create a looping GIF with reverse animation
./image_to_gif ./images output.gif --delay 150 --loop 3 --reverse

# Create a high-quality GIF with specific dimensions
./image_to_gif ./images output.gif --resize 1920x1080 --quality 95 --delay 100
```

## Requirements

### System Dependencies

The program requires one of the following image processing tools:

#### Option 1: ImageMagick (Recommended)

```bash
# Install ImageMagick
brew install imagemagick

# Verify installation
convert --version
```

#### Option 2: macOS Built-in Tools

The program can use macOS built-in `sips` command (no installation required).

## Build Instructions

```bash
# Build the program
make image_to_gif

# Or build all programs
make clean && make
```

## File Structure

```
usbSeriallistener/
├── image_to_gif_simple.c    # Source code
├── image_to_gif             # Compiled executable
├── images/                  # Input directory (created by camera)
└── output.gif              # Output GIF file
```

## Input Directory Structure

The program processes all image files in the specified directory:

```
images/
├── IMG_1105.JPG
├── IMG_1106.JPG
├── IMG_1107.JPG
├── IMG_1108.JPG
└── IMG_1109.JPG
```

## Output Examples

### Basic GIF

```bash
./image_to_gif ./images basic.gif
```

- **Delay**: 100ms between frames
- **Loop**: Infinite
- **Size**: Original image size
- **Quality**: 80%

### Custom GIF

```bash
./image_to_gif ./images custom.gif --delay 200 --resize 800x600 --quality 90
```

- **Delay**: 200ms between frames
- **Loop**: Infinite
- **Size**: 800x600 pixels
- **Quality**: 90%

### Reverse Animation

```bash
./image_to_gif ./images reverse.gif --delay 150 --reverse
```

- **Delay**: 150ms between frames
- **Loop**: Infinite
- **Animation**: Forward + Reverse

## Integration with Camera System

### Complete Workflow

```bash
# 1. Start camera listener
./serial_camera_listener /dev/cu.usbserial-1410 115200

# 2. Take multiple photos (via serial commands)
# [cmd]:capture-start
# [cmd]:capture-start
# [cmd]:capture-start

# 3. Create GIF from captured images
./image_to_gif ./images timelapse.gif --delay 500 --resize 800x600
```

### Automated Script

```bash
#!/bin/bash
# capture_and_gif.sh

# Take 5 photos
for i in {1..5}; do
    echo "[cmd]:capture-start" | ./serial_command_sender /dev/cu.usbserial-1410 115200
    sleep 2
done

# Create GIF
./image_to_gif ./images capture_$(date +%Y%m%d_%H%M%S).gif --delay 300 --resize 800x600
```

## Technical Details

### Image Processing

- **Supported Formats**: JPG, JPEG, PNG, GIF, BMP, TIFF
- **Processing**: Automatic format conversion to JPEG
- **Quality Control**: Configurable JPEG quality (1-100%)
- **Resizing**: Maintains aspect ratio

### GIF Creation

- **Frame Rate**: Configurable delay between frames
- **Looping**: Infinite or limited loop count
- **Optimization**: JPEG compression for smaller file sizes
- **Temporary Files**: Uses system temp directory for processing

### Error Handling

- **Directory Validation**: Checks if input directory exists
- **Image Validation**: Skips invalid image files
- **Dependency Check**: Verifies required tools are available
- **Cleanup**: Removes temporary files on completion

## Troubleshooting

### Common Issues

#### "No image processing tools found"

```bash
# Install ImageMagick
brew install imagemagick

# Or use macOS built-in tools
which sips
```

#### "No image files found"

```bash
# Check directory contents
ls -la ./images/

# Verify file extensions
file ./images/*
```

#### "Failed to create GIF"

```bash
# Check ImageMagick installation
convert --version

# Test with a single image
convert ./images/IMG_1105.JPG test.gif
```

### Debug Mode

```bash
# Enable verbose output
./image_to_gif ./images output.gif --delay 100 2>&1 | tee debug.log
```

## Performance Tips

### Optimization

- **Resize images** to reduce file size
- **Lower quality** for smaller GIFs
- **Higher quality** for better appearance
- **Adjust delay** for desired animation speed

### File Size Management

```bash
# Small file size
./image_to_gif ./images small.gif --resize 400x300 --quality 60

# High quality
./image_to_gif ./images hq.gif --resize 1920x1080 --quality 95
```

## Examples with Camera System

### Timelapse Creation

```bash
# Take photos every 5 seconds for 1 minute
for i in {1..12}; do
    echo "[cmd]:capture-start" | ./serial_command_sender /dev/cu.usbserial-1410 115200
    sleep 5
done

# Create timelapse GIF
./image_to_gif ./images timelapse.gif --delay 200 --resize 800x600
```

### Burst Mode GIF

```bash
# Take rapid photos
for i in {1..10}; do
    echo "[cmd]:capture-start" | ./serial_command_sender /dev/cu.usbserial-1410 115200
    sleep 1
done

# Create burst GIF
./image_to_gif ./images burst.gif --delay 100 --resize 600x400
```

This program provides a complete solution for creating animated GIFs from camera images!
