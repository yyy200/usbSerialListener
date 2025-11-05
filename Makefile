# Makefile for Canon EOS Camera Photo Trigger
# Compiles camera_trigger.c with EDSDK library

# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -framework CoreFoundation -framework IOKit

# EDSDK paths
EDSDK_INCLUDE = -I./EDSDK/Header
EDSDK_LIB = -F./EDSDK/Framework -F/Library/Frameworks
EDSDK_FRAMEWORK = -framework EDSDK

# Source and target
SOURCE = camera_trigger.c
TARGET = camera_trigger
SERIAL_SOURCE = serial_camera_listener.c
SERIAL_TARGET = serial_camera_listener
GIF_SOURCE = image_to_gif_simple.c
GIF_TARGET = image_to_gif

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) $(EDSDK_INCLUDE) -o $(TARGET) $(SOURCE) $(EDSDK_LIB) $(EDSDK_FRAMEWORK) $(LDFLAGS)

# Build the serial camera listener
$(SERIAL_TARGET): $(SERIAL_SOURCE)
	$(CC) $(CFLAGS) $(EDSDK_INCLUDE) -o $(SERIAL_TARGET) $(SERIAL_SOURCE) $(EDSDK_LIB) $(EDSDK_FRAMEWORK) $(LDFLAGS)

# Build the image to GIF converter
$(GIF_TARGET): $(GIF_SOURCE)
	$(CC) $(CFLAGS) -o $(GIF_TARGET) $(GIF_SOURCE)

# Clean build artifacts
clean:
	rm -f $(TARGET) $(SERIAL_TARGET) $(GIF_TARGET)

# Install EDSDK framework (if needed)
install-edsdk:
	@echo "Installing EDSDK framework..."
	@if [ ! -d "/Library/Frameworks/EDSDK.framework" ]; then \
		echo "Copying EDSDK.framework to /Library/Frameworks/"; \
		sudo cp -R ./EDSDK/Framework/EDSDK.framework /Library/Frameworks/; \
		echo "EDSDK framework installed successfully"; \
	else \
		echo "EDSDK framework already installed"; \
	fi

# Uninstall EDSDK framework
uninstall-edsdk:
	@echo "Uninstalling EDSDK framework..."
	sudo rm -rf /Library/Frameworks/EDSDK.framework
	@echo "EDSDK framework uninstalled"

# Run the program
run: $(TARGET)
	./$(TARGET)

# Run the serial camera listener
run-serial: $(SERIAL_TARGET)
	./$(SERIAL_TARGET)

# Run the image to GIF converter
run-gif: $(GIF_TARGET)
	./$(GIF_TARGET)

# Help target
help:
	@echo "Available targets:"
	@echo "  all          - Build the camera_trigger executable (default)"
	@echo "  clean        - Remove build artifacts"
	@echo "  install-edsdk - Install EDSDK framework to system"
	@echo "  uninstall-edsdk - Uninstall EDSDK framework from system"
	@echo "  run          - Build and run the program"
	@echo "  run-serial   - Build and run the serial camera listener"
	@echo "  run-gif      - Build and run the image to GIF converter"
	@echo "  help         - Show this help message"
	@echo ""
	@echo "Usage:"
	@echo "  make                    # Build the program"
	@echo "  make install-edsdk     # Install EDSDK framework (requires sudo)"
	@echo "  make run               # Build and run the program"

.PHONY: all clean install-edsdk uninstall-edsdk run help
