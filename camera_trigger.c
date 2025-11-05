/*
 * camera_trigger.c - Canon EOS Camera Photo Trigger using EDSDK
 * 
 * This program demonstrates how to use the Canon EDSDK to:
 * 1. Initialize the EDSDK
 * 2. Connect to a Canon EOS camera
 * 3. Take a photo
 * 4. Clean up resources
 * 
 * Usage: ./camera_trigger
 * 
 * Requirements:
 * - Canon EOS camera connected via USB
 * - EDSDK library properly installed
 * - Camera in PC connection mode
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

// EDSDK includes (with compatibility wrapper)
#include "edsdk_wrapper.h"

// Function prototypes
EdsError initializeSDK(void);
EdsError getCameraList(EdsCameraListRef *cameraList);
EdsError openCameraSession(EdsCameraRef camera);
EdsError takePhoto(EdsCameraRef camera);
EdsError downloadAndDisplayImage(EdsCameraRef camera);
EdsError closeCameraSession(EdsCameraRef camera);
EdsError terminateSDK(void);
void printError(EdsError error, const char *operation);

int main(int argc, char *argv[]) {
    (void)argc;  // Suppress unused parameter warning
    (void)argv;   // Suppress unused parameter warning
    EdsError error = EDS_ERR_OK;
    EdsCameraListRef cameraList = NULL;
    EdsCameraRef camera = NULL;
    EdsUInt32 cameraCount = 0;
    
    printf("Canon EOS Camera Photo Trigger\n");
    printf("===============================\n\n");
    
    // Step 1: Initialize the EDSDK
    printf("1. Initializing EDSDK...\n");
    error = initializeSDK();
    if (error != EDS_ERR_OK) {
        printError(error, "EDSDK initialization");
        return 1;
    }
    printf("   ✓ EDSDK initialized successfully\n\n");
    
    // Step 2: Get camera list
    printf("2. Searching for cameras...\n");
    error = getCameraList(&cameraList);
    if (error != EDS_ERR_OK) {
        printError(error, "Getting camera list");
        terminateSDK();
        return 1;
    }
    
    // Check if cameras are found
    error = EdsGetChildCount(cameraList, &cameraCount);
    if (error != EDS_ERR_OK) {
        printError(error, "Getting camera count");
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    
    printf("   Debug: Camera list obtained, checking count...\n");
    
    if (cameraCount == 0) {
        printf("   ✗ No cameras found. Please ensure:\n");
        printf("     - Camera is connected via USB\n");
        printf("     - Camera is in PC connection mode\n");
        printf("     - Camera is powered on\n");
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    
    printf("   ✓ Found %d camera(s)\n\n", (int)cameraCount);
    
    // Step 3: Get the first camera
    error = EdsGetChildAtIndex(cameraList, 0, &camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Getting camera reference");
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    
    // Step 4: Open camera session
    printf("3. Opening camera session...\n");
    printf("   (Attempting to connect to camera...)\n");
    error = openCameraSession(camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Opening camera session");
        printf("\nTroubleshooting tips:\n");
        printf("- Ensure camera is in PC connection mode (not MTP mode)\n");
        printf("- Close Canon EOS Utility or other camera software\n");
        printf("- Try disconnecting and reconnecting the camera\n");
        printf("- Check if camera is in a special mode (bulb, etc.)\n");
        EdsRelease(camera);
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    printf("   ✓ Camera session opened\n\n");
    
    // Step 5: Take photo
    printf("4. Taking photo...\n");
    error = takePhoto(camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Taking photo");
        EdsCloseSession(camera);
        EdsRelease(camera);
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    printf("   ✓ Photo captured successfully!\n\n");
    
    // Step 6: Download and display image
    printf("5. Downloading and displaying image...\n");
    error = downloadAndDisplayImage(camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Downloading image");
        EdsCloseSession(camera);
        EdsRelease(camera);
        EdsRelease(cameraList);
        terminateSDK();
        return 1;
    }
    printf("   ✓ Image displayed successfully!\n\n");
    
    // Step 7: Clean up
    printf("6. Cleaning up...\n");
    error = closeCameraSession(camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Closing camera session");
    }
    
    EdsRelease(camera);
    EdsRelease(cameraList);
    
    error = terminateSDK();
    if (error != EDS_ERR_OK) {
        printError(error, "Terminating EDSDK");
        return 1;
    }
    
    printf("   ✓ Cleanup completed\n");
    printf("\nProgram completed successfully!\n");
    
    return 0;
}

/*
 * Initialize the EDSDK
 */
