# Wi-Fi Light Switch

An ESP32 serves a small web page with **Turn On** and **Turn Off** buttons. Pressing one moves a servo that pushes a regular wall light switch, then returns the arm to a rest position so the switch still works by hand.

Personal project, November 2026.

<a href="media/light-switch-demo.mp4"><img src="media/light-switch-demo-poster.jpg" alt="Demo: tapping Turn On / Turn Off on a tablet flips the room light" width="300"></a>

*Click the frame above to watch the demo: tapping Turn On / Turn Off on a tablet flips the room light.*

<p>
  <img src="images/light-switch-mounted.jpg" alt="Servo mounted over the wall switch" width="49%">
  <img src="images/light-switch-breadboard.jpg" alt="ESP32 and USB-C power on the breadboard" width="49%">
</p>

## Hardware

- ESP32 dev board (any ESP32 that runs the Arduino core)
- Micro servo on GPIO14
- USB-C breakout supplying 5 V to the servo and the ESP32's VIN, with capacitors on the 5 V rail
- Mount that holds the servo arm over the switch

![Wiring diagram](images/light-switch-wiring.png)

The servo runs from 5 V, not the ESP32's 3.3 V pin, and all grounds are connected.

## How it works

- **Web server:** the ESP32 joins your Wi-Fi and serves the control page at `http://lightswitch.local` (or the IP address printed in the Serial Monitor).
- **Press and return:** a button press moves the servo to the ON (10°) or OFF (170°) position, holds for 400 ms, then returns to rest (90°). Adjust `ON_ANGLE`, `OFF_ANGLE` and `PRESS_MS` to fit your switch.
- **Non-blocking:** the return to rest is timed with `millis()`, so the web page stays responsive while the servo moves.
- **Wi-Fi recovery:** if Wi-Fi doesn't connect within 20 seconds, the board restarts and tries again.

## Setup

1. In the Arduino IDE, install the ESP32 board package and the **ESP32Servo** library.
2. Copy `WiFiLightSwitch/secrets.example.h` to `WiFiLightSwitch/secrets.h` and enter your Wi-Fi name and password. `secrets.h` is ignored by git.
3. Open `WiFiLightSwitch/WiFiLightSwitch.ino`, select your ESP32 board, and upload.
4. Open `http://lightswitch.local` from a device on the same Wi-Fi.

<img src="images/light-switch-phone.jpg" alt="Control page on a phone" width="260">

## Security note

The control page has no login, so anyone on the same Wi-Fi network can flip the light. That's fine for a home network but not for a shared one.
