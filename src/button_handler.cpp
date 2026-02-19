#include "button_handler.hpp"

#include "pca9554.hpp"

ButtonHandler::ButtonHandler(Pca9554 &pca) : pca_(pca) {}

bool ButtonHandler::isUpPressed() const {
    uint8_t reg_value = 0;
    esp_err_t ret = pca_.readRegister(0x00, &reg_value);
    if (ret != ESP_OK) {
        return false;
    }
    // Button is pressed when bit is LOW (0)
    return (reg_value & (1 << kPcaButtonUp)) == 0;
}

bool ButtonHandler::isDownPressed() const {
    uint8_t reg_value = 0;
    esp_err_t ret = pca_.readRegister(0x00, &reg_value);
    if (ret != ESP_OK) {
        return false;
    }
    // Button is pressed when bit is LOW (0)
    return (reg_value & (1 << kPcaButtonDown)) == 0;
}
