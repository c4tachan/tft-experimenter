## Introduction
The purpose of this software is to determine the best parameters to use for a display attached to an esp32s3.

## Requirements
## Requirements
1. The software shall run with no input.
1. The software shall cycle through parameters for the initialization and configuration of the TFT display.
1. The software shall render a pattern that makes it easy to determine whether the parameters are correct.
1. The software shall render the parameters used to the screen in a consistent, human‑readable format.
1. The software shall output the current parameter set via UART in a consistent, human‑readable format.
1. The software shall cycle to the next parameter set after 10 seconds, or immediately when the user presses a button.
1. If the user presses the down button, the device shall return to the previous parameter set.
1. If the user presses the up button, the device shall advance to the next parameter set.
1. After responding to a button press, the software shall wait 30 seconds before returning to automated cycling.
1. The software shall enumerate parameter combinations in a deterministic order so that results are reproducible.
1. The software shall begin testing from a baseline configuration using typical NV3052C timing values.
1. The diagnostic firmware shall perform a tiered, adaptive parameter sweep that minimizes total runtime by using coarse‑to‑fine search, early‑exit heuristics, dependency‑ordered parameter evaluation, binary search for pixel clock, and skipping redundant or irrelevant parameter combinations.
1. The sweep shall terminate early upon detecting any valid output signature.
1. A valid output signature shall be defined as any non‑black pixel for three consecutive frames, a stable DE signal, or a recognizable test pattern.
1. The software shall use a watchdog timer to bound per‑configuration evaluation time and shall advance to the next configuration if the watchdog expires.
1. The software shall allow the user to revisit any previously tested configuration using the up/down buttons.
1. The software shall follow good SOLID principles.
1. The software shall follow good object oriented design principles.
1. The software shall use PlatformIO.
1. The software shall sweep all parameters listed in the Phase 1 (active sweep) and Phase 2 (extended sweep) sections of this document, while treating values listed in Fixed Datasheet Constants as non-swept constraints.

# Parameters
## Phase 1 (active sweep: first-light and lock)
1. Pixel clock frequency (current firmware binary-sequence sweep from ~6–20 MHz)
1. Polarity flags: hsync polarity
1. Polarity flags: vsync polarity
1. Polarity flags: de polarity
1. Polarity flags: pclk polarity (rising/falling)
1. NV3052C RGB interface mode (RGB565 vs RGB666 packed)
1. NV3052C RGB order (RGB/BGR)
1. DE mode vs HV mode (DE-only vs SYNC+DE operation)
1. Color format (RGB565, RGB666 packed, RGB888)
1. Byte order (swap high/low byte, RGB/BGR swap)
1. Framebuffer stride / pitch (exact, +4, +8, +16)
1. Framebuffer start alignment (4/8/16/32-byte aligned, intentionally misaligned)
1. Bounce buffer size (1, 2, 4, 8, 16 lines)
1. DMA burst size (16, 32, 64)
1. DMA max transfer size (4 KB / 8 KB / 16 KB / 32 KB)
1. Number of framebuffers (0, 1, 2)
1. Framebuffer location (internal RAM vs PSRAM)
1. Test pattern type (solid colors, gradients, checkerboard, bars, walking bit, diagonal)
1. Scan direction (0°/90°/180°/270°)

## Fixed Datasheet Constants (do not sweep)
1. Horizontal timing baseline: hsync pulse width = 2 PCLK, hsync back porch = 42 PCLK, hsync front porch = 44 PCLK
1. Vertical timing baseline: vsync pulse width = 2 lines, vsync back porch = 14 lines, vsync front porch = 16 lines
1. Reset low pulse width minimum: tRESW >= 10 us
1. Delay after releasing reset before commands: >= 5 ms
1. Sleep Out sequencing constraint: 120 ms guard time where required by mode transition
1. NV3052C default inversion state after reset: Inversion Off
1. NV3052C default MADCTL reset state: 0x00 (bgr=0, ss=0, gs=0)

## Phase 2 (extended sweep: quality/performance tuning)
1. Framebuffer stride / pitch (exact, +4, +8, +16, aligned to 4/8/16/32 bytes)
1. Framebuffer start alignment (4/8/16/32‑byte aligned, intentionally misaligned)
1. Bounce buffer size (1, 2, 4, 8, 16 lines)
1. NV3052C gamma curve selection
1. NV3052C brightness/backlight register values
1. NV3052C inversion mode (column/row inversion)
1. DMA burst size (8/16/32/64/128 bytes)
1. DMA max transfer size (4 KB / 8 KB / 16 KB / 32 KB)
1. Framebuffer location (internal RAM vs PSRAM)
1. Scan direction (row/column flip, X/Y mirror, 0°/90°/180°/270°)
1. Delay after init sequence (only values consistent with reset/sleep constraints)
1. Delay before enabling RGB stream (only values consistent with reset/sleep constraints)
