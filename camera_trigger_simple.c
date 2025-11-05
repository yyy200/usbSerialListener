/*
 * camera_trigger_simple.c - Simple Canon EOS Camera Photo Trigger
 * 
 * This version just takes the photo without downloading it.
 * The image will be saved to the camera's memory card.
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
    
    printf("Simple Canon EOS Camera Photo Trigger\n");
    printf("======================================\n\n");
    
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
    error = openCameraSession(camera);
    if (error != EDS_ERR_OK) {
        printError(error, "Opening camera session");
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
    printf("   ✓ Photo captured successfully!\n");
    printf("   ✓ Image saved to camera memory card\n\n");
    
    // Step 6: Clean up
    printf("5. Cleaning up...\n");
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
    printf("Check your camera's memory card for the captured image.\n");
    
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
            printf("Invalid device");
            break;
        case EDS_ERR_INVALID_OBJECTFORMATCODE:
            printf("Invalid object format");
            break;
        case EDS_ERR_HANDLE_NOT_FOUND:
            printf("Handle not found");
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
            printf("Invalid code format");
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
