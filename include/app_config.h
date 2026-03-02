#pragma once

#include <array>

#include "config.hpp"

namespace AppConfig {

constexpr int H_RES = kDisplayWidth;
constexpr int V_RES = kDisplayHeight;

constexpr int DEFAULT_HSYNC_PW = 2;
constexpr int DEFAULT_HBP = 42;
constexpr int DEFAULT_HFP = 44;
constexpr int DEFAULT_VSYNC_PW = 2;
constexpr int DEFAULT_VBP = 14;
constexpr int DEFAULT_VFP = 16;
constexpr int DEFAULT_PCLK_HZ = 12 * 1000 * 1000;

constexpr bool ENABLE_PANEL_I2C_EXPANDER = true;
constexpr bool ENABLE_PANEL_SPI = true;

constexpr bool ENABLE_SOFT_SIGNATURE = true;
constexpr bool ENABLE_PATTERN_SIGNATURE = true;
constexpr int SIGNATURE_REQUIRED_FRAMES = 3;

constexpr int CONFIG_EVAL_MS = 10000;
constexpr int MANUAL_HOLD_MS = 30000;

constexpr int PIN_PCLK = PCLK;
constexpr int PIN_DE = DE;
constexpr int PIN_HSYNC = HSYNC;
constexpr int PIN_VSYNC = VSYNC;
constexpr int PIN_DISP_EN = -1;

constexpr int PIN_BK_LIGHT = -1;
constexpr int PIN_RST = -1;

constexpr int PIN_SPI_MOSI = espMOSI;
constexpr int PIN_SPI_CLK = espSCK;
constexpr int PIN_SPI_CS = espCS;
constexpr int PIN_SPI_DC = GPIO_NUM_4;

constexpr int PIN_I2C_SDA = SDA;
constexpr int PIN_I2C_SCL = SCL;

constexpr int PIN_BTN_UP = 14;
constexpr int PIN_BTN_DOWN = 0;
constexpr int PIN_DE_MONITOR = -1;

constexpr int PCA9554_I2C_ADDR = kPcaAddress;
constexpr int PCA_PIN_SCK = 0;
constexpr int PCA_PIN_CS = 1;
constexpr int PCA_PIN_RST = 2;
constexpr int PCA_PIN_DC = 3;
constexpr int PCA_PIN_BK = 4;
constexpr int PCA_PIN_MOSI = 7;

inline constexpr std::array<int, 24> DATA_PINS = {
    B1, B2, B3, B4, B5,
    G0, G1, G2, G3, G4, G5,
    R1, R2, R3, R4, R5,
    -1, -1, -1, -1,
    -1, -1, -1, -1
};

} // namespace AppConfig

constexpr bool ENABLE_SIMPLE_TEST_MODE = false;