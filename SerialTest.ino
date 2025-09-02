bool ledState = LOW;  // Initial LED state
int LED_PIN = 13;     // LED pin
// Pin definitions
const int dataPin = 8;   // SER on 74HC595 (D2)
const int clockPin = 5;  // SRCLK on 74HC595 (D3)
const int latchPin = 6;  // RCLK on 74HC595 (D4)

const int MAX_TIMERS = 10;  // Maximum number of concurrent timers
int user_delay = 0;         // Global variable to store the delay from serial input
byte data1 = 0;
byte data2 = 0;

typedef void (*Callback)();  // Type definition for callback functions

struct Timer {
  bool active = false;            // Is the timer active?
  unsigned long delay;            // Delay in milliseconds
  unsigned long startTime;        // When the timer was started
  Callback callback;              // Function to call when delay expires
  Callback deactivationCallback;  // Function to call when timer is deactivated
};

Timer timers[MAX_TIMERS];  // Array to hold multiple timers

// Initialize a new timer without activating it
int newTimer(unsigned long delay, Callback callback, Callback deactivationCallback = NULL) {
  for (int i = 0; i < MAX_TIMERS; i++) {
    if (!timers[i].active) {  // Find an inactive timer slot
      timers[i].delay = delay;
      timers[i].startTime = millis();
      timers[i].callback = callback;
      timers[i].deactivationCallback = deactivationCallback;
      timers[i].active = false;  // Remain inactive until explicitly started
      return i;                  // Return the index of the timer
    }
  }
  Serial.println("No available timer slots.");
  return -1;  // Indicate failure to initialize a timer
}

int ledBlinkTimer = -1;  // Timer index for LED blink
int worm = -1;
// Callback function to turn off the LED when the timer deactivates
void turnOff() {
  digitalWrite(LED_PIN, LOW);
}

// Function to stop a specific timer and call its deactivation callback
void stopTimer(int timerIndex) {
  if (timerIndex >= 0 && timerIndex < MAX_TIMERS && timers[timerIndex].active) {
    if (timers[timerIndex].deactivationCallback != NULL) {
      timers[timerIndex].deactivationCallback();
    }
    timers[timerIndex].active = false;
  }
}

// Function to start or restart a timer with a new delay
void startTimer(int timerIndex, int delay) {
  if (timerIndex >= 0 && timerIndex < MAX_TIMERS) {
    timers[timerIndex].active = true;
    timers[timerIndex].delay = delay;
    timers[timerIndex].startTime = millis();
  }
}

// Function to update timers and execute callbacks if delay has expired
void updateTimers() {
  unsigned long currentMillis = millis();
  for (int i = 0; i < MAX_TIMERS; i++) {
    if (timers[i].active && (currentMillis - timers[i].startTime >= timers[i].delay)) {
      timers[i].callback();                 // Execute the callback
      timers[i].startTime = currentMillis;  // Reset the timer for next interval (if needed)
    }
  }
}

// Callback function to toggle LED state
void blink_led() {
  ledState = !ledState;             // Toggle LED state
  digitalWrite(LED_PIN, ledState);  // Write the new state to the LED
}

// Function to write data to 74HC595
void writeData(byte data1, byte data2) {
  digitalWrite(latchPin, LOW);  // Set latch low to prepare for data shift
  shiftOut(dataPin, clockPin, MSBFIRST, data2);
  shiftOut(dataPin, clockPin, MSBFIRST, data1);
  delayMicroseconds(5);          // Small delay for stability
  digitalWrite(latchPin, HIGH);  // Latch the data to output pins
  delayMicroseconds(5);          // Short delay to stabilize outputs
  digitalWrite(latchPin, LOW);   // Set latch low again to prevent unintended latching
}

byte wormData1 = 0b10000000;
byte wormData2 = 0;
bool order = 0;
int n = 0;

void updateWorm() {
  if (order == 0) {        // Moving right
    if (wormData1 != 0) {  // Shift within wormData1
      wormData1 >>= 1;
      if (wormData1 == 0) {
        wormData2 = 0b10000000;  // Move to the leftmost bit of wormData2
      }
    } else {  // Shift within wormData2
      wormData2 >>= 1;
      if (wormData2 == 0b00000001) {
        order = 1;  // Change direction to left
      }
    }
  } else {                 // Moving left
    if (wormData2 != 0) {  // Shift within wormData2
      wormData2 <<= 1;
      if (wormData2 == 0) {
        wormData1 = 0b00000001;  // Move to the rightmost bit of wormData1
      }
    } else {  // Shift within wormData1
      wormData1 <<= 1;
      if (wormData1 == 0b10000000) {
        order = 0;  // Change direction to right
      }
    }
  }

  writeData(wormData1, wormData2);  // Output the current state to the shift registers
}

