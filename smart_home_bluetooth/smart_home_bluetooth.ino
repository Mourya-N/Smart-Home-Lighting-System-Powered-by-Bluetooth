/*
 * Smart Home Lighting & Fan Automation System Powered by Bluetooth
 *
 * Hardware:
 *  - Arduino Uno / Nano
 *  - HC-05 Bluetooth Module (TX -> D10, RX -> D11 via 1k/2k voltage divider)
 *  - 4-Channel 5V Relay Module (D2: Light 1, D3: Light 2, D4: Fan 1, D5: Fan 2)
 *  - Optional Physical Switches (D6-D9 to GND using INPUT_PULLUP)
 */

#include <SoftwareSerial.h>

// HC-05 Bluetooth pins (RX, TX)
SoftwareSerial bluetooth(10, 11);

// Most 5V relay modules are Active-LOW (LOW = ON, HIGH = OFF)
const bool RELAY_ACTIVE_LOW = true;

const int NUM_DEVICES = 4;
const int RELAY_PINS[NUM_DEVICES]  = {2, 3, 4, 5}; // Light 1, Light 2, Fan 1, Fan 2
const int SWITCH_PINS[NUM_DEVICES] = {6, 7, 8, 9}; // Optional manual wall switches
const char* DEVICE_NAMES[NUM_DEVICES] = {"Light 1", "Light 2", "Fan 1", "Fan 2"};

bool deviceState[NUM_DEVICES] = {false, false, false, false};
bool lastSwitchState[NUM_DEVICES] = {HIGH, HIGH, HIGH, HIGH};

void setDevice(int index, bool on) {
    deviceState[index] = on;
    int level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
    digitalWrite(RELAY_PINS[index], level);

    String msg = String(DEVICE_NAMES[index]) + (on ? ": ON" : ": OFF");
    bluetooth.println(msg);
    Serial.println(msg);
}

void setAllDevices(bool on) {
    for (int i = 0; i < NUM_DEVICES; i++) {
        deviceState[i] = on;
        int level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
        digitalWrite(RELAY_PINS[i], level);
    }
    String msg = on ? "ALL APPLIANCES: ON" : "ALL APPLIANCES: OFF";
    bluetooth.println(msg);
    Serial.println(msg);
}

void printStatus() {
    bluetooth.println("--- STATUS ---");
    for (int i = 0; i < NUM_DEVICES; i++) {
        bluetooth.println(String(DEVICE_NAMES[i]) + (deviceState[i] ? ": ON" : ": OFF"));
    }
}

void handleCommand(char cmd) {
    switch (cmd) {
        case 'A': setDevice(0, true);  break; // Light 1 ON
        case 'a': setDevice(0, false); break; // Light 1 OFF
        case 'B': setDevice(1, true);  break; // Light 2 ON
        case 'b': setDevice(1, false); break; // Light 2 OFF
        case 'C': setDevice(2, true);  break; // Fan 1 ON
        case 'c': setDevice(2, false); break; // Fan 1 OFF
        case 'D': setDevice(3, true);  break; // Fan 2 ON
        case 'd': setDevice(3, false); break; // Fan 2 OFF

        case '1': setDevice(0, !deviceState[0]); break; // Toggle Light 1
        case '2': setDevice(1, !deviceState[1]); break; // Toggle Light 2
        case '3': setDevice(2, !deviceState[2]); break; // Toggle Fan 1
        case '4': setDevice(3, !deviceState[3]); break; // Toggle Fan 2

        case 'X': setAllDevices(true);  break; // All ON
        case 'x':
        case '0': setAllDevices(false); break; // All OFF

        case 'S':
        case 's':
        case '?': printStatus(); break;

        default: break; // Ignore whitespace/newlines
    }
}

void setup() {
    Serial.begin(9600);
    bluetooth.begin(9600);

    for (int i = 0; i < NUM_DEVICES; i++) {
        digitalWrite(RELAY_PINS[i], RELAY_ACTIVE_LOW ? HIGH : LOW);
        pinMode(RELAY_PINS[i], OUTPUT);
        pinMode(SWITCH_PINS[i], INPUT_PULLUP);
        lastSwitchState[i] = digitalRead(SWITCH_PINS[i]);
    }

    bluetooth.println("Smart Home Bluetooth Ready (Send A/a, B/b, C/c, D/d, 1-4, X/x, S)");
    Serial.println("Smart Home Bluetooth Ready.");
}

void loop() {
    // Check Bluetooth commands from phone/laptop
    while (bluetooth.available() > 0) {
        handleCommand(bluetooth.read());
    }

    // Also allow testing via USB Serial Monitor
    while (Serial.available() > 0) {
        handleCommand(Serial.read());
    }

    // Check optional physical wall switches
    for (int i = 0; i < NUM_DEVICES; i++) {
        bool current = digitalRead(SWITCH_PINS[i]);
        if (lastSwitchState[i] == HIGH && current == LOW) {
            delay(50); // Simple debounce
            if (digitalRead(SWITCH_PINS[i]) == LOW) {
                setDevice(i, !deviceState[i]);
            }
        }
        lastSwitchState[i] = current;
    }
}
