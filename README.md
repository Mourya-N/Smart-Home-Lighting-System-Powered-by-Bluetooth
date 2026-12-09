# Smart Home Lighting & Fan Automation System (Bluetooth + Arduino)

An IoT-based smart home automation system written in **C++** for **Arduino** that lets users remotely control lights (bulbs) and fans over **Bluetooth (HC-05)** from a smartphone or laptop, while retaining optional physical wall-switch control and power-saving automation.

---

## Project Structure

```text
.
├── smart_home_bluetooth/
│   ├── smart_home_bluetooth.ino   # Main Arduino sketch (HC-05, Relays, Switches, EEPROM)
│   ├── ApplianceController.h      # C++ ApplianceController class header
│   └── ApplianceController.cpp    # C++ command parser, state & timer implementation
├── tests/
│   └── test_controller.cpp        # Host C++ unit tests for ApplianceController
└── README.md                      # Wiring diagram, command protocol & setup guide
```

---

## Hardware Required

| Component | Quantity | Purpose |
| :--- | :---: | :--- |
| **Arduino Uno / Nano** | 1 | Main microcontroller |
| **HC-05 Bluetooth Module** | 1 | Wireless serial communication (SPP, 9600 baud) |
| **4-Channel 5V Relay Module** | 1 | Switches AC/DC loads (2 lights + 2 fans) |
| **Light Bulbs + Holders** | 1–2 | Lighting loads |
| **Fan (DC or AC)** | 1–2 | Fan loads |
| **Push-Button / Wall Switches** *(optional)* | 1–4 | Local manual override |
| **Resistors (1 kΩ & 2 kΩ)** | 1 each | 5V → 3.3V voltage divider for HC-05 RX |
| **Jumper Wires & Breadboard** | — | Connections |

---

## Wiring & Pinout

### 1. HC-05 Bluetooth Module → Arduino
> **Important:** The HC-05 `RX` pin is **3.3V logic**. Use a `1 kΩ` / `2 kΩ` voltage divider from Arduino `D11` to `HC-05 RX` to prevent damaging the module.

| HC-05 Pin | Arduino Pin | Notes |
| :--- | :--- | :--- |
| `VCC` | `5V` | Power supply (3.6V–6V) |
| `GND` | `GND` | Common ground |
| `TXD` | `D10` | `SoftwareSerial` RX |
| `RXD` | `D11` *(via 1kΩ / 2kΩ divider)* | `SoftwareSerial` TX |

### 2. 4-Channel Relay Module → Arduino

| Relay Channel | Arduino Pin | Connected Appliance |
| :--- | :--- | :--- |
| `IN1` | `D2` | Light 1 (Bulb 1) |
| `IN2` | `D3` | Light 2 (Bulb 2) |
| `IN3` | `D4` | Fan 1 |
| `IN4` | `D5` | Fan 2 |
| `VCC` | `5V` | Relay coil power |
| `GND` | `GND` | Common ground |

*(Most 5V optocoupler relay boards are **Active-LOW**. If your board is Active-HIGH, set `#define RELAY_ACTIVE_LOW false` in `smart_home_bluetooth.ino`.)*

### 3. Optional Physical Switches → Arduino
Connect momentary push-buttons between `D6`–`D9` and `GND` (internal `INPUT_PULLUP` is enabled in firmware):
- `D6` → Toggle Light 1
- `D7` → Toggle Light 2
- `D8` → Toggle Fan 1
- `D9` → Toggle Fan 2

### ⚠️ Mains AC Electrical Safety Warning
If you are switching **110V / 220V AC** bulbs or ceiling fans through the relay:
- Wire **only the Live (Hot) wire** through the relay's `COM` and `NO` (Normally Open) terminals.
- Keep AC high-voltage wiring physically separated and insulated from the 5V Arduino/HC-05 side.
- Test first using low-voltage DC LEDs or the onboard relay indicator LEDs before connecting mains power.

---

## Bluetooth Command Protocol

Commands work from both **smartphone Bluetooth terminal/controller apps** and **laptop serial terminals** (9600 baud, NL/CR):

### Quick Single-Character Commands
| Command | Action |
| :--- | :--- |
| `A` / `a` | Light 1 ON / OFF |
| `B` / `b` | Light 2 ON / OFF |
| `C` / `c` | Fan 1 ON / OFF |
| `D` / `d` | Fan 2 ON / OFF |
| `1` – `4` | Toggle Appliance 1–4 immediately |
| `X` | Turn **ALL** appliances ON |
| `x` or `0` | Turn **ALL** appliances OFF (Power Saver) |
| `S` or `?` | Print current status of all appliances |
| `H` | Print command help menu |

### Text Commands (Case-Insensitive, Newline-Terminated)
- `LIGHT1 ON` / `LIGHT1 OFF` / `LIGHT1 TOGGLE` *(also `BULB1 ...`)*
- `LIGHT2 ON` / `LIGHT2 OFF` / `LIGHT2 TOGGLE` *(also `BULB2 ...`)*
- `FAN1 ON` / `FAN1 OFF` / `FAN1 TOGGLE`
- `FAN2 ON` / `FAN2 OFF` / `FAN2 TOGGLE`
- `ALL ON` / `ALL OFF`
- `TIMER <minutes>` *(e.g. `TIMER 30` turns everything off after 30 minutes; `TIMER 0` cancels)*
- `STATUS` / `HELP`

---

## How to Upload & Use

1. **Upload Firmware:**
   - Open `smart_home_bluetooth/smart_home_bluetooth.ino` in the **Arduino IDE**.
   - Disconnect the HC-05 `TX`/`RX` jumpers if using hardware serial, or leave them on `D10`/`D11` (SoftwareSerial does not interfere with USB upload).
   - Select your board (**Arduino Uno** or **Nano**) and COM port, then click **Upload**.
2. **Pair HC-05:**
   - Power on the Arduino. The HC-05 LED will blink rapidly.
   - Pair from your **phone** or **laptop** Bluetooth settings (default PIN: `1234` or `0000`).
3. **Control Appliances:**
   - **Phone:** Open *Serial Bluetooth Terminal* (Android) or a custom MIT App Inventor app, connect to `HC-05`, and send commands (`1`, `A`, `LIGHT1 ON`, `ALL OFF`, etc.).
   - **Laptop:** Connect to the paired HC-05 outgoing COM/serial port (`9600` baud) using Arduino Serial Monitor, PuTTY, Screen, or CoolTerm.