EdsError initializeSDK(void) {
    return EdsInitializeSDK();
}

/*
 * Get the list of connected cameras
 */
EdsError getCameraList(EdsCameraListRef *cameraList) {
    return EdsGetCameraList(cameraList);
}

/*
 * Open a session with the camera
 */
EdsError openCameraSession(EdsCameraRef camera) {
    return EdsOpenSession(camera);
}

/*
 * Close the camera session
 */
EdsError closeCameraSession(EdsCameraRef camera) {
    return EdsCloseSession(camera);
}

/*
 * Take a photo using the camera
 */
EdsError takePhoto(EdsCameraRef camera) {
    EdsError error;
    
    // Send the take picture command
    error = EdsSendCommand(camera, kEdsCameraCommand_TakePicture, 0);
    
    if (error == EDS_ERR_OK) {
        // Wait a moment for the camera to process the command
        printf("   (Camera is processing...)\n");
        sleep(3); // Give camera time to capture and process
    }
    
    return error;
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
    
    // Get the first folder in DCIM (usually 100CANON, 101CANON, etc.)
    error = EdsGetChildCount(dcimDir, &folderCount);
    if (error != EDS_ERR_OK || folderCount == 0) {
        printf("   ✗ No folders found in DCIM\n");
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
    // Get the last (most recent) folder
    error = EdsGetChildAtIndex(dcimDir, folderCount - 1, &folderDir);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get image folder\n");
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return error;
    }
    
    printf("   (Found image folder, searching for images...)\n");
    
    // Get images in the folder
    error = EdsGetChildCount(folderDir, &imageCount);
    if (error != EDS_ERR_OK || imageCount == 0) {
        printf("   ✗ No images found in folder\n");
        EdsRelease(folderDir);
        EdsRelease(dcimDir);
        EdsRelease(volume);
        return EDS_ERR_FILE_NOT_FOUND;
    }
    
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
    snprintf(filename, sizeof(filename), "/tmp/camera_image_%ld.jpg", time(NULL));
    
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
        printf("   (Trying download without known file size...)\n");
        error = EdsDownload(imageItem, 50 * 1024 * 1024, stream); // 50MB buffer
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
    
    // Clean up
    EdsRelease(imageItem);
    EdsRelease(folderDir);
    EdsRelease(dcimDir);
    EdsRelease(volume);
    
    return EDS_ERR_OK;
}

/*
 * Terminate the EDSDK
 */
EdsError terminateSDK(void) {
    return EdsTerminateSDK();
}

/*
 * Print error information
 */
