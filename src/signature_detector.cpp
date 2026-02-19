#include "signature_detector.hpp"

#include <array>
#include <utility>

void SignatureDetector::reset() {
    consecutive_ = 0;
}

void SignatureDetector::setEnabled(bool enabled) {
    enabled_ = enabled;
}

bool SignatureDetector::enabled() const {
    return enabled_;
}

bool SignatureDetector::observe(uint16_t *buffer, int width, int height, int strideBytes) {
    if (!enabled_ || buffer == nullptr) {
        return false;
    }
    int stride = strideBytes / 2;
    std::array<std::pair<int, int>, 8> sample = {
        std::pair<int, int>{width / 2, height / 2},
        std::pair<int, int>{width / 4, height / 4},
        std::pair<int, int>{3 * width / 4, height / 4},
        std::pair<int, int>{width / 4, 3 * height / 4},
        std::pair<int, int>{3 * width / 4, 3 * height / 4},
        std::pair<int, int>{width / 2, height / 4},
        std::pair<int, int>{width / 4, height / 2},
        std::pair<int, int>{3 * width / 4, height / 2}
    };
    bool nonBlack = false;
    for (auto &pt : sample) {
        uint16_t pix = buffer[pt.second * stride + pt.first];
        if (pix != 0x0000) {
            nonBlack = true;
            break;
        }
    }
    if (nonBlack) {
        consecutive_++;
    } else {
        consecutive_ = 0;
    }
    return consecutive_ >= 3;
}
