/*
 * camera_diagnostic.c - EDSDK Camera Diagnostic Tool
 * 
 * This program provides detailed diagnostic information about EDSDK and camera detection
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// EDSDK includes (with compatibility wrapper)
#include "edsdk_wrapper.h"

int main(int argc, char *argv[]) {
    (void)argc;  // Suppress unused parameter warning
    (void)argv;   // Suppress unused parameter warning
    
    EdsError error = EDS_ERR_OK;
    EdsCameraListRef cameraList = NULL;
    EdsUInt32 cameraCount = 0;
    
    printf("EDSDK Camera Diagnostic Tool\n");
    printf("===========================\n\n");
    
    // Step 1: Initialize the EDSDK
    printf("1. Initializing EDSDK...\n");
    error = EdsInitializeSDK();
    if (error != EDS_ERR_OK) {
        printf("   ✗ EDSDK initialization failed: 0x%08lX\n", (unsigned long)error);
        return 1;
    }
    printf("   ✓ EDSDK initialized successfully\n\n");
    
    // Step 2: Get camera list
    printf("2. Searching for cameras...\n");
    error = EdsGetCameraList(&cameraList);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get camera list: 0x%08lX\n", (unsigned long)error);
        EdsTerminateSDK();
        return 1;
    }
    
    // Check camera count
    error = EdsGetChildCount(cameraList, &cameraCount);
    if (error != EDS_ERR_OK) {
        printf("   ✗ Failed to get camera count: 0x%08lX\n", (unsigned long)error);
        EdsRelease(cameraList);
        EdsTerminateSDK();
        return 1;
    }
    
    printf("   ✓ Found %d camera(s)\n\n", (int)cameraCount);
    
    if (cameraCount == 0) {
        printf("No cameras detected. Possible causes:\n");
        printf("- Camera not in PC connection mode\n");
        printf("- Camera in use by another application\n");
        printf("- EDSDK framework not properly installed\n");
        printf("- Camera not compatible with EDSDK\n");
        printf("- USB connection issues\n\n");
        
        printf("Troubleshooting steps:\n");
        printf("1. Check camera is in PC connection mode (not MTP)\n");
        printf("2. Close all Canon software (EOS Utility, etc.)\n");
        printf("3. Try disconnecting and reconnecting camera\n");
        printf("4. Check camera is powered on\n");
        printf("5. Try different USB cable/port\n");
        printf("6. Install EDSDK framework: sudo make install-edsdk\n\n");
        
        EdsRelease(cameraList);
        EdsTerminateSDK();
        return 1;
    }
    
    // If we get here, cameras were found
    printf("Camera(s) detected successfully!\n");
    printf("You can now run: ./camera_trigger\n\n");
    
    EdsRelease(cameraList);
    EdsTerminateSDK();
    
    return 0;
}
