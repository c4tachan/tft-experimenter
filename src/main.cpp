#include <string>
#include <cstring>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"

#include "config.hpp"
#include "button_handler.hpp"
#include "display_controller.hpp"
#include "nv3052c.hpp"
#include "parameters.hpp"
#include "pattern_renderer.hpp"
#include "pca9554.hpp"
#include "signature_detector.hpp"
#include "sweep_manager.hpp"

namespace {

constexpr const char *kTag = "tft-experimenter";

}

extern "C" void app_main() {
    ESP_LOGI(kTag, "Starting TFT experimenter...");

    i2c_master_bus_handle_t i2cBusHandle = nullptr;
    i2c_master_dev_handle_t pcaHandle = nullptr;

    i2c_master_bus_config_t i2cBusConfig = {};
    i2cBusConfig.i2c_port = I2C_NUM_0;
    i2cBusConfig.sda_io_num = static_cast<gpio_num_t>(SDA);
    i2cBusConfig.scl_io_num = static_cast<gpio_num_t>(SCL);
    i2cBusConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    i2cBusConfig.flags.enable_internal_pullup = true;

    i2c_device_config_t i2cDeviceConfig = {};
    i2cDeviceConfig.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    i2cDeviceConfig.device_address = kPcaAddress;
    i2cDeviceConfig.scl_speed_hz = kI2cClockHz;
    i2cDeviceConfig.scl_wait_us = 0;

    ESP_ERROR_CHECK(i2c_new_master_bus(&i2cBusConfig, &i2cBusHandle));
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2cBusHandle, &i2cDeviceConfig, &pcaHandle));

    Pca9554 pca(pcaHandle);
    ESP_ERROR_CHECK(pca.init());

    ButtonHandler buttons(pca);

    DisplayController display;
    Nv3052c nv3052c(pca);
    PatternRenderer renderer;
    SignatureDetector signature;
    SweepManager sweep;

    ESP_LOGI(kTag, "Heap: %lu bytes", static_cast<unsigned long>(esp_get_free_heap_size()));
    ESP_LOGI(kTag, "PSRAM total: %lu bytes", static_cast<unsigned long>(heap_caps_get_total_size(MALLOC_CAP_SPIRAM)));
    ESP_LOGI(kTag, "PSRAM free: %lu bytes", static_cast<unsigned long>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM)));

    int64_t last_switch_ms = esp_timer_get_time() / 1000;
    int64_t manual_resume_ms = last_switch_ms;
    int64_t both_press_start_ms = 0;
    bool auto_detect_enabled = false;
    bool signature_detected = false;
    uint16_t *current_fb = nullptr;
    int current_stride = kDisplayWidth * 2;

    auto applyCurrent = [&]() {
        const ParameterSet &params = sweep.current();
        signature.reset();
        signature.setEnabled(auto_detect_enabled);
        display.apply(params);
        nv3052c.hardwareReset(params.reset_pulse_ms, params.delay_after_reset_ms);
        nv3052c.initialize(params);
        vTaskDelay(pdMS_TO_TICKS(params.delay_before_stream_ms));
        pca.set(TFT_BACKLIGHT);

        void *fb0 = nullptr;
        void *fb1 = nullptr;
        if (display.getFrameBuffer(&fb0, &fb1) && fb0) {
            int stride = kDisplayWidth * 2;
            renderer.render(reinterpret_cast<uint8_t *>(fb0), kDisplayWidth, kDisplayHeight, stride, params, sweep.index(), sweep.total());
            if (fb1) {
                memcpy(fb1, fb0, kDisplayWidth * kDisplayHeight * 2);
            }
            current_fb = reinterpret_cast<uint16_t *>(fb0);
            current_stride = stride;
            signature.observe(current_fb, kDisplayWidth, kDisplayHeight, current_stride);
        } else {
            current_fb = nullptr;
        }

        std::string report = params.toString(sweep.index(), sweep.total());
        std::string uart = params.toUartString(sweep.index(), sweep.total());
        ESP_LOGI(kTag, "%s", report.c_str());
        printf("%s\n", uart.c_str());
    };

    applyCurrent();

    while (true) {
        int64_t now_ms = esp_timer_get_time() / 1000;
        bool up = buttons.isUpPressed();
        bool down = buttons.isDownPressed();

        if (up && down) {
            if (both_press_start_ms == 0) {
                both_press_start_ms = now_ms;
            } else if (now_ms - both_press_start_ms > 2000) {
                auto_detect_enabled = !auto_detect_enabled;
                signature.setEnabled(auto_detect_enabled);
                signature.reset();
                ESP_LOGI(kTag, "Auto-detect %s", auto_detect_enabled ? "ENABLED" : "DISABLED");
                both_press_start_ms = 0;
            }
        } else {
            both_press_start_ms = 0;
        }

        if ((up || down) && !(up && down)) {
            if (up && !down) {
                sweep.next();
            } else if (down && !up) {
                sweep.prev();
            }
            manual_resume_ms = now_ms + kManualPauseMs;
            last_switch_ms = now_ms;
            applyCurrent();
        }

        if (auto_detect_enabled && !signature_detected && current_fb != nullptr) {
            if (signature.observe(current_fb, kDisplayWidth, kDisplayHeight, current_stride)) {
                signature_detected = true;
                ESP_LOGI(kTag, "Valid output signature detected; sweep terminated.");
            }
        }

        if (signature_detected) {
            vTaskDelay(pdMS_TO_TICKS(500));
            continue;
        }

        if (now_ms >= manual_resume_ms && now_ms - last_switch_ms >= kAutoCycleMs) {
            sweep.next();
            last_switch_ms = now_ms;
            applyCurrent();
        }

        if (now_ms - last_switch_ms >= kEvalWatchdogMs) {
            sweep.next();
            last_switch_ms = now_ms;
            applyCurrent();
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
