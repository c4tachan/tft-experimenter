#pragma once

#include "parameters.hpp"
#include "esp_err.h"
#include "esp_lcd_panel_rgb.h"

class DisplayController {
public:
    esp_err_t apply(const ParameterSet &params);
    void deinit();
    bool getFrameBuffer(void **fb0, void **fb1);

private:
    size_t alignmentValue(AlignmentMode mode) const;

    esp_lcd_panel_handle_t panel_ = nullptr;
};
