# Serial Camera Listener

A program that listens on a serial port for camera commands and executes them using the Canon EDSDK.

## Features

- **Serial Command Interface**: Listens for commands in format `[cmd]:command-name`
- **Camera Control**: Takes photos using Canon EDSDK
- **Real-time Communication**: Bidirectional serial communication
- **Command Processing**: Parses and executes camera commands
- **Status Reporting**: Sends confirmation messages back to serial port

## Programs

### 1. `serial_camera_listener` - Main Listener Program

Listens on serial port and executes camera commands.

**Usage:**

```bash
./serial_camera_listener <device> <baud> [--crlf] [--no-echo]
```

**Example:**

```bash
./serial_camera_listener /dev/cu.usbserial-1410 115200 --crlf
```

### 2. `serial_command_sender` - Test Program

Sends commands to the listener for testing.

**Usage:**

```bash
./serial_command_sender <device> <baud>
```

**Example:**

```bash
./serial_command_sender /dev/cu.usbserial-1410 115200
```

## Commands and Messages

### Available Commands

| Command               | Description       | Response                                      |
| --------------------- | ----------------- | --------------------------------------------- |
| `[cmd]:capture-start` | Take a photo      | `[cmd]:capture-done` or `[cmd]:capture-error` |
| `[cmd]:status`        | Get system status | `[cmd]:status-ok`                             |
| `[cmd]:quit`          | Exit program      | `[cmd]:quit-ack`                              |

### Available Messages

| Message              | Description     | Response                 |
| -------------------- | --------------- | ------------------------ |
| `[msg]:ping`         | Ping test       | `[msg]:pong`             |
| `[msg]:hello`        | Hello message   | `[msg]:hello-back`       |
| `[msg]:log:message`  | Log message     | `[msg]:log-received`     |
| `[msg]:data:content` | Data message    | `[msg]:data-received`    |
| `[msg]:any-text`     | Generic message | `[msg]:message-received` |

### Format

- **Commands** must start with `[cmd]:` followed by the command name
- **Messages** must start with `[msg]:` followed by the message content

**Examples:**

**Commands:**

- `[cmd]:capture-start` - Triggers photo capture
- `[cmd]:status` - Requests system status
- `[cmd]:quit` - Exits the program

**Messages:**

- `[msg]:ping` - Ping test
- `[msg]:hello` - Hello message
- `[msg]:log:system started` - Log message
- `[msg]:data:sensor1:25.5` - Data message
- `[msg]:custom message` - Generic message

## Setup Instructions

### 1. Install EDSDK Framework

```bash
sudo make install-edsdk
```

### 2. Connect Camera

- Connect Canon EOS camera via USB
- Set camera to **PC connection mode**
- Ensure camera is powered on

### 3. Build Programs

```bash
make serial_camera_listener
make serial_command_sender
```

### 4. Run the Listener

```bash
./serial_camera_listener /dev/cu.usbserial-1410 115200
```

### 5. Test with Command Sender

In another terminal:

```bash
./serial_command_sender /dev/cu.usbserial-1410 115200
```

## Example Session

### Starting the Listener

```bash
$ ./serial_camera_listener /dev/cu.usbserial-1410 115200
Initializing camera system...
Camera system ready
Serial Camera Listener Started
==============================
Listening on /dev/cu.usbserial-1410 @ 115200 baud
Send commands in format: [cmd]:command-name
Available commands:
  [cmd]:capture-start - Take a photo
  [cmd]:status - Get system status
  [cmd]:quit - Exit program
Press Ctrl-C to quit

Sent: [cmd]:ready
```

### Sending Commands and Messages

