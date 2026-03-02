#pragma once

#include <cstdint>
#include "driver/gpio.h"

constexpr int kDisplayWidth = 720;
constexpr int kDisplayHeight = 720;
constexpr int kDisplayRadius = 360;

// RGB interface pins (Qualia S3 RGB666)
constexpr int B4 = 0;
constexpr int PCLK = 1;
constexpr int DE = 2;
constexpr int R5 = 3;
constexpr int espSCK = 5;
constexpr int espMISO = 6;
constexpr int espMOSI = 7;
constexpr int SDA = 8;
constexpr int R3 = 9;
constexpr int R2 = 10;
constexpr int R1 = 11;
constexpr int G5 = 12;
constexpr int G4 = 13;
constexpr int G3 = 14;
constexpr int espCS = 15;
constexpr int SCL = 18;
constexpr int G2 = 21;
constexpr int B3 = 38;
constexpr int B2 = 39;
constexpr int B1 = 40;
constexpr int HSYNC = 41;
constexpr int VSYNC = 42;
constexpr int B5 = 45;
constexpr int R4 = 46;
constexpr int G1 = 47;
constexpr int G0 = 48;

// PCA9554 interrupt pin connected to ESP32 GPIO
// Note: This is typically GPIO 4 on Qualia S3, verify with schematic if issues
constexpr gpio_num_t kPcaIrqGpio = GPIO_NUM_4;

// PCA9554 pins
constexpr uint8_t kPcaAddress = 0x3F;
constexpr uint8_t TFT_SCK = (1 << 0);
constexpr uint8_t TFT_CS = (1 << 1);
constexpr uint8_t TFT_RESET = (1 << 2);
constexpr uint8_t TFT_IRQ = (1 << 3);
constexpr uint8_t TFT_BACKLIGHT = (1 << 4);
constexpr uint8_t TFT_MOSI = (1 << 7);

constexpr int kAutoCycleMs = 30000;
constexpr int kManualPauseMs = 60000;
constexpr int kEvalWatchdogMs = 35000;

constexpr int kI2cClockHz = 100000;