void turnOffWorm() {
  wormData1 = 0;
  wormData2 = 0;
  writeData(0, 0);
}
// Function to convert a byte to a binary string
String byteToBinaryString(byte data) {
  String binaryString = "";
  for (int i = 7; i >= 0; i--) {  // Loop through each bit
    if (data & (1 << i)) {        // Check if the bit at position i is 1
      binaryString += "1";
    } else {
      binaryString += "0";
    }
  }
  return binaryString;
}

void toggle(int n) {
  if (n< 8) {
    data2 = data2 ^ (1 << n);  // Convert first binary string to byte
    writeData(data1, data2);
  } else {
    data1 = data1 ^ (1 << (n - 8));  // Convert first binary string to byte
    writeData(data1, data2);
  }
  Serial.println("Toggling " + String(n + 1) + "nth led.");
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(dataPin, OUTPUT);
  pinMode(clockPin, OUTPUT);
  pinMode(latchPin, OUTPUT);

  // Initialize the LED blink timer but do not activate it
  ledBlinkTimer = newTimer(1000, blink_led, turnOff);
  if (ledBlinkTimer == -1) {
    Serial.println("Failed to initialize blink timer.");
  }
  worm = newTimer(1000, updateWorm, turnOffWorm);
  writeData(0, 0);
}

void loop() {
  updateTimers();  // Continuously update timers

  if (Serial.available() > 0) {
    String input = Serial.readStringUntil('\n');
    input.trim();

    // Parse input command and arguments into args[]
    String args[5];  // Array to store command and arguments (up to 5)
    int argCount = 0;

    int spaceIndex = input.indexOf(' ');
    while (spaceIndex != -1 && argCount < 5) {
      args[argCount++] = input.substring(0, spaceIndex);
      input = input.substring(spaceIndex + 1);
      spaceIndex = input.indexOf(' ');
    }
    args[argCount++] = input;  // Last part after the final space

    // Use args[0] as the command and args[1], args[2], ... as arguments
    String command = args[0];

    if (command == "hello") {
      Serial.println("Hello, World!");
    } else if (command == "blink" && argCount > 1) {
      // Blink command with delay argument
      user_delay = args[1].toInt();
      if (user_delay > 0) {
        Serial.println("Blinking for " + String(user_delay) + " ms");
        startTimer(ledBlinkTimer, user_delay);  // Activate the timer
      } else {
        Serial.println("Invalid delay provided.");
      }
    } else if (command == "stop_blink") {
      // Stop blinking
      if (ledBlinkTimer != -1) {
        stopTimer(ledBlinkTimer);
        Serial.println("Stopped blinking");
      } else {
        Serial.println("No active blink timer to stop.");
      }
    } else if (command == "start_worm" && argCount > 1) {
      // Start worm movement with delay argument
      user_delay = args[1].toInt();
      if (user_delay > 0) {
        Serial.println("Worming for " + String(user_delay) + " ms");
        startTimer(worm, user_delay);  // Activate the timer
      } else {
        Serial.println("Invalid delay provided.");
      }
    } else if (command == "stop_worm") {
      // Stop worm movement
      stopTimer(worm);
      Serial.println("Worm stopped.");
    } else if (command == "write" && argCount > 2) {
      // Write command with two binary data arguments
      byte data1 = (byte)strtol(args[1].c_str(), NULL, 2);  // Convert first binary string to byte
      byte data2 = (byte)strtol(args[2].c_str(), NULL, 2);  // Convert second binary string to byte
      writeData(data1, data2);
      Serial.println("Data written: " + byteToBinaryString(data1) + " " + byteToBinaryString(data2));
    } else if (command == "toggle" && argCount > 0) {
      // Write command with two binary data argumentsi
      int n = args[1].toInt() - 1;
      if (n >= 0 && n <= 15) {
          toggle(n);
      }else {
        Serial.println("Invalid command or insufficient arguments.");
      }
    } else {
      Serial.println("Invalid command or insufficient arguments.");
    }
  }
}
