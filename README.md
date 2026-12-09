# Smart Home Lighting & Fan Automation System (Bluetooth + Arduino)

An IoT-based smart home automation project in **C++ (Arduino)** that lets users remotely control lights (bulbs) and fans over **Bluetooth (HC-05)** using a phone or laptop, with optional physical wall-switch support.

---

## Project Structure

```text
.
├── smart_home_bluetooth/
│   └── smart_home_bluetooth.ino   # Single-file Arduino C++ sketch
└── README.md                      # Wiring diagram & command reference
```

---

## Hardware Required

| Component | Quantity | Purpose |
| :--- | :---: | :--- |
| **Arduino Uno / Nano** | 1 | Main microcontroller |
| **HC-05 Bluetooth Module** | 1 | Wireless serial communication (9600 baud) |
| **4-Channel 5V Relay Module** | 1 | Switches lights and fans |
| **Light Bulbs + Holders** | 1–2 | Lighting loads |
| **Fan (DC or AC)** | 1–2 | Fan loads |
| **Push-Button / Wall Switches** *(optional)* | 1–4 | Local manual override |
| **Resistors (1 kΩ & 2 kΩ)** | 1 each | 5V → 3.3V voltage divider for HC-05 RX |

---

## Wiring & Pinout

### HC-05 Bluetooth Module → Arduino
- `VCC` → `5V`
- `GND` → `GND`
- `TXD` → `D10`
- `RXD` → `D11` *(via 1 kΩ / 2 kΩ voltage divider for 3.3V logic)*

### 4-Channel Relay Module → Arduino
- `IN1` → `D2` (Light 1)
- `IN2` → `D3` (Light 2)
- `IN3` → `D4` (Fan 1)
- `IN4` → `D5` (Fan 2)
- `VCC` → `5V`, `GND` → `GND`

*(Most 5V relay boards are **Active-LOW**. Change `RELAY_ACTIVE_LOW` to `false` in `smart_home_bluetooth.ino` if yours is Active-HIGH.)*

### Optional Physical Switches → Arduino
Connect switches between `D6`–`D9` and `GND` (`INPUT_PULLUP` enabled):
- `D6` → Light 1, `D7` → Light 2, `D8` → Fan 1, `D9` → Fan 2

---

## Bluetooth Commands (9600 Baud)

| Command | Action |
| :--- | :--- |
| `A` / `a` | Light 1 ON / OFF |
| `B` / `b` | Light 2 ON / OFF |
| `C` / `c` | Fan 1 ON / OFF |
| `D` / `d` | Fan 2 ON / OFF |
| `1` – `4` | Toggle Appliance 1–4 |
| `X` | All ON |
| `x` or `0` | All OFF |
| `S` or `?` | Print Status |

---

## How to Run

1. Open `smart_home_bluetooth/smart_home_bluetooth.ino` in the **Arduino IDE** and upload it to your Arduino.
2. Pair your **phone** or **laptop** with `HC-05` (default PIN: `1234` or `0000`).
3. Send commands (`A`, `a`, `1`, `0`, etc.) from any Bluetooth Serial Terminal app on your phone or Serial Monitor/terminal on your laptop.
