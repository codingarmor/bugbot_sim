# BugBot firmware

ESP32-S3 firmware for the physical BugBot prototype.

## Sketches

| sketch | what it does |
| --- | --- |
| `bugbot_firmware/` | full bot — sonars, IMU heading, cliff sensors, motors, OLED face |
| `face_demo/`       | standalone OLED demo cycling through every expression |

## Hardware

| part | qty | notes |
| --- | --- | --- |
| ESP32-S3 DevKitC          | 1 | the brain |
| HC-SR04 ultrasonic        | 3 | front + left + right |
| MPU6050 IMU               | 1 | I²C, gyro Z used for heading |
| TCRT5000 IR module        | 2 | downward-facing cliff sensors |
| TB6612FNG motor driver    | 1 | dual H-bridge |
| N20 gearmotor (6V)        | 2 | drive wheels |
| SSD1306 128×64 OLED       | 1 | I²C, address 0x3C |
| 18650 Li-ion + holder     | 1–2 | with TP4056 charger + boost/buck |

## Pin map (ESP32-S3 DevKitC)

| function           | GPIO |
| --- | --- |
| I²C SDA            | 8  |
| I²C SCL            | 9  |
| Sonar F TRIG/ECHO  | 4 / 5  |
| Sonar L TRIG/ECHO  | 6 / 7  |
| Sonar R TRIG/ECHO  | 15 / 16 |
| Cliff L (analog)   | 1  |
| Cliff R (analog)   | 2  |
| TB6612 STBY        | 10 |
| TB6612 AIN1 / AIN2 | 11 / 12 |
| TB6612 PWMA        | 13 |
| TB6612 BIN1 / BIN2 | 14 / 21 |
| TB6612 PWMB        | 18 |

Strapping pins (0, 3, 45, 46) and PSRAM/flash pins are avoided. Adjust the `PIN_*` constants at the top of `bugbot_firmware.ino` if your wiring differs.

The OLED and MPU6050 share the I²C bus. Their addresses don't conflict (OLED 0x3C, MPU6050 0x68).

## Required libraries

Install via the Arduino Library Manager:

- Adafruit MPU6050
- Adafruit Unified Sensor
- Adafruit GFX Library
- Adafruit SSD1306

## Build & flash

### Arduino IDE
1. Boards Manager → install **esp32** by Espressif Systems.
2. Tools → Board → "ESP32S3 Dev Module".
3. Open `bugbot_firmware/bugbot_firmware.ino` (`face.h` is picked up automatically).
4. Upload.

### PlatformIO
Create a `platformio.ini` next to the sketch with:

```ini
[env:esp32s3]
platform = espressif32
board = esp32-s3-devkitc-1
framework = arduino
monitor_speed = 115200
lib_deps =
  adafruit/Adafruit MPU6050
  adafruit/Adafruit Unified Sensor
  adafruit/Adafruit GFX Library
  adafruit/Adafruit SSD1306
```

## Behavior

State machine in the main loop:

- **CRUISE** — drive forward at `CRUISE_PWM`. Face: happy.
- **AVOID** — front under `FRONT_SAFE_CM`. Pivot toward whichever side reads more clearance. Below `FRONT_PANIC_CM`, briefly reverse first. Face: worried.
- **CLIFF_BACKUP** — either cliff sensor reads under `CLIFF_FLOOR_MIN`. Reverse for `CLIFF_BACKUP_MS`. Face: scared.
- **IDLE_LOOK** — entered after a few seconds of cruising with nothing interesting; slow rotate to "look around". Face: curious.

The IMU integrates gyro Z to track heading. Useful for "turn N degrees" routines (not used in the basic state machine but available as `heading_deg`). The bias is calibrated at boot — keep the bot still for the first ~1 second.

## Tuning checklist

- `CLIFF_FLOOR_MIN` — TCRT5000 modules vary widely. Place the bot on the floor, watch the serial log, and pick a value comfortably above what the floor reads but below what the bot reads when held over an edge.
- `FRONT_SAFE_CM` / `FRONT_PANIC_CM` — depends on your motor speed and sensor mounting angle.
- `CRUISE_PWM` / `TURN_PWM` — start low (~120) and raise until it drives convincingly without tipping.
