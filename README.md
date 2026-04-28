# BugBot

A small two-part project for prototyping a Roomba-style cute robot:

- **`src/`** — a 2D Python simulation of a circular robot with noisy ranging sensors and a reactive "bug-style" obstacle-avoidance controller.
- **`C_Plus_Plus/`** — Arduino/ESP32-S3 firmware that runs the same idea on real hardware (ultrasonics, MPU6050 heading, downward cliff IR, TB6612 motor driver, and an OLED face).

The simulation lets you iterate on the behavior in seconds; the firmware ports the same control logic onto a physical bot.

![simulation screenshot](docs/screenshot.png)

## Simulation (`src/`)

A pygame-based 2D world. The bot scans rays every `THETA_DEG` degrees up to `SENSOR_RANGE` pixels, with Gaussian noise (`SENSOR_NOISE_STD`) added to each range reading. The reactive controller cruises forward when the front is clear and steers toward the direction with the most clearance otherwise.

### Files
| file | purpose |
| --- | --- |
| `src/world.py`       | wall segments (boundary + interior obstacles) |
| `src/robot.py`       | robot kinematics, ray casting, noisy `scan()` |
| `src/controller.py`  | reactive obstacle-avoidance controller |
| `src/main.py`        | pygame loop (live, interactive) |
| `src/capture.py`     | headless render of a single frame to PNG |

### Run
```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt

python src/main.py                 # live window — ESC to quit, R to reset
python src/capture.py shot.png     # headless: save one frame
```

### Tunables (top of `src/main.py`)
- `THETA_DEG` — angular spacing between rays. 15° = 24 rays.
- `SENSOR_RANGE` — max range in pixels.
- `SENSOR_NOISE_STD` — Gaussian noise std-dev added to each reading.

## Firmware (`C_Plus_Plus/`)

ESP32-S3 firmware in two sketches:

- `bugbot_firmware/` — full bot: 3× HC-SR04 ultrasonics, MPU6050 heading, 2× TCRT5000 downward cliff IR, TB6612FNG motor driver, SSD1306 OLED face. Behavior loop is `CRUISE → AVOID → CLIFF_BACKUP → IDLE_LOOK`, with the face changing per state.
- `face_demo/` — standalone OLED demo that cycles through every expression, useful to validate the OLED before wiring the rest.

See `C_Plus_Plus/README.md` for wiring, pin map, and library list.

## Project layout
```
.
├── README.md
├── requirements.txt
├── docs/
│   └── screenshot.png
├── src/                     # Python simulation
│   ├── world.py
│   ├── robot.py
│   ├── controller.py
│   ├── main.py
│   └── capture.py
└── C_Plus_Plus/             # ESP32-S3 firmware
    ├── README.md
    ├── bugbot_firmware/
    │   ├── bugbot_firmware.ino
    │   └── face.h
    └── face_demo/
        └── face_demo.ino
```