void printError(EdsError error, const char *operation) {
    printf("   ✗ Error in %s: ", operation);
    
    switch (error) {
        case EDS_ERR_OK:
            printf("No error");
            break;
        case EDS_ERR_UNIMPLEMENTED:
            printf("Unimplemented functionality");
            break;
        case EDS_ERR_INTERNAL_ERROR:
            printf("Internal error");
            break;
        case EDS_ERR_MEM_ALLOC_FAILED:
            printf("Memory allocation failed");
            break;
        case EDS_ERR_MEM_FREE_FAILED:
            printf("Memory free failed");
            break;
        case EDS_ERR_OPERATION_CANCELLED:
            printf("Operation cancelled");
            break;
        case EDS_ERR_INCOMPATIBLE_VERSION:
            printf("Incompatible version");
            break;
        case EDS_ERR_NOT_SUPPORTED:
            printf("Not supported");
            break;
        case EDS_ERR_UNEXPECTED_EXCEPTION:
            printf("Unexpected exception");
            break;
        case EDS_ERR_PROTECTION_VIOLATION:
            printf("Protection violation");
            break;
        case EDS_ERR_MISSING_SUBCOMPONENT:
            printf("Missing subcomponent");
            break;
        case EDS_ERR_SELECTION_UNAVAILABLE:
            printf("Selection unavailable");
            break;
        case EDS_ERR_INVALID_HANDLE:
            printf("Invalid handle");
            break;
        case EDS_ERR_INVALID_PARAMETER:
            printf("Invalid parameter");
            break;
        case EDS_ERR_DEVICE_INVALID:
            printf("Invalid device volume");
            break;
        case EDS_ERR_INVALID_OBJECTFORMATCODE:
            printf("Invalid object");
            break;
        case EDS_ERR_HANDLE_NOT_FOUND:
            printf("Object not found");
            break;
        case EDS_ERR_TAKE_PICTURE_AF_NG:
            printf("Take picture AF failed");
            break;
        case EDS_ERR_TAKE_PICTURE_RESERVED:
            printf("Take picture reserved");
            break;
        case EDS_ERR_TAKE_PICTURE_MIRROR_UP_NG:
            printf("Take picture mirror up failed");
            break;
        case EDS_ERR_TAKE_PICTURE_SENSOR_CLEANING_NG:
            printf("Take picture sensor cleaning failed");
            break;
        case EDS_ERR_TAKE_PICTURE_SILENCE_NG:
            printf("Take picture silence failed");
            break;
        case EDS_ERR_TAKE_PICTURE_NO_CARD_NG:
            printf("Take picture no card");
            break;
        case EDS_ERR_TAKE_PICTURE_CARD_NG:
            printf("Take picture card error");
            break;
        case EDS_ERR_TAKE_PICTURE_CARD_PROTECT_NG:
            printf("Take picture card protected");
            break;
        case EDS_ERR_LAST_GENERIC_ERROR_PLUS_ONE:
            printf("Last generated error");
            break;
        case EDS_ERR_SESSION_NOT_OPEN:
            printf("Session not open");
            break;
        case EDS_ERR_INVALID_TRANSACTIONID:
            printf("Invalid transaction ID");
            break;
        case EDS_ERR_INCOMPLETE_TRANSFER:
            printf("Incomplete transfer");
            break;
        case EDS_ERR_INVALID_STRAGEID:
            printf("Invalid storage ID");
            break;
        case EDS_ERR_DEVICE_BUSY:
            printf("Device busy");
            break;
        case EDS_ERR_INVALID_CODE_FORMAT:
            printf("Invalid parameter format");
            break;
        case EDS_ERR_SELF_TEST_FAILED:
            printf("Self test failed");
            break;
        case EDS_ERR_PARTIAL_DELETION:
            printf("Partial deletion");
            break;
        case EDS_ERR_SPECIFICATION_BY_FORMAT_UNSUPPORTED:
            printf("Specification by format unsupported");
            break;
        case EDS_ERR_NOT_CAMERA_SUPPORT_SDK_VERSION:
            printf("Camera does not support SDK version");
            break;
        case EDS_ERR_COMM_DISCONNECTED:
            printf("Communication disconnected");
            break;
        case EDS_ERR_COMM_DEVICE_INCOMPATIBLE:
            printf("Device incompatible");
            break;
        case EDS_ERR_COMM_PORT_IS_IN_USE:
            printf("Communication port is in use");
            break;
        case EDS_ERR_COMM_BUFFER_FULL:
            printf("Communication buffer full");
            break;
        case EDS_ERR_COMM_USB_BUS_ERR:
            printf("USB bus error");
            break;
        default:
            printf("Unknown error (0x%08lX)", (unsigned long)error);
            break;
    }
    printf("\n");
}
