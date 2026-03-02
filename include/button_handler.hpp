#pragma once

#include <cstdint>

class Pca9554;

class ButtonHandler {
public:
    explicit ButtonHandler(Pca9554 &pca);
    
    bool isUpPressed();
    bool isDownPressed();

private:
    void updateButtonStates();
    
    Pca9554 &pca_;
    bool last_up_state_;
    bool last_down_state_;
    int64_t last_poll_ms_;
    
    static constexpr uint8_t kPcaButtonUp = 5;
    static constexpr uint8_t kPcaButtonDown = 6;
    static constexpr int64_t kPollIntervalMs = 100;  // Poll every 100ms
};
