#pragma once

#include <cstdint>

class Pca9554;

class ButtonHandler {
public:
    explicit ButtonHandler(Pca9554 &pca);
    
    bool isUpPressed() const;
    bool isDownPressed() const;

private:
    Pca9554 &pca_;
    
    static constexpr uint8_t kPcaButtonUp = 5;
    static constexpr uint8_t kPcaButtonDown = 6;
};
