#include "display_controller.hpp"

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"

#include "config.hpp"

esp_err_t DisplayController::apply(const ParameterSet &params) {
    deinit();

    esp_lcd_rgb_panel_config_t panelConfig = {};
    panelConfig.clk_src = LCD_CLK_SRC_DEFAULT;
    panelConfig.timings = {
        .pclk_hz = static_cast<uint32_t>(params.pclk_hz),
        .h_res = static_cast<uint32_t>(kDisplayWidth),
        .v_res = static_cast<uint32_t>(kDisplayHeight),
        .hsync_pulse_width = static_cast<uint32_t>(params.timing.hsync_pulse_width),
        .hsync_back_porch = static_cast<uint32_t>(params.timing.hsync_back_porch),
        .hsync_front_porch = static_cast<uint32_t>(params.timing.hsync_front_porch),
        .vsync_pulse_width = static_cast<uint32_t>(params.timing.vsync_pulse_width),
        .vsync_back_porch = static_cast<uint32_t>(params.timing.vsync_back_porch),
        .vsync_front_porch = static_cast<uint32_t>(params.timing.vsync_front_porch),
        .flags = {
            .hsync_idle_low = params.hsync_idle_low,
            .vsync_idle_low = params.vsync_idle_low,
            .de_idle_high = params.de_idle_high,
            .pclk_active_neg = params.pclk_active_neg,
            .pclk_idle_high = false,
        }
    };

    panelConfig.data_width = 16;
    panelConfig.bits_per_pixel = 16;
    panelConfig.num_fbs = params.num_framebuffers;
    panelConfig.bounce_buffer_size_px = params.bounce_buffer_lines * kDisplayWidth;
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    panelConfig.sram_trans_align = alignmentValue(params.start_alignment);
#pragma GCC diagnostic pop
    size_t dmaBurst = static_cast<size_t>(params.dma_burst_bytes);
    if (dmaBurst != 16 && dmaBurst != 32 && dmaBurst != 64) {
        dmaBurst = 16;
    }
    panelConfig.dma_burst_size = dmaBurst;
    panelConfig.hsync_gpio_num = params.enable_hv_mode ? HSYNC : -1;
    panelConfig.vsync_gpio_num = params.enable_hv_mode ? VSYNC : -1;
    panelConfig.de_gpio_num = params.enable_de_mode ? DE : -1;
    panelConfig.pclk_gpio_num = PCLK;
    panelConfig.disp_gpio_num = -1;

    panelConfig.data_gpio_nums[0] = B1;
    panelConfig.data_gpio_nums[1] = B2;
    panelConfig.data_gpio_nums[2] = B3;
    panelConfig.data_gpio_nums[3] = B4;
    panelConfig.data_gpio_nums[4] = B5;
    panelConfig.data_gpio_nums[5] = G0;
    panelConfig.data_gpio_nums[6] = G1;
    panelConfig.data_gpio_nums[7] = G2;
    panelConfig.data_gpio_nums[8] = G3;
    panelConfig.data_gpio_nums[9] = G4;
    panelConfig.data_gpio_nums[10] = G5;
    panelConfig.data_gpio_nums[11] = R1;
    panelConfig.data_gpio_nums[12] = R2;
    panelConfig.data_gpio_nums[13] = R3;
    panelConfig.data_gpio_nums[14] = R4;
    panelConfig.data_gpio_nums[15] = R5;

    panelConfig.flags.disp_active_low = true;
    panelConfig.flags.refresh_on_demand = false;
    panelConfig.flags.fb_in_psram = (params.framebuffer_location == FramebufferLocation::Psram);
    panelConfig.flags.double_fb = params.num_framebuffers >= 2;
    panelConfig.flags.no_fb = params.num_framebuffers == 0;

    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&panelConfig, &panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(panel_));
    ESP_ERROR_CHECK(esp_lcd_panel_init(panel_));
    return ESP_OK;
}

void DisplayController::deinit() {
    if (panel_ != nullptr) {
        esp_lcd_panel_del(panel_);
        panel_ = nullptr;
    }
}

bool DisplayController::getFrameBuffer(void **fb0, void **fb1) {
    if (panel_ == nullptr) {
        return false;
    }
    if (esp_lcd_rgb_panel_get_frame_buffer(panel_, 2, fb0, fb1) != ESP_OK) {
        return false;
    }
    return true;
}

size_t DisplayController::alignmentValue(AlignmentMode mode) const {
    switch (mode) {
        case AlignmentMode::Align4: return 4;
        case AlignmentMode::Align8: return 8;
        case AlignmentMode::Align16: return 16;
        case AlignmentMode::Align32: return 32;
        case AlignmentMode::Misaligned: return 4;
    }
    return 4;
}
