# SerialTest Project - Serial Commands Reference

This README documents the custom Serial commands implemented in the SerialTest Arduino project.
![Alt text](img/image.JPEG)
## Available Commands

### Basic Commands
- `hello` - Returns "Hello, World!"
- `blink <delay>` - Starts LED blinking with specified delay in milliseconds
- `stop_blink` - Stops LED blinking
- `start_worm <delay>` - Starts worm animation with specified delay
- `stop_worm` - Stops worm animation

### Data Commands
- `write <binary1> <binary2>` - Writes binary data to shift registers
- `toggle <n>` - Toggles the nth LED (1-16)

## Command Usage Examples

```
hello
blink 500
stop_blink
start_worm 200
stop_worm
write 10101010 11110000
toggle 5
```

## Command Details

### `hello`
- **Purpose**: Simple test command to verify Serial communication
- **Response**: "Hello, World!"

### `blink <delay>`
- **Purpose**: Starts LED blinking on pin 13
- **Parameter**: `<delay>` - Blink interval in milliseconds
- **Example**: `blink 500` (blinks every 500ms)
- **Response**: "Blinking for [delay] ms"

### `stop_blink`
- **Purpose**: Stops the LED blinking
- **Response**: "Stopped blinking"

### `start_worm <delay>`
- **Purpose**: Starts worm animation on shift registers
- **Parameter**: `<delay>` - Animation speed in milliseconds
- **Example**: `start_worm 200` (updates every 200ms)
- **Response**: "Worming for [delay] ms"

### `stop_worm`
- **Purpose**: Stops the worm animation
- **Response**: "Worm stopped."

### `write <binary1> <binary2>`
- **Purpose**: Writes binary data to two 8-bit shift registers
- **Parameters**: 
  - `<binary1>` - 8-bit binary string for first register (e.g., "10101010")
  - `<binary2>` - 8-bit binary string for second register (e.g., "11110000")
- **Example**: `write 10101010 11110000`
- **Response**: "Data written: [binary1] [binary2]"

### `toggle <n>`
- **Purpose**: Toggles the nth LED (1-16) connected to shift registers
- **Parameter**: `<n>` - LED number from 1 to 16
- **Example**: `toggle 5` (toggles the 5th LED)
- **Response**: "Toggling [n]th led."

## Hardware Setup

This project uses:
- LED on pin 13 for blinking
- 2 74HC595 shift registers on pins 8, 5, and 6
- 16 LEDs connected to the shift register outputs

## Serial Configuration

- **Baud Rate**: 115200
- **Line Ending**: Newline character (`\n`)
- **Command Format**: `command [parameter1] [parameter2] ...`

## Notes

- Commands are case-sensitive
- Parameters must be separated by spaces
- Binary strings for `write` command must be exactly 8 characters (0s and 1s)
- LED numbering for `toggle` starts from 1 (not 0)
- The worm animation creates a moving light pattern across the 16 LEDs
