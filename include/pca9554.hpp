#pragma once

#include <cstdint>
#include "driver/i2c_master.h"

class Pca9554 {
public:
    explicit Pca9554(i2c_master_dev_handle_t handle);

    esp_err_t init();
    esp_err_t writeRegister(uint8_t reg, uint8_t value);
    esp_err_t readRegister(uint8_t reg, uint8_t *value);
    void set(uint8_t mask);
    void clear(uint8_t mask);
    void writeOut();
    void writeBit(uint8_t bit);
    void write9bit(uint8_t dc, uint8_t data);
    void writeCommand(uint8_t cmd, uint8_t data);

private:
    i2c_master_dev_handle_t handle_ = nullptr;
    uint8_t out_state_ = 0;
};
