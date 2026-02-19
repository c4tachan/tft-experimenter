# TFT Experimenter (Qualia S3 RGB666)

Diagnostic firmware for the Adafruit Qualia S3 RGB666 with a 720x720 round display. The firmware auto‑cycles through display initialization and RGB panel parameters, renders a camera‑friendly test pattern, and prints the active parameter set to UART.

## Features
- Deterministic parameter sweep with adaptive, coarse‑to‑fine stages
- 10s automatic cycling (pause 30s after a button press)
- Up/Down buttons to navigate tested configurations
- UART logging of each parameter set
- On‑screen rendering of parameter values
- Watchdog timeout per configuration

## Buttons
Update the GPIOs below if your board uses different pins:
- Up button: GPIO14
- Down button: GPIO0 (BOOT)

Hold both buttons for 2 seconds to toggle auto‑detect. When enabled, the sweep will stop as soon as the firmware sees three consecutive non‑black frames (useful once a recognizable pattern appears).

## Build / Flash
Use PlatformIO:
- Build: `pio run`
- Upload: `pio run --target upload`
- Monitor: `pio device monitor`

## Files
- [platformio.ini](platformio.ini)
- [src/main.cpp](src/main.cpp)
- [sdkconfig.adafruit_qualia_s3_rgb666](sdkconfig.adafruit_qualia_s3_rgb666)
