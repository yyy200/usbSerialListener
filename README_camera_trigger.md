# Canon EOS Camera Photo Trigger

A C program that uses the Canon EDSDK (EOS Digital SDK) to trigger a Canon EOS camera to take a photo.

## Features

- **Camera Detection**: Automatically detects connected Canon EOS cameras
- **Photo Capture**: Triggers the camera to take a photo
- **Error Handling**: Comprehensive error handling with descriptive messages
- **Clean Resource Management**: Proper initialization and cleanup of EDSDK resources

## Requirements

### Hardware

- Canon EOS camera (compatible with EDSDK)
- USB cable to connect camera to computer
- Camera must be in **PC connection mode**

### Software

- macOS (tested on macOS 13+)
- Xcode Command Line Tools or GCC
- Canon EDSDK v13.19.10 (included in this project)

## Installation

1. **Install EDSDK Framework** (one-time setup):

   ```bash
   make install-edsdk
   ```

   This copies the EDSDK framework to `/Library/Frameworks/` (requires sudo).

2. **Build the Program**:
   ```bash
   make
   ```

## Usage

1. **Connect your Canon EOS camera**:

   - Connect via USB cable
   - Set camera to **PC connection mode**
   - Ensure camera is powered on

2. **Run the program**:

   ```bash
   ./camera_trigger
   ```

3. **Expected Output**:

   ```
   Canon EOS Camera Photo Trigger
   ===============================

   1. Initializing EDSDK...
      ✓ EDSDK initialized successfully

   2. Searching for cameras...
      ✓ Found 1 camera(s)

   3. Opening camera session...
      ✓ Camera session opened

   4. Taking photo...
      (Camera is processing...)
      ✓ Photo captured successfully!

   5. Cleaning up...
      ✓ Cleanup completed

   Program completed successfully!
   ```

## Troubleshooting

### "No cameras found"

- Ensure camera is connected via USB
- Check that camera is in **PC connection mode** (not MTP mode)
- Verify camera is powered on
- Try disconnecting and reconnecting the camera

### "Session not open" error

- Camera may be in use by another application
- Close other camera applications (Canon EOS Utility, etc.)
- Try restarting the program

### "Device busy" error

- Camera is processing a previous command
- Wait a few seconds and try again
- Check if camera is in a special mode (bulb, etc.)

### Build errors

- Ensure Xcode Command Line Tools are installed: `xcode-select --install`
- Verify EDSDK framework is properly installed: `ls /Library/Frameworks/EDSDK.framework`

## Program Structure

The program follows this workflow:

1. **Initialize EDSDK** - Set up the Canon SDK
2. **Get Camera List** - Find connected cameras
3. **Open Session** - Establish communication with camera
4. **Take Photo** - Send capture command to camera
5. **Clean Up** - Close session and terminate SDK

## Key Functions

- `EdsInitializeSDK()` - Initialize the EDSDK
- `EdsGetCameraList()` - Get list of connected cameras
- `EdsOpenSession()` - Open communication session with camera
- `EdsSendCommand(camera, kEdsCameraCommand_TakePicture, 0)` - Take photo
- `EdsCloseSession()` - Close camera session
- `EdsTerminateSDK()` - Clean up EDSDK

## Error Codes

The program provides detailed error messages for common EDSDK errors:

- Camera not found
- Session not open
- Device busy
- Invalid parameters
- Memory allocation failures

## Makefile Targets

- `make` or `make all` - Build the program
- `make clean` - Remove build artifacts
- `make install-edsdk` - Install EDSDK framework (requires sudo)
- `make uninstall-edsdk` - Uninstall EDSDK framework
- `make run` - Build and run the program
- `make help` - Show available targets

## Notes

- The program waits 2 seconds after sending the capture command to allow the camera to process
- Photos are saved to the camera's memory card in the normal location
- The program does not download images to the computer (use Canon EOS Utility for that)
- Compatible with Canon EOS cameras that support EDSDK (most modern EOS cameras)

## License

This program uses the Canon EDSDK which is subject to Canon's licensing terms.
