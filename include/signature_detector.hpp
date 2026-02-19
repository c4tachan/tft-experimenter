#pragma once

#include <cstdint>

class SignatureDetector {
public:
    void reset();
    void setEnabled(bool enabled);
    bool enabled() const;
    bool observe(uint16_t *buffer, int width, int height, int strideBytes);

private:
    bool enabled_ = false;
    int consecutive_ = 0;
};
