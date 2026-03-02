#include "button_handler.hpp"

#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "pca9554.hpp"

namespace {
constexpr const char *kTag = "button-handler";
}

ButtonHandler::ButtonHandler(Pca9554 &pca) 
    : pca_(pca), 
      last_up_state_(false),
      last_down_state_(false),
      last_poll_ms_(0) {}

void ButtonHandler::updateButtonStates() {
    int64_t now_ms = esp_timer_get_time() / 1000;
    
    // Rate limit I2C reads to avoid watchdog timeout
    if (now_ms - last_poll_ms_ < kPollIntervalMs) {
        return;
    }
    last_poll_ms_ = now_ms;
    
    uint8_t reg_value = 0;
    esp_err_t ret = pca_.readRegister(0x00, &reg_value);
    
    if (ret != ESP_OK) {
        ESP_LOGW(kTag, "Failed to read PCA register: 0x%x", ret);
        return;
    }
    
    // Buttons are active low
    bool up_pressed = (reg_value & (1 << kPcaButtonUp)) == 0;
    bool down_pressed = (reg_value & (1 << kPcaButtonDown)) == 0;
    
    if (up_pressed != last_up_state_ || down_pressed != last_down_state_) {
        ESP_LOGI(kTag, "Button change - UP: %s, DOWN: %s (reg: 0x%02x)", 
                 up_pressed ? "PRESSED" : "released", 
                 down_pressed ? "PRESSED" : "released",
                 reg_value);
    }
    
    last_up_state_ = up_pressed;
    last_down_state_ = down_pressed;
}

bool ButtonHandler::isUpPressed() {
    updateButtonStates();
    return last_up_state_;
}

bool ButtonHandler::isDownPressed() {
    updateButtonStates();
    return last_down_state_;
}
