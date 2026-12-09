/**
 * Smart Home Lighting & Fan Automation System Powered by Bluetooth
 *
 * Hardware:
 *  - Arduino Uno / Nano (ATmega328P)
 *  - HC-05 Bluetooth Module (9600 baud, SoftwareSerial on D10/D11)
 *  - 4-Channel 5V Relay Module (D2: Light 1, D3: Light 2, D4: Fan 1, D5: Fan 2)
 *  - Optional Manual Wall Switches (D6..D9 with INPUT_PULLUP to GND)
 */

#include "ApplianceController.h"
#include <EEPROM.h>
#include <SoftwareSerial.h>

// ---------------- Configuration ----------------
#define BT_RX_PIN 10 // Connect to HC-05 TX
#define BT_TX_PIN 11 // Connect to HC-05 RX (via 1k/2k voltage divider)
#define BT_BAUD_RATE 9600
#define USB_BAUD_RATE 9600

// Most 5V optocoupler relay modules are Active-LOW (LOW turns the relay ON).
// Set to false if your relay module is Active-HIGH.
#define RELAY_ACTIVE_LOW true

// Persist appliance states in EEPROM across power cycles
#define ENABLE_EEPROM_PERSISTENCE true
#define EEPROM_MAGIC_ADDR 0
#define EEPROM_STATE_ADDR 1
#define EEPROM_MAGIC_BYTE 0xA5

// Debounce interval for physical wall switches (ms)
#define SWITCH_DEBOUNCE_MS 50

const uint8_t RELAY_PINS[ApplianceController::MAX_APPLIANCES] = {2, 3, 4, 5};
const uint8_t SWITCH_PINS[ApplianceController::MAX_APPLIANCES] = {6, 7, 8, 9};

// ---------------- Globals ----------------
SoftwareSerial btSerial(BT_RX_PIN, BT_TX_PIN);

void sendResponse(const char *msg, void * /*ctx*/) {
  btSerial.print(msg);
  Serial.print(msg);
}

ApplianceController controller(sendResponse, nullptr);

uint8_t lastSavedMask = 0;
bool lastSwitchReading[ApplianceController::MAX_APPLIANCES] = {HIGH, HIGH, HIGH,
                                                               HIGH};
bool stableSwitchState[ApplianceController::MAX_APPLIANCES] = {HIGH, HIGH, HIGH,
                                                               HIGH};
uint32_t lastDebounceTime[ApplianceController::MAX_APPLIANCES] = {0, 0, 0, 0};

// ---------------- Hardware Helpers ----------------
void applyRelaysToHardware() {
  for (uint8_t i = 0; i < ApplianceController::MAX_APPLIANCES; ++i) {
    bool isOn = controller.getState(i);
    uint8_t pinLevel =
        RELAY_ACTIVE_LOW ? (isOn ? LOW : HIGH) : (isOn ? HIGH : LOW);
    digitalWrite(RELAY_PINS[i], pinLevel);
  }
  digitalWrite(LED_BUILTIN, controller.anyOn() ? HIGH : LOW);
}

void saveStateIfChanged() {
#if ENABLE_EEPROM_PERSISTENCE
  uint8_t currentMask = controller.getStateMask();
  if (currentMask != lastSavedMask) {
    EEPROM.update(EEPROM_MAGIC_ADDR, EEPROM_MAGIC_BYTE);
    EEPROM.update(EEPROM_STATE_ADDR, currentMask);
    lastSavedMask = currentMask;
  }
#endif
}

void loadSavedState() {
#if ENABLE_EEPROM_PERSISTENCE
  if (EEPROM.read(EEPROM_MAGIC_ADDR) == EEPROM_MAGIC_BYTE) {
    uint8_t savedMask = EEPROM.read(EEPROM_STATE_ADDR) & 0x0F;
    controller.loadStateMask(savedMask);
    lastSavedMask = savedMask;
  }
#endif
}

void pollPhysicalSwitches(uint32_t nowMs) {
  for (uint8_t i = 0; i < ApplianceController::MAX_APPLIANCES; ++i) {
    bool reading = digitalRead(SWITCH_PINS[i]);

    if (reading != lastSwitchReading[i]) {
      lastDebounceTime[i] = nowMs;
      lastSwitchReading[i] = reading;
    }

    if ((nowMs - lastDebounceTime[i]) >= SWITCH_DEBOUNCE_MS) {
      if (reading != stableSwitchState[i]) {
        stableSwitchState[i] = reading;
        // Trigger toggle on falling edge (button press / switch closed to GND)
        if (stableSwitchState[i] == LOW) {
          controller.toggleAppliance(i);
          applyRelaysToHardware();
          saveStateIfChanged();
        }
      }
    }
  }
}

// ---------------- Arduino Entry Points ----------------
void setup() {
  pinMode(LED_BUILTIN, OUTPUT);

  for (uint8_t i = 0; i < ApplianceController::MAX_APPLIANCES; ++i) {
    // Pre-write OFF level before setting OUTPUT to avoid relay chatter at boot
    digitalWrite(RELAY_PINS[i], RELAY_ACTIVE_LOW ? HIGH : LOW);
    pinMode(RELAY_PINS[i], OUTPUT);

    pinMode(SWITCH_PINS[i], INPUT_PULLUP);
    lastSwitchReading[i] = digitalRead(SWITCH_PINS[i]);
    stableSwitchState[i] = lastSwitchReading[i];
  }

  Serial.begin(USB_BAUD_RATE);
  btSerial.begin(BT_BAUD_RATE);

  loadSavedState();
  applyRelaysToHardware();

  sendResponse("\r\nSmart Home Bluetooth Controller Ready.\r\n", nullptr);
  controller.printHelp();
}

void loop() {
  uint32_t nowMs = millis();

  while (btSerial.available() > 0) {
    char c = static_cast<char>(btSerial.read());
    controller.processByte(c, nowMs);
    applyRelaysToHardware();
    saveStateIfChanged();
  }

  // Also allow testing/control over USB Serial Monitor
  while (Serial.available() > 0) {
    char c = static_cast<char>(Serial.read());
    controller.processByte(c, nowMs);
    applyRelaysToHardware();
    saveStateIfChanged();
  }

  pollPhysicalSwitches(nowMs);

  controller.update(nowMs);
  applyRelaysToHardware();
  saveStateIfChanged();
}
