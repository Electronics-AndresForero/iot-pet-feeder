# 🐾 IoT Smart Pet Feeder

A WiFi-controlled pet feeder built with an ESP32, servo motor, and a
simple web interface — control your pet's meals from any device on
your home network.

## Features
- WiFi web interface — dispense food from your phone or computer
- Physical push button for manual feeding without WiFi
- RGB status LEDs (green = ready, yellow = dispensing, red = offline)
- Feed counter and last-fed timestamp on the web dashboard
- Non-blocking loop — button and web server respond simultaneously

## Hardware
| Component       | Part                            |
| --------------- | ------------------------------- |
| Microcontroller | ESP32 Dev Module                |
| Servo Motor     | SG90 (or MG90S for more torque) |
| Status LEDs     | Green · Yellow · Red + 220Ω     |
| Button          | Momentary push button           |
| Capacitor       | 100µF–470µF electrolytic        |

## Wiring
| Signal                  | ESP32 Pin |
| ----------------------- | --------- |
| Servo SIG               | GPIO 13   |
| Manual Button           | GPIO 4    |
| Green LED (Ready)       | GPIO 25   |
| Yellow LED (Dispensing) | GPIO 26   |
| Red LED (Error)         | GPIO 27   |

## Setup (VS Code + PlatformIO)
1. Clone: `git clone https://github.com/YOUR_USERNAME/iot-pet-feeder`
2. Open the folder in VS Code with PlatformIO installed
3. Copy `src/secrets.h.example` to `src/secrets.h` and add your WiFi credentials
4. Click ✓ Build, then → Upload in the PlatformIO toolbar
5. Open Serial Monitor to find the ESP32's IP address
6. Visit `http://<IP>` on any device on the same WiFi network

## Calibration
Adjust these constants in `src/main.cpp` to match your physical build:
- `CLOSED_POS` — servo angle when the gate is fully closed (default 0°)
- `OPEN_POS`   — servo angle when the gate is fully open (default 90°)
- `DISPENSE_TIME` — how long the gate stays open in ms (default 1000ms)

## Library
- [ESP32Servo](https://github.com/madhephaestus/ESP32Servo) (auto-installed by PlatformIO)

## License
MIT — feel free to remix and build