```bash
$ ./serial_command_sender /dev/cu.usbserial-1410 115200
Serial Command Sender
========================
Connected to /dev/cu.usbserial-1410 @ 115200 baud
Type commands and press Enter to send
Available commands:
  [cmd]:capture-start - Take a photo
  [cmd]:status - Get system status
  [cmd]:quit - Exit program
Available messages:
  [msg]:ping - Ping test
  [msg]:hello - Hello message
  [msg]:log:message - Log message
  [msg]:data:content - Data message
  [msg]:any-text - Generic message
Type 'quit' to exit

Enter command: [msg]:ping
Sent: [msg]:ping
Response: [msg]:pong

Enter command: [msg]:hello
Sent: [msg]:hello
Response: [msg]:hello-back

Enter command: [msg]:log:system started
Sent: [msg]:log:system started
Response: [msg]:log-received

Enter command: [cmd]:status
Sent: [cmd]:status
Response: [cmd]:status-ok

Enter command: [cmd]:capture-start
Sent: [cmd]:capture-start
Response: [cmd]:capture-done

Enter command: [msg]:data:sensor1:25.5
Sent: [msg]:data:sensor1:25.5
Response: [msg]:data-received

Enter command: quit
```

## Technical Details

### Serial Communication

- **Baud Rate**: Configurable (115200 recommended)
- **Data Format**: 8N1 (8 data bits, no parity, 1 stop bit)
- **Flow Control**: None
- **Line Endings**: Configurable (CRLF or LF)

### Camera Integration

- **SDK**: Canon EDSDK v13.19.10
- **Connection**: USB
- **Session Management**: Automatic initialization and cleanup
- **Error Handling**: Comprehensive error reporting

### Command Processing

- **Format**: `[cmd]:command-name`
- **Parsing**: String-based command recognition
- **Execution**: Switch-case command handling
- **Response**: Immediate feedback via serial port

## Troubleshooting

### Camera Not Found

```
No cameras found
```

**Solutions:**

- Ensure camera is in PC connection mode
- Close Canon EOS Utility or other camera software
- Try disconnecting and reconnecting camera
- Check camera is powered on

### Serial Port Issues

```
open: No such file or directory
```

**Solutions:**

- Check device path (e.g., `/dev/cu.usbserial-1410`)
- Ensure device exists: `ls /dev/cu.*`
- Check permissions: `ls -l /dev/cu.usbserial-1410`

### Communication Errors

```
Communication port is in use
```

**Solutions:**

- Close other programs using the serial port
- Try a different USB port
- Restart the system

## File Structure

```
usbSeriallistener/
├── serial_camera_listener.c    # Main listener program
├── serial_command_sender.c     # Test command sender
├── camera_trigger.c            # Original camera trigger
├── edsdk_wrapper.h             # EDSDK compatibility wrapper
├── Makefile                    # Build system
└── README_serial_camera.md     # This documentation
```

## Build Targets

```bash
make serial_camera_listener     # Build listener
make serial_command_sender      # Build command sender
make clean                      # Clean build artifacts
make help                       # Show all targets
```

## Integration Examples

### Python Integration

```python
import serial
import time

# Connect to serial port
ser = serial.Serial('/dev/cu.usbserial-1410', 115200)

# Send ping message
ser.write(b'[msg]:ping\n')
response = ser.readline()
print(f"Ping response: {response.decode()}")

# Send capture command
ser.write(b'[cmd]:capture-start\n')
response = ser.readline()
print(f"Capture response: {response.decode()}")

# Send log message
ser.write(b'[msg]:log:Python script started\n')
response = ser.readline()
print(f"Log response: {response.decode()}")

# Close connection
ser.close()
```

### Arduino Integration

```cpp
void setup() {
  Serial.begin(115200);
}

void loop() {
  // Send ping message
  Serial.println("[msg]:ping");
  delay(1000);

  // Send capture command
  Serial.println("[cmd]:capture-start");

  // Wait for response
  if (Serial.available()) {
    String response = Serial.readString();
    Serial.print("Response: ");
    Serial.println(response);
  }

  // Send log message
  Serial.println("[msg]:log:Arduino loop running");
  delay(1000);

  delay(5000); // Wait 5 seconds
}
```

This system provides a complete solution for remote camera control via serial communication!
