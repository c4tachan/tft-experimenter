#include "pca9554.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

#include "config.hpp"

namespace {
constexpr const char *kTag = "pca9554";
}

Pca9554::Pca9554(i2c_master_dev_handle_t handle) : handle_(handle) {}

esp_err_t Pca9554::init() {
    // Configure PCA9554:
    // Bit 3 (TFT_IRQ): input
    // Bit 5 (Button UP): input
    // Bit 6 (Button DOWN): input
    // All others: output
    // Config: 0110 1000 = 0x68
    esp_err_t ret = writeRegister(0x03, 0x68);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = writeRegister(0x02, 0x00);
    if (ret != ESP_OK) {
        return ret;
    }
    out_state_ = TFT_CS | TFT_RESET | TFT_SCK | TFT_MOSI;
    return writeRegister(0x01, out_state_);
}

esp_err_t Pca9554::writeRegister(uint8_t reg, uint8_t value) {
    uint8_t data[2] = {reg, value};
    return i2c_master_transmit(handle_, data, sizeof(data), 100);
}

esp_err_t Pca9554::readRegister(uint8_t reg, uint8_t *value) {
    esp_err_t ret = i2c_master_transmit(handle_, &reg, 1, 10);  // 10ms timeout
    if (ret != ESP_OK) {
        ESP_LOGW(kTag, "PCA read transmit failed: 0x%x", ret);
        return ret;
    }
    ret = i2c_master_receive(handle_, value, 1, 10);  // 10ms timeout
    if (ret != ESP_OK) {
        ESP_LOGW(kTag, "PCA read receive failed: 0x%x", ret);
    }
    return ret;
}

void Pca9554::set(uint8_t mask) {
    out_state_ |= mask;
    writeOut();
}

void Pca9554::clear(uint8_t mask) {
    out_state_ &= static_cast<uint8_t>(~mask);
    writeOut();
}

void Pca9554::writeOut() {
    uint8_t buf[2] = {0x01, out_state_};
    esp_err_t ret = i2c_master_transmit(handle_, buf, 2, 100);
    if (ret != ESP_OK) {
        ESP_LOGW(kTag, "I2C write failed: 0x%x, retrying...", ret);
        vTaskDelay(pdMS_TO_TICKS(10));
        ESP_ERROR_CHECK(i2c_master_transmit(handle_, buf, 2, 100));
    }
}

void Pca9554::writeBit(uint8_t bit) {
    if (bit) {
        set(TFT_MOSI);
    } else {
        clear(TFT_MOSI);
    }
    clear(TFT_SCK);
    set(TFT_SCK);
}

void Pca9554::write9bit(uint8_t dc, uint8_t data) {
    writeBit(dc);
    for (int i = 7; i >= 0; --i) {
        writeBit((data >> i) & 1);
    }
}

void Pca9554::writeCommand(uint8_t cmd, uint8_t data) {
    clear(TFT_CS);
    write9bit(0, cmd);
    write9bit(1, data);
    set(TFT_CS);
}
