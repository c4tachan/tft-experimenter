#include <algorithm>
#include <array>
#include <cmath>
#include <cinttypes>
#include <cstring>
#include <string>
#include <vector>

#include "app_config.h"

extern "C" {
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_heap_caps.h"
#include "esp_rom_sys.h"
#include "esp_task_wdt.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

namespace {

constexpr char kTag[] = "tft-experimenter";

enum class ColorFormat {
    RGB565,
    RGB666,
    RGB888
};

enum class ByteOrder {
    Normal,
    SwapBytes,
    SwapRgbBgr
};

enum class AlignmentMode {
    Align4,
    Align8,
    Align16,
    Align32,
    Misaligned
};

enum class DmaBurst {
    B8,
    B16,
    B32,
    B64,
    B128
};

enum class DmaMaxTransfer {
    KB4,
    KB8,
    KB16,
    KB32
};

enum class FbLocation {
    Internal,
    Psram
};

enum class PatternType {
    Solid,
    Gradient,
    Checkerboard,
    Bars,
    WalkingBit,
    Diagonal
};

enum class ScanDirection {
    Rot0,
    Rot90,
    Rot180,
    Rot270,
    MirrorX,
    MirrorY,
    FlipXY
};

enum class DeMode {
    DeOnly,
    HvOnly,
    Both
};

struct ParameterSet {
    int stride_delta_px = 0;
    ColorFormat color_format = ColorFormat::RGB565;
    ByteOrder byte_order = ByteOrder::Normal;
    AlignmentMode fb_alignment = AlignmentMode::Align16;
    int bounce_lines = 4;

    int hsync_pw = AppConfig::DEFAULT_HSYNC_PW;
    int hbp = AppConfig::DEFAULT_HBP;
    int hfp = AppConfig::DEFAULT_HFP;
    int vsync_pw = AppConfig::DEFAULT_VSYNC_PW;
    int vbp = AppConfig::DEFAULT_VBP;
    int vfp = AppConfig::DEFAULT_VFP;
    int pclk_hz = AppConfig::DEFAULT_PCLK_HZ;

    bool hsync_pol = false;
    bool vsync_pol = false;
    bool de_pol = false;
    bool pclk_pol = false;

    int gamma = 0;
    int brightness = 0x80;
    ColorFormat nv3052c_rgb_mode = ColorFormat::RGB565;
    uint8_t madctl = 0x00;
    int inversion = 0;
    bool rgb_order = true;

    DmaBurst dma_burst = DmaBurst::B32;
    DmaMaxTransfer dma_max = DmaMaxTransfer::KB8;

    int num_fbs = 1;
    FbLocation fb_location = FbLocation::Internal;

    PatternType pattern = PatternType::Checkerboard;
    ScanDirection scan = ScanDirection::Rot0;

    int reset_pulse_ms = 10;
    int delay_after_reset_ms = 20;
    int delay_after_init_ms = 20;
    int delay_before_stream_ms = 20;

    DeMode de_mode = DeMode::Both;

    std::string to_string() const {
        std::string out;
        out += "stride_delta_px=" + std::to_string(stride_delta_px) + "\n";
        out += "color_format=" + color_format_string(color_format) + "\n";
        out += "byte_order=" + byte_order_string(byte_order) + "\n";
        out += "fb_alignment=" + alignment_string(fb_alignment) + "\n";
        out += "bounce_lines=" + std::to_string(bounce_lines) + "\n";
        out += "hsync_pw=" + std::to_string(hsync_pw) + " hbp=" + std::to_string(hbp) + " hfp=" + std::to_string(hfp) + "\n";
        out += "vsync_pw=" + std::to_string(vsync_pw) + " vbp=" + std::to_string(vbp) + " vfp=" + std::to_string(vfp) + "\n";
        out += "pclk_hz=" + std::to_string(pclk_hz) + "\n";
        out += "polarity: hsync=" + std::string(hsync_pol ? "high" : "low") +
               " vsync=" + std::string(vsync_pol ? "high" : "low") +
               " de=" + std::string(de_pol ? "high" : "low") +
               " pclk=" + std::string(pclk_pol ? "neg" : "pos") + "\n";
        out += "gamma=" + std::to_string(gamma) + " brightness=0x" + int_to_hex(brightness) + "\n";
         out += "nv3052c_rgb_mode=" + color_format_string(nv3052c_rgb_mode) + " madctl=0x" + int_to_hex(compute_madctl(scan, rgb_order)) +
             " inversion=" + std::to_string(inversion) + " rgb_order=" + (rgb_order ? "RGB" : "BGR") + "\n";
        out += "dma_burst=" + dma_burst_string(dma_burst) + " dma_max=" + dma_max_string(dma_max) + "\n";
        out += "num_fbs=" + std::to_string(num_fbs) + " fb_location=" + (fb_location == FbLocation::Psram ? "psram" : "internal") + "\n";
        out += "pattern=" + pattern_string(pattern) + " scan=" + scan_string(scan) + "\n";
        out += "reset_pulse_ms=" + std::to_string(reset_pulse_ms) + " delay_after_reset_ms=" + std::to_string(delay_after_reset_ms) + "\n";
        out += "delay_after_init_ms=" + std::to_string(delay_after_init_ms) + " delay_before_stream_ms=" + std::to_string(delay_before_stream_ms) + "\n";
        out += "de_mode=" + de_mode_string(de_mode) + "\n";
        return out;
    }

    static std::string color_format_string(ColorFormat fmt) {
        switch (fmt) {
            case ColorFormat::RGB565: return "RGB565";
            case ColorFormat::RGB666: return "RGB666";
            case ColorFormat::RGB888: return "RGB888";
        }
        return "unknown";
    }

    static std::string byte_order_string(ByteOrder order) {
        switch (order) {
            case ByteOrder::Normal: return "normal";
            case ByteOrder::SwapBytes: return "swap_bytes";
            case ByteOrder::SwapRgbBgr: return "swap_rgb_bgr";
        }
        return "unknown";
    }

    static std::string alignment_string(AlignmentMode mode) {
        switch (mode) {
            case AlignmentMode::Align4: return "4";
            case AlignmentMode::Align8: return "8";
            case AlignmentMode::Align16: return "16";
            case AlignmentMode::Align32: return "32";
            case AlignmentMode::Misaligned: return "misaligned";
        }
        return "unknown";
    }

    static std::string dma_burst_string(DmaBurst burst) {
        switch (burst) {
            case DmaBurst::B8: return "8";
            case DmaBurst::B16: return "16";
            case DmaBurst::B32: return "32";
            case DmaBurst::B64: return "64";
            case DmaBurst::B128: return "128";
        }
        return "unknown";
    }

    static std::string dma_max_string(DmaMaxTransfer max) {
        switch (max) {
            case DmaMaxTransfer::KB4: return "4KB";
            case DmaMaxTransfer::KB8: return "8KB";
            case DmaMaxTransfer::KB16: return "16KB";
            case DmaMaxTransfer::KB32: return "32KB";
        }
        return "unknown";
    }

    static std::string pattern_string(PatternType pattern) {
        switch (pattern) {
            case PatternType::Solid: return "solid";
            case PatternType::Gradient: return "gradient";
            case PatternType::Checkerboard: return "checkerboard";
            case PatternType::Bars: return "bars";
            case PatternType::WalkingBit: return "walking_bit";
            case PatternType::Diagonal: return "diagonal";
        }
        return "unknown";
    }

    static std::string scan_string(ScanDirection scan) {
        switch (scan) {
            case ScanDirection::Rot0: return "rot0";
            case ScanDirection::Rot90: return "rot90";
            case ScanDirection::Rot180: return "rot180";
            case ScanDirection::Rot270: return "rot270";
            case ScanDirection::MirrorX: return "mirror_x";
            case ScanDirection::MirrorY: return "mirror_y";
            case ScanDirection::FlipXY: return "flip_xy";
        }
        return "unknown";
    }

    static std::string de_mode_string(DeMode mode) {
        switch (mode) {
            case DeMode::DeOnly: return "de_only";
            case DeMode::HvOnly: return "hv_only";
            case DeMode::Both: return "both";
        }
        return "unknown";
    }

    static uint8_t compute_madctl(ScanDirection scan, bool rgb_order) {
        uint8_t madctl = 0;
        switch (scan) {
            case ScanDirection::Rot0:
                madctl = 0;
                break;
            case ScanDirection::Rot90:
                madctl = (1 << 5) | (1 << 6);
                break;
            case ScanDirection::Rot180:
                madctl = (1 << 6) | (1 << 7);
                break;
            case ScanDirection::Rot270:
                madctl = (1 << 5) | (1 << 7);
                break;
            case ScanDirection::MirrorX:
                madctl = (1 << 6);
                break;
            case ScanDirection::MirrorY:
                madctl = (1 << 7);
                break;
            case ScanDirection::FlipXY:
                madctl = (1 << 5) | (1 << 6) | (1 << 7);
                break;
        }
        if (!rgb_order) {
            madctl |= (1 << 3);
        }
        return madctl;
    }

    static std::string int_to_hex(int value) {
        char buf[5] = {0};
        snprintf(buf, sizeof(buf), "%02X", value & 0xFF);
        return std::string(buf);
    }
};

class ParameterSweep {
public:
    ParameterSweep() {
        baseline_ = baseline();
        history_.push_back(baseline_);
        history_index_ = 0;
        pclk_values_ = build_pclk_sequence(6000000, 20000000, 1000000);
        reset_indices();
    }

    const ParameterSet& current() const {
        return history_[history_index_];
    }

    bool advance() {
        if (history_index_ + 1 < history_.size()) {
            history_index_++;
            return true;
        }
        ParameterSet next;
        if (!next_candidate(next)) {
            return false;
        }
        history_.push_back(next);
        history_index_ = history_.size() - 1;
        return true;
    }

    bool retreat() {
        if (history_index_ == 0) {
            return false;
        }
        history_index_--;
        return true;
    }

    void record_valid() {
        valid_found_ = true;
    }

    bool valid_found() const {
        return valid_found_;
    }

private:
    static ParameterSet baseline() {
        ParameterSet p;
        p.stride_delta_px = 0;
        p.color_format = ColorFormat::RGB565;
        p.byte_order = ByteOrder::Normal;
        p.fb_alignment = AlignmentMode::Align16;
        p.bounce_lines = 4;
        p.hsync_pw = AppConfig::DEFAULT_HSYNC_PW;
        p.hbp = AppConfig::DEFAULT_HBP;
        p.hfp = AppConfig::DEFAULT_HFP;
        p.vsync_pw = AppConfig::DEFAULT_VSYNC_PW;
        p.vbp = AppConfig::DEFAULT_VBP;
        p.vfp = AppConfig::DEFAULT_VFP;
        p.pclk_hz = AppConfig::DEFAULT_PCLK_HZ;
        p.hsync_pol = false;
        p.vsync_pol = false;
        p.de_pol = false;
        p.pclk_pol = false;
        p.gamma = 0;
        p.brightness = 0x80;
        p.nv3052c_rgb_mode = ColorFormat::RGB565;
        p.madctl = 0x00;
        p.inversion = 0;
        p.rgb_order = true;
        p.dma_burst = DmaBurst::B32;
        p.dma_max = DmaMaxTransfer::KB8;
        p.num_fbs = 1;
        p.fb_location = FbLocation::Psram;
        p.pattern = PatternType::Checkerboard;
        p.scan = ScanDirection::Rot0;
        p.reset_pulse_ms = 10;
        p.delay_after_reset_ms = 20;
        p.delay_after_init_ms = 20;
        p.delay_before_stream_ms = 20;
        p.de_mode = DeMode::Both;
        return p;
    }

    static std::vector<int> build_pclk_sequence(int min_hz, int max_hz, int step_hz) {
        std::vector<int> seq;
        int mid = (min_hz + max_hz) / 2;
        int q1 = (min_hz + mid) / 2;
        int q3 = (mid + max_hz) / 2;
        seq.push_back(mid);
        seq.push_back(q1);
        seq.push_back(q3);
        seq.push_back((min_hz + q1) / 2);
        seq.push_back((q1 + mid) / 2);
        seq.push_back((mid + q3) / 2);
        seq.push_back((q3 + max_hz) / 2);
        for (int hz = min_hz; hz <= max_hz; hz += step_hz) {
            if (std::find(seq.begin(), seq.end(), hz) == seq.end()) {
                seq.push_back(hz);
            }
        }
        return seq;
    }

    void reset_indices() {
        tier_ = 0;
        i1_ = i2_ = i3_ = i4_ = i5_ = 0;
    }

    bool next_candidate(ParameterSet& out) {
        const std::array<int, 7> stride_deltas = {0, 4, 8, 16, -4, -8, -16};
        const std::array<ColorFormat, 3> formats = {ColorFormat::RGB565, ColorFormat::RGB666, ColorFormat::RGB888};
        const std::array<ByteOrder, 3> byte_orders = {ByteOrder::Normal, ByteOrder::SwapBytes, ByteOrder::SwapRgbBgr};
        const std::array<AlignmentMode, 5> alignments = {AlignmentMode::Align4, AlignmentMode::Align8, AlignmentMode::Align16, AlignmentMode::Align32, AlignmentMode::Misaligned};
        const std::array<int, 5> bounce_lines = {1, 2, 4, 8, 16};
        const std::array<int, 5> reset_delays = {5, 10, 20, 50, 100};
        const std::array<int, 5> init_delays = {5, 10, 20, 50, 100};
        const std::array<int, 5> stream_delays = {5, 10, 20, 50, 100};
        const std::array<int, 5> pulse_widths = {2, 4, 6, 8, 10};
        const std::array<int, 5> porch_values = {8, 12, 16, 20, 24};
        const std::array<bool, 2> bools = {false, true};
        const std::array<int, 4> gammas = {0, 1, 2, 3};
        const std::array<int, 5> brightness = {0x40, 0x80, 0xA0, 0xC0, 0xFF};
        const std::array<int, 4> inversion = {0, 1, 2, 3};
        const std::array<bool, 2> rgb_orders = {true, false};
        const std::array<DmaBurst, 5> bursts = {DmaBurst::B8, DmaBurst::B16, DmaBurst::B32, DmaBurst::B64, DmaBurst::B128};
        const std::array<DmaMaxTransfer, 4> dma_max = {DmaMaxTransfer::KB4, DmaMaxTransfer::KB8, DmaMaxTransfer::KB16, DmaMaxTransfer::KB32};
        const std::array<int, 3> num_fbs = {0, 1, 2};
        const std::array<FbLocation, 1> fb_locs = {FbLocation::Psram};
        const std::array<PatternType, 6> patterns = {PatternType::Solid, PatternType::Gradient, PatternType::Checkerboard, PatternType::Bars, PatternType::WalkingBit, PatternType::Diagonal};
        const std::array<ScanDirection, 7> scans = {ScanDirection::Rot0, ScanDirection::Rot90, ScanDirection::Rot180, ScanDirection::Rot270, ScanDirection::MirrorX, ScanDirection::MirrorY, ScanDirection::FlipXY};
        const std::array<DeMode, 3> de_modes = {DeMode::DeOnly, DeMode::HvOnly, DeMode::Both};

        while (tier_ <= 14) {
            ParameterSet p = baseline_;
            switch (tier_) {
                case 0: {
                    if (i1_ >= static_cast<int>(pclk_values_.size())) {
                        tier_++; reset_minor();
                        continue;
                    }
                    p.pclk_hz = pclk_values_[i1_++];
                    break;
                }
                case 1: {
                    if (i1_ >= static_cast<int>(pulse_widths.size())) { tier_++; reset_minor(); continue; }
                    p.hsync_pw = pulse_widths[i1_++];
                    break;
                }
                case 2: {
                    if (i1_ >= static_cast<int>(pulse_widths.size())) { tier_++; reset_minor(); continue; }
                    p.vsync_pw = pulse_widths[i1_++];
                    break;
                }
                case 3: {
                    if (i1_ >= static_cast<int>(porch_values.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(porch_values.size())) { i1_++; i2_ = 0; continue; }
                    p.hbp = porch_values[i1_];
                    p.hfp = porch_values[i2_++];
                    break;
                }
                case 4: {
                    if (i1_ >= static_cast<int>(porch_values.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(porch_values.size())) { i1_++; i2_ = 0; continue; }
                    p.vbp = porch_values[i1_];
                    p.vfp = porch_values[i2_++];
                    break;
                }
                case 5: {
                    if (i1_ >= 2) { tier_++; reset_minor(); continue; }
                    if (i2_ >= 2) { i1_++; i2_ = i3_ = i4_ = 0; continue; }
                    if (i3_ >= 2) { i2_++; i3_ = i4_ = 0; continue; }
                    if (i4_ >= 2) { i3_++; i4_ = 0; continue; }
                    p.hsync_pol = bools[i1_];
                    p.vsync_pol = bools[i2_];
                    p.de_pol = bools[i3_];
                    p.pclk_pol = bools[i4_++];
                    break;
                }
                case 6: {
                    if (i1_ >= static_cast<int>(de_modes.size())) { tier_++; reset_minor(); continue; }
                    p.de_mode = de_modes[i1_++];
                    break;
                }
                case 7: {
                    if (i1_ >= static_cast<int>(formats.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(byte_orders.size())) { i1_++; i2_ = 0; continue; }
                    p.color_format = formats[i1_];
                    p.byte_order = byte_orders[i2_++];
                    p.nv3052c_rgb_mode = p.color_format;
                    break;
                }
                case 8: {
                    if (i1_ >= static_cast<int>(alignments.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(bounce_lines.size())) { i1_++; i2_ = i3_ = i4_ = 0; continue; }
                    if (i3_ >= static_cast<int>(bursts.size())) { i2_++; i3_ = i4_ = 0; continue; }
                    if (i4_ >= static_cast<int>(dma_max.size())) { i3_++; i4_ = 0; continue; }
                    p.fb_alignment = alignments[i1_];
                    p.bounce_lines = bounce_lines[i2_];
                    p.dma_burst = bursts[i3_];
                    p.dma_max = dma_max[i4_++];
                    break;
                }
                case 9: {
                    if (i1_ >= static_cast<int>(num_fbs.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(fb_locs.size())) { i1_++; i2_ = 0; continue; }
                    p.num_fbs = num_fbs[i1_];
                    p.fb_location = fb_locs[i2_++];
                    break;
                }
                case 10: {
                    if (i1_ >= static_cast<int>(stride_deltas.size())) { tier_++; reset_minor(); continue; }
                    p.stride_delta_px = stride_deltas[i1_++];
                    break;
                }
                case 11: {
                    if (i1_ >= static_cast<int>(gammas.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(brightness.size())) { i1_++; i2_ = i3_ = i4_ = i5_ = 0; continue; }
                    if (i3_ >= static_cast<int>(inversion.size())) { i2_++; i3_ = i4_ = i5_ = 0; continue; }
                    if (i4_ >= static_cast<int>(scans.size())) { i3_++; i4_ = i5_ = 0; continue; }
                    if (i5_ >= static_cast<int>(rgb_orders.size())) { i4_++; i5_ = 0; continue; }
                    p.gamma = gammas[i1_];
                    p.brightness = brightness[i2_];
                    p.inversion = inversion[i3_];
                    p.scan = scans[i4_];
                    p.rgb_order = rgb_orders[i5_++];
                    break;
                }
                case 12: {
                    if (i1_ >= static_cast<int>(patterns.size())) { tier_++; reset_minor(); continue; }
                    p.pattern = patterns[i1_++];
                    break;
                }
                case 13: {
                    if (i1_ >= static_cast<int>(reset_delays.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(reset_delays.size())) { i1_++; i2_ = i3_ = i4_ = 0; continue; }
                    if (i3_ >= static_cast<int>(init_delays.size())) { i2_++; i3_ = i4_ = 0; continue; }
                    if (i4_ >= static_cast<int>(stream_delays.size())) { i3_++; i4_ = 0; continue; }
                    p.reset_pulse_ms = reset_delays[i1_];
                    p.delay_after_reset_ms = reset_delays[i2_];
                    p.delay_after_init_ms = init_delays[i3_];
                    p.delay_before_stream_ms = stream_delays[i4_++];
                    break;
                }
                case 14: {
                    if (i1_ >= static_cast<int>(formats.size())) { tier_++; reset_minor(); continue; }
                    if (i2_ >= static_cast<int>(patterns.size())) { i1_++; i2_ = 0; continue; }
                    p.color_format = formats[i1_];
                    p.pattern = patterns[i2_++];
                    break;
                }
                default:
                    return false;
            }

            if (!equals(p, baseline_)) {
                out = p;
                return true;
            }
        }
        return false;
    }

    void reset_minor() {
        i1_ = i2_ = i3_ = i4_ = i5_ = 0;
    }

    static bool equals(const ParameterSet& a, const ParameterSet& b) {
        return a.stride_delta_px == b.stride_delta_px &&
               a.color_format == b.color_format &&
               a.byte_order == b.byte_order &&
               a.fb_alignment == b.fb_alignment &&
               a.bounce_lines == b.bounce_lines &&
               a.hsync_pw == b.hsync_pw &&
               a.hbp == b.hbp &&
               a.hfp == b.hfp &&
               a.vsync_pw == b.vsync_pw &&
               a.vbp == b.vbp &&
               a.vfp == b.vfp &&
               a.pclk_hz == b.pclk_hz &&
               a.hsync_pol == b.hsync_pol &&
               a.vsync_pol == b.vsync_pol &&
               a.de_pol == b.de_pol &&
               a.pclk_pol == b.pclk_pol &&
               a.gamma == b.gamma &&
               a.brightness == b.brightness &&
               a.nv3052c_rgb_mode == b.nv3052c_rgb_mode &&
               a.madctl == b.madctl &&
               a.inversion == b.inversion &&
               a.rgb_order == b.rgb_order &&
               a.dma_burst == b.dma_burst &&
               a.dma_max == b.dma_max &&
               a.num_fbs == b.num_fbs &&
               a.fb_location == b.fb_location &&
               a.pattern == b.pattern &&
               a.scan == b.scan &&
               a.reset_pulse_ms == b.reset_pulse_ms &&
               a.delay_after_reset_ms == b.delay_after_reset_ms &&
               a.delay_after_init_ms == b.delay_after_init_ms &&
               a.delay_before_stream_ms == b.delay_before_stream_ms &&
               a.de_mode == b.de_mode;
    }

    std::vector<ParameterSet> history_;
    size_t history_index_ = 0;
    ParameterSet baseline_{};
    std::vector<int> pclk_values_{};
    int tier_ = 0;
    int i1_ = 0;
    int i2_ = 0;
    int i3_ = 0;
    int i4_ = 0;
    int i5_ = 0;
    bool valid_found_ = false;
};

class ButtonHandler {
public:
    void init(int pin_up, int pin_down) {
        pin_up_ = pin_up;
        pin_down_ = pin_down;
        gpio_config_t cfg = {};
        cfg.pin_bit_mask = (1ULL << pin_up_) | (1ULL << pin_down_);
        cfg.mode = GPIO_MODE_INPUT;
        cfg.pull_up_en = GPIO_PULLUP_ENABLE;
        cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
        cfg.intr_type = GPIO_INTR_DISABLE;
        gpio_config(&cfg);
    }

    bool up_pressed() {
        return debounce(pin_up_, last_up_state_);
    }

    bool down_pressed() {
        return debounce(pin_down_, last_down_state_);
    }

private:
    bool debounce(int pin, bool& last_state) {
        bool state = gpio_get_level(static_cast<gpio_num_t>(pin)) == 0;
        if (state && !last_state && (esp_timer_get_time() - last_change_us_) > 50000) {
            last_state = true;
            last_change_us_ = esp_timer_get_time();
            return true;
        }
        if (!state && last_state) {
            last_state = false;
            last_change_us_ = esp_timer_get_time();
        }
        return false;
    }

    int pin_up_ = -1;
    int pin_down_ = -1;
    bool last_up_state_ = false;
    bool last_down_state_ = false;
    int64_t last_change_us_ = 0;
};

class SignatureDetector {
public:
    void init(int de_monitor_gpio) {
        de_gpio_ = de_monitor_gpio;
        if (de_gpio_ >= 0) {
            gpio_config_t cfg = {};
            cfg.pin_bit_mask = 1ULL << de_gpio_;
            cfg.mode = GPIO_MODE_INPUT;
            cfg.pull_up_en = GPIO_PULLUP_DISABLE;
            cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
            cfg.intr_type = GPIO_INTR_DISABLE;
            gpio_config(&cfg);
        }
    }

    void on_frame(bool non_black, bool pattern_ok) {
        if (non_black) {
            consecutive_non_black_++;
        } else {
            consecutive_non_black_ = 0;
        }
        if (pattern_ok) {
            consecutive_pattern_++;
        } else {
            consecutive_pattern_ = 0;
        }
        if (de_gpio_ >= 0) {
            bool de_high = gpio_get_level(static_cast<gpio_num_t>(de_gpio_)) == 1;
            if (de_high) {
                stable_de_samples_++;
            } else {
                stable_de_samples_ = 0;
            }
        }
    }

    bool is_valid() const {
        if (AppConfig::ENABLE_SOFT_SIGNATURE && consecutive_non_black_ >= AppConfig::SIGNATURE_REQUIRED_FRAMES) {
            return true;
        }
        if (AppConfig::ENABLE_PATTERN_SIGNATURE && consecutive_pattern_ >= AppConfig::SIGNATURE_REQUIRED_FRAMES) {
            return true;
        }
        if (de_gpio_ >= 0 && stable_de_samples_ >= AppConfig::SIGNATURE_REQUIRED_FRAMES) {
            return true;
        }
        return false;
    }

    void reset() {
        consecutive_non_black_ = 0;
        consecutive_pattern_ = 0;
        stable_de_samples_ = 0;
    }

private:
    int de_gpio_ = -1;
    int consecutive_non_black_ = 0;
    int consecutive_pattern_ = 0;
    int stable_de_samples_ = 0;
};

struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

static uint16_t pack_rgb565(Color c) {
    return static_cast<uint16_t>(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3));
}

static uint32_t pack_rgb888(Color c) {
    return (static_cast<uint32_t>(c.r) << 16) | (static_cast<uint32_t>(c.g) << 8) | c.b;
}

static uint32_t pack_rgb666(Color c) {
    return (static_cast<uint32_t>(c.r & 0xFC) << 16) | (static_cast<uint32_t>(c.g & 0xFC) << 8) | (c.b & 0xFC);
}

class PatternRenderer {
public:
    void render(uint8_t* buffer, int width, int height, int stride_px, ColorFormat fmt, PatternType pattern, ByteOrder order, const std::string& overlay) {
        bool non_black = false;
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                Color c = pattern_color(pattern, x, y, width, height);
                if (c.r || c.g || c.b) {
                    non_black = true;
                }
                write_pixel(buffer, x, y, stride_px, fmt, order, c);
            }
        }

        draw_text(buffer, width, height, stride_px, fmt, order, overlay);
        last_non_black_ = non_black;
        last_pattern_signature_ = verify_signature(buffer, width, height, stride_px, fmt, order, pattern);
    }

    bool last_non_black() const {
        return last_non_black_;
    }

    bool last_pattern_signature() const {
        return last_pattern_signature_;
    }

private:
    Color pattern_color(PatternType pattern, int x, int y, int width, int height) {
        switch (pattern) {
            case PatternType::Solid: return {0x00, 0x80, 0xFF};
            case PatternType::Gradient: {
                return {static_cast<uint8_t>((x * 255) / width), static_cast<uint8_t>((y * 255) / height), 0x80};
            }
            case PatternType::Checkerboard: {
                bool on = ((x / 16) + (y / 16)) % 2 == 0;
                return on ? Color{0xFF, 0xFF, 0xFF} : Color{0x00, 0x00, 0x00};
            }
            case PatternType::Bars: {
                int bar = (x * 6) / width;
                static constexpr Color bars[6] = {
                    {0xFF, 0x00, 0x00}, {0x00, 0xFF, 0x00}, {0x00, 0x00, 0xFF},
                    {0xFF, 0xFF, 0x00}, {0x00, 0xFF, 0xFF}, {0xFF, 0x00, 0xFF}
                };
                return bars[bar];
            }
            case PatternType::WalkingBit: {
                int bit = (x / 20) % 8;
                uint8_t v = 1U << bit;
                return {v, static_cast<uint8_t>(v << 1), static_cast<uint8_t>(v << 2)};
            }
            case PatternType::Diagonal: {
                bool on = (x + y) % 32 < 16;
                return on ? Color{0x00, 0xFF, 0x80} : Color{0x00, 0x00, 0x00};
            }
        }
        return {0, 0, 0};
    }

    void write_pixel(uint8_t* buffer, int x, int y, int stride_px, ColorFormat fmt, ByteOrder order, Color c) {
        int bpp = bytes_per_pixel(fmt);
        uint8_t* pixel = buffer + (y * stride_px + x) * bpp;
        if (fmt == ColorFormat::RGB565) {
            uint16_t v = pack_rgb565(c);
            if (order == ByteOrder::SwapRgbBgr) {
                uint8_t r = c.r;
                c.r = c.b;
                c.b = r;
                v = pack_rgb565(c);
            }
            if (order == ByteOrder::SwapBytes) {
                v = (v >> 8) | (v << 8);
            }
            pixel[0] = static_cast<uint8_t>(v & 0xFF);
            pixel[1] = static_cast<uint8_t>(v >> 8);
        } else if (fmt == ColorFormat::RGB666) {
            uint32_t v = pack_rgb666(c);
            if (order == ByteOrder::SwapRgbBgr) {
                uint8_t r = c.r;
                c.r = c.b;
                c.b = r;
                v = pack_rgb666(c);
            }
            pixel[0] = static_cast<uint8_t>((v >> 16) & 0xFF);
            pixel[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
            pixel[2] = static_cast<uint8_t>(v & 0xFF);
        } else {
            uint32_t v = pack_rgb888(c);
            if (order == ByteOrder::SwapRgbBgr) {
                uint8_t r = c.r;
                c.r = c.b;
                c.b = r;
                v = pack_rgb888(c);
            }
            pixel[0] = static_cast<uint8_t>((v >> 16) & 0xFF);
            pixel[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
            pixel[2] = static_cast<uint8_t>(v & 0xFF);
        }
    }

    int bytes_per_pixel(ColorFormat fmt) {
        switch (fmt) {
            case ColorFormat::RGB565: return 2;
            case ColorFormat::RGB666: return 3;
            case ColorFormat::RGB888: return 3;
        }
        return 2;
    }

    void draw_text(uint8_t* buffer, int width, int height, int stride_px, ColorFormat fmt, ByteOrder order, const std::string& text) {
        const int start_x = 4;
        int x = start_x;
        int y = 4;
        for (char ch : text) {
            if (ch == '\n') {
                y += 8;
                x = start_x;
                continue;
            }
            if (y + 7 >= height) {
                break;
            }
            draw_char(buffer, width, height, stride_px, fmt, order, x, y, ch, {0xFF, 0xFF, 0xFF});
            x += 6;
            if (x + 5 >= width) {
                y += 8;
                x = start_x;
            }
        }
    }

    void draw_char(uint8_t* buffer, int width, int height, int stride_px, ColorFormat fmt, ByteOrder order, int x, int y, char ch, Color fg) {
        if (ch < 32 || ch > 126) {
            return;
        }
        const uint8_t* glyph = font5x7_[ch - 32];
        for (int row = 0; row < 7; ++row) {
            uint8_t bits = glyph[row];
            for (int col = 0; col < 5; ++col) {
                if (bits & (1 << col)) {
                    if (x + col < width && y + row < height) {
                        write_pixel(buffer, x + col, y + row, stride_px, fmt, order, fg);
                    }
                }
            }
        }
    }

    Color read_pixel(const uint8_t* buffer, int x, int y, int stride_px, ColorFormat fmt, ByteOrder order) {
        int bpp = bytes_per_pixel(fmt);
        const uint8_t* pixel = buffer + (y * stride_px + x) * bpp;
        if (fmt == ColorFormat::RGB565) {
            uint16_t v = static_cast<uint16_t>(pixel[0] | (pixel[1] << 8));
            if (order == ByteOrder::SwapBytes) {
                v = (v >> 8) | (v << 8);
            }
            uint8_t r = static_cast<uint8_t>((v >> 8) & 0xF8);
            uint8_t g = static_cast<uint8_t>((v >> 3) & 0xFC);
            uint8_t b = static_cast<uint8_t>((v << 3) & 0xF8);
            if (order == ByteOrder::SwapRgbBgr) {
                std::swap(r, b);
            }
            return {r, g, b};
        }
        if (fmt == ColorFormat::RGB666) {
            uint8_t r = pixel[0] & 0xFC;
            uint8_t g = pixel[1] & 0xFC;
            uint8_t b = pixel[2] & 0xFC;
            if (order == ByteOrder::SwapRgbBgr) {
                std::swap(r, b);
            }
            return {r, g, b};
        }
        uint8_t r = pixel[0];
        uint8_t g = pixel[1];
        uint8_t b = pixel[2];
        if (order == ByteOrder::SwapRgbBgr) {
            std::swap(r, b);
        }
        return {r, g, b};
    }

    bool verify_signature(const uint8_t* buffer, int width, int height, int stride_px, ColorFormat fmt, ByteOrder order, PatternType pattern) {
        struct Sample {
            int x;
            int y;
        };
        const std::array<Sample, 5> samples = {
            Sample{width - 8, height - 8},
            Sample{width / 2, height / 2},
            Sample{width / 3, height * 2 / 3},
            Sample{width * 3 / 4, height / 4},
            Sample{width / 4, height * 3 / 4}
        };

        for (const auto& s : samples) {
            Color expected = pattern_color(pattern, s.x, s.y, width, height);
            Color actual = read_pixel(buffer, s.x, s.y, stride_px, fmt, order);
            if (std::abs(static_cast<int>(expected.r) - static_cast<int>(actual.r)) > 8 ||
                std::abs(static_cast<int>(expected.g) - static_cast<int>(actual.g)) > 8 ||
                std::abs(static_cast<int>(expected.b) - static_cast<int>(actual.b)) > 8) {
                return false;
            }
        }
        return true;
    }

    bool last_non_black_ = false;
    bool last_pattern_signature_ = false;

    static constexpr uint8_t font5x7_[95][7] = {
        {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // space
        {0x04,0x04,0x04,0x04,0x00,0x00,0x04}, // !
        {0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}, // "
        {0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}, // #
        {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, // $
        {0x19,0x19,0x02,0x04,0x08,0x13,0x13}, // %
        {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, // &
        {0x06,0x04,0x08,0x00,0x00,0x00,0x00}, // '
        {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, // (
        {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, // )
        {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, // *
        {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, // +
        {0x00,0x00,0x00,0x00,0x06,0x04,0x08}, // ,
        {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, // -
        {0x00,0x00,0x00,0x00,0x00,0x06,0x06}, // .
        {0x01,0x02,0x04,0x08,0x10,0x00,0x00}, // /
        {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, // 0
        {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, // 1
        {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}, // 2
        {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, // 3
        {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, // 4
        {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, // 5
        {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, // 6
        {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, // 7
        {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, // 8
        {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, // 9
        {0x00,0x06,0x06,0x00,0x06,0x06,0x00}, // :
        {0x00,0x06,0x06,0x00,0x06,0x04,0x08}, // ;
        {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, // <
        {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, // =
        {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, // >
        {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, // ?
        {0x0E,0x11,0x01,0x0D,0x15,0x15,0x0E}, // @
        {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, // A
        {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, // B
        {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, // C
        {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, // D
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, // E
        {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, // F
        {0x0E,0x11,0x10,0x10,0x13,0x11,0x0F}, // G
        {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, // H
        {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, // I
        {0x01,0x01,0x01,0x01,0x11,0x11,0x0E}, // J
        {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, // K
        {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, // L
        {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, // M
        {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, // N
        {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, // O
        {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, // P
        {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, // Q
        {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, // R
        {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, // S
        {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, // T
        {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, // U
        {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, // V
        {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}, // W
        {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, // X
        {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, // Y
        {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, // Z
        {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, // [
        {0x10,0x08,0x04,0x02,0x01,0x00,0x00}, // backslash
        {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, // ]
        {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, // ^
        {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, // _
        {0x08,0x04,0x02,0x00,0x00,0x00,0x00}, // `
        {0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F}, // a
        {0x10,0x10,0x1E,0x11,0x11,0x11,0x1E}, // b
        {0x00,0x00,0x0E,0x11,0x10,0x11,0x0E}, // c
        {0x01,0x01,0x0F,0x11,0x11,0x11,0x0F}, // d
        {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E}, // e
        {0x06,0x08,0x1E,0x08,0x08,0x08,0x08}, // f
        {0x00,0x00,0x0F,0x11,0x11,0x0F,0x01}, // g
        {0x10,0x10,0x1E,0x11,0x11,0x11,0x11}, // h
        {0x04,0x00,0x0C,0x04,0x04,0x04,0x0E}, // i
        {0x02,0x00,0x06,0x02,0x02,0x12,0x0C}, // j
        {0x10,0x10,0x11,0x12,0x1C,0x12,0x11}, // k
        {0x0C,0x04,0x04,0x04,0x04,0x04,0x0E}, // l
        {0x00,0x00,0x1B,0x15,0x15,0x11,0x11}, // m
        {0x00,0x00,0x1E,0x11,0x11,0x11,0x11}, // n
        {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E}, // o
        {0x00,0x00,0x1E,0x11,0x11,0x1E,0x10}, // p
        {0x00,0x00,0x0F,0x11,0x11,0x0F,0x01}, // q
        {0x00,0x00,0x1E,0x11,0x10,0x10,0x10}, // r
        {0x00,0x00,0x0F,0x10,0x0E,0x01,0x1E}, // s
        {0x08,0x08,0x1E,0x08,0x08,0x08,0x06}, // t
        {0x00,0x00,0x11,0x11,0x11,0x11,0x0F}, // u
        {0x00,0x00,0x11,0x11,0x11,0x0A,0x04}, // v
        {0x00,0x00,0x11,0x11,0x15,0x15,0x0A}, // w
        {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11}, // x
        {0x00,0x00,0x11,0x11,0x11,0x0F,0x01}, // y
        {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}, // z
        {0x02,0x04,0x04,0x08,0x04,0x04,0x02}, // {
        {0x04,0x04,0x04,0x00,0x04,0x04,0x04}, // |
        {0x08,0x04,0x04,0x02,0x04,0x04,0x08}, // }
        {0x00,0x04,0x0A,0x11,0x00,0x00,0x00}  // ~
    };
};

class Nv3052cDriver {
public:
    bool init_spi() {
        if (AppConfig::ENABLE_PANEL_I2C_EXPANDER) {
            return init_expander();
        }
        if (!AppConfig::ENABLE_PANEL_SPI) {
            return false;
        }
        spi_bus_config_t buscfg = {};
        buscfg.mosi_io_num = AppConfig::PIN_SPI_MOSI;
        buscfg.miso_io_num = -1;
        buscfg.sclk_io_num = AppConfig::PIN_SPI_CLK;
        buscfg.quadwp_io_num = -1;
        buscfg.quadhd_io_num = -1;
        buscfg.max_transfer_sz = 64;
        spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO);

        spi_device_interface_config_t devcfg = {};
        devcfg.clock_speed_hz = 10 * 1000 * 1000;
        devcfg.mode = 0;
        devcfg.spics_io_num = AppConfig::PIN_SPI_CS;
        devcfg.queue_size = 1;
        spi_bus_add_device(SPI2_HOST, &devcfg, &spi_);

        gpio_config_t dc_cfg = {};
        dc_cfg.pin_bit_mask = 1ULL << AppConfig::PIN_SPI_DC;
        dc_cfg.mode = GPIO_MODE_OUTPUT;
        gpio_config(&dc_cfg);
        return true;
    }

    void reset_panel(int delay_ms) {
        if (AppConfig::ENABLE_PANEL_I2C_EXPANDER && expander_.ready()) {
            expander_.set_output(AppConfig::PCA_PIN_RST, false);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
            expander_.set_output(AppConfig::PCA_PIN_RST, true);
            return;
        }
        int pin = AppConfig::PIN_RST;
        if (pin < 0) {
            return;
        }
        gpio_config_t cfg = {};
        cfg.pin_bit_mask = 1ULL << pin;
        cfg.mode = GPIO_MODE_OUTPUT;
        gpio_config(&cfg);
        gpio_set_level(static_cast<gpio_num_t>(pin), 0);
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
        gpio_set_level(static_cast<gpio_num_t>(pin), 1);
    }

    void set_backlight(bool on) {
        if (AppConfig::ENABLE_PANEL_I2C_EXPANDER && expander_.ready()) {
            expander_.set_output(AppConfig::PCA_PIN_BK, on);
        }
    }

    void apply(const ParameterSet& p) {
        if (AppConfig::ENABLE_PANEL_I2C_EXPANDER && !expander_.ready()) {
            return;
        }
        if (!AppConfig::ENABLE_PANEL_I2C_EXPANDER && (!AppConfig::ENABLE_PANEL_SPI || spi_ == nullptr)) {
            return;
        }
        uint8_t madctl = build_madctl(p.scan, p.rgb_order);
        send_cmd(0xB0, {static_cast<uint8_t>(p.gamma)});
        send_cmd(0x51, {static_cast<uint8_t>(p.brightness)});
        send_cmd(0x36, {madctl});
        send_cmd(0x21, {static_cast<uint8_t>(p.inversion)});
        uint8_t mode = (p.nv3052c_rgb_mode == ColorFormat::RGB565) ? 0x55 : 0x66;
        send_cmd(0x3A, {mode});
    }

private:
    void send_cmd(uint8_t cmd, std::initializer_list<uint8_t> data) {
        if (AppConfig::ENABLE_PANEL_I2C_EXPANDER && expander_.ready()) {
            bitbang_write(cmd, data);
            return;
        }
        if (!spi_) {
            return;
        }
        gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_SPI_DC), 0);
        spi_transaction_t t = {};
        t.length = 8;
        t.tx_buffer = &cmd;
        spi_device_transmit(spi_, &t);
        if (!data.size()) {
            return;
        }
        gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_SPI_DC), 1);
        std::vector<uint8_t> buf(data);
        spi_transaction_t d = {};
        d.length = buf.size() * 8;
        d.tx_buffer = buf.data();
        spi_device_transmit(spi_, &d);
    }

    uint8_t build_madctl(ScanDirection scan, bool rgb_order) {
        // MADCTL bits: MY(7), MX(6), MV(5), ML(4), RGB(3)
        uint8_t madctl = 0;
        switch (scan) {
            case ScanDirection::Rot0:
                madctl = 0;
                break;
            case ScanDirection::Rot90:
                madctl = (1 << 5) | (1 << 6);
                break;
            case ScanDirection::Rot180:
                madctl = (1 << 6) | (1 << 7);
                break;
            case ScanDirection::Rot270:
                madctl = (1 << 5) | (1 << 7);
                break;
            case ScanDirection::MirrorX:
                madctl = (1 << 6);
                break;
            case ScanDirection::MirrorY:
                madctl = (1 << 7);
                break;
            case ScanDirection::FlipXY:
                madctl = (1 << 5) | (1 << 6) | (1 << 7);
                break;
        }
        if (!rgb_order) {
            madctl |= (1 << 3);
        }
        return madctl;
    }

    class Pca9554 {
    public:
        bool init() {
            if (!AppConfig::ENABLE_PANEL_I2C_EXPANDER) {
                return false;
            }
            
            // Initialize GPIO pins for software I2C
            gpio_config_t cfg = {};
            cfg.pin_bit_mask = (1ULL << AppConfig::PIN_I2C_SDA) | (1ULL << AppConfig::PIN_I2C_SCL);
            cfg.mode = GPIO_MODE_OUTPUT_OD;  // Open-drain mode for I2C
            cfg.pull_up_en = GPIO_PULLUP_ENABLE;
            cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
            gpio_config(&cfg);
            
            // Set pins high initially
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 1);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 1);
            esp_rom_delay_us(5);
            
            output_state_ = 0xFF;
            config_state_ = 0xFF;
            bool ok = true;
            ok &= write_reg(0x03, config_state_);
            ok &= write_reg(0x02, 0x00);
            ok &= write_reg(0x01, output_state_);
            ready_ = ok;
            if (!ok) {
                ESP_LOGE(kTag, "PCA9554 init failed (no ACK)");
            }
            return ok;
        }

        bool ready() const {
            return ready_;
        }

        void set_output(int pin, bool level) {
            if (!ready_ || pin < 0 || pin > 7) {
                return;
            }
            config_state_ &= static_cast<uint8_t>(~(1U << pin));
            write_reg(0x03, config_state_);
            if (level) {
                output_state_ |= static_cast<uint8_t>(1U << pin);
            } else {
                output_state_ &= static_cast<uint8_t>(~(1U << pin));
            }
            write_reg(0x01, output_state_);
        }

    private:
        // Software I2C timing (approximately 100kHz)
        static constexpr int I2C_DELAY_US = 5;
        
        void i2c_start() {
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 1);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 1);
            esp_rom_delay_us(I2C_DELAY_US);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 0);  // SDA low while SCL high = START
            esp_rom_delay_us(I2C_DELAY_US);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 0);
            esp_rom_delay_us(I2C_DELAY_US);
        }
        
        void i2c_stop() {
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 0);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 1);
            esp_rom_delay_us(I2C_DELAY_US);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 1);  // SDA high while SCL high = STOP
            esp_rom_delay_us(I2C_DELAY_US);
        }
        
        bool i2c_write_byte(uint8_t byte) {
            for (int i = 7; i >= 0; --i) {
                bool bit = (byte >> i) & 0x01;
                gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), bit ? 1 : 0);
                esp_rom_delay_us(I2C_DELAY_US);
                gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 1);
                esp_rom_delay_us(I2C_DELAY_US * 2);
                gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 0);
                esp_rom_delay_us(I2C_DELAY_US);
            }
            // Read ACK bit
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA), 1);  // Release for slave ACK
            esp_rom_delay_us(I2C_DELAY_US);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 1);
            esp_rom_delay_us(I2C_DELAY_US * 2);
            bool ack = (gpio_get_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SDA)) == 0);
            gpio_set_level(static_cast<gpio_num_t>(AppConfig::PIN_I2C_SCL), 0);
            esp_rom_delay_us(I2C_DELAY_US);
            return ack;
        }
        
        bool write_reg(uint8_t reg, uint8_t value) {
            i2c_start();
            bool ok = true;
            ok &= i2c_write_byte((AppConfig::PCA9554_I2C_ADDR << 1) | 0);  // Address + Write bit
            ok &= i2c_write_byte(reg);
            ok &= i2c_write_byte(value);
            i2c_stop();
            return ok;
        }

        bool ready_ = false;
        uint8_t output_state_ = 0xFF;
        uint8_t config_state_ = 0xFF;
    };

    bool init_expander() {
        if (!expander_.init()) {
            ESP_LOGW(kTag, "PCA9554 init failed");
            return false;
        }
        ESP_LOGI(kTag, "PCA9554 init OK (software I2C)");
        expander_.set_output(AppConfig::PCA_PIN_CS, true);
        expander_.set_output(AppConfig::PCA_PIN_SCK, false);
        expander_.set_output(AppConfig::PCA_PIN_MOSI, false);
        expander_.set_output(AppConfig::PCA_PIN_DC, false);
        expander_.set_output(AppConfig::PCA_PIN_BK, true);
        expander_.set_output(AppConfig::PCA_PIN_RST, true);
        return true;
    }

    void bitbang_write(uint8_t cmd, std::initializer_list<uint8_t> data) {
        expander_.set_output(AppConfig::PCA_PIN_CS, false);
        expander_.set_output(AppConfig::PCA_PIN_DC, false);
        shift_out(cmd);
        if (data.size()) {
            expander_.set_output(AppConfig::PCA_PIN_DC, true);
            for (uint8_t v : data) {
                shift_out(v);
            }
        }
        expander_.set_output(AppConfig::PCA_PIN_CS, true);
    }

    void shift_out(uint8_t value) {
        for (int i = 7; i >= 0; --i) {
            bool bit = (value >> i) & 0x01;
            expander_.set_output(AppConfig::PCA_PIN_MOSI, bit);
            expander_.set_output(AppConfig::PCA_PIN_SCK, true);
            esp_rom_delay_us(1);
            expander_.set_output(AppConfig::PCA_PIN_SCK, false);
            esp_rom_delay_us(1);
        }
    }

    spi_device_handle_t spi_ = nullptr;
    Pca9554 expander_{};
};

class DisplayDriver {
public:
    bool init(const ParameterSet& p) {
        deinit();
        ESP_LOGI(kTag, "Display init start");
        nv3052c_.init_spi();
        nv3052c_.reset_panel(p.reset_pulse_ms);
        vTaskDelay(pdMS_TO_TICKS(p.delay_after_reset_ms));

        int bpp = bytes_per_pixel(p.color_format);
        stride_px_ = AppConfig::H_RES + p.stride_delta_px;
        if (stride_px_ < AppConfig::H_RES) {
            stride_px_ = AppConfig::H_RES;
        }
        if (p.fb_alignment != AlignmentMode::Misaligned) {
            int align_bytes = alignment_bytes(p.fb_alignment);
            int stride_bytes = stride_px_ * bpp;
            stride_bytes = (stride_bytes + align_bytes - 1) / align_bytes * align_bytes;
            stride_px_ = stride_bytes / bpp;
        }
        size_t fb_size = stride_px_ * AppConfig::V_RES * bpp;
        allocate_framebuffer(fb_size, p.fb_alignment, p.fb_location);
        if (!fb_aligned_) {
            ESP_LOGE(kTag, "Failed to allocate framebuffer");
            return false;
        }
        ESP_LOGI(kTag, "Framebuffer allocated (%u bytes)", static_cast<unsigned>(fb_size));

        esp_lcd_rgb_panel_config_t panel_config = {};
        panel_config.data_width = data_width_for_format(p.color_format);
        panel_config.psram_trans_align = alignment_bytes(p.fb_alignment);
        panel_config.sram_trans_align = alignment_bytes(p.fb_alignment);
        panel_config.clk_src = LCD_CLK_SRC_PLL160M;
        panel_config.disp_gpio_num = AppConfig::PIN_DISP_EN;
        panel_config.pclk_gpio_num = AppConfig::PIN_PCLK;
        panel_config.hsync_gpio_num = (p.de_mode == DeMode::DeOnly) ? -1 : AppConfig::PIN_HSYNC;
        panel_config.vsync_gpio_num = (p.de_mode == DeMode::DeOnly) ? -1 : AppConfig::PIN_VSYNC;
        panel_config.de_gpio_num = (p.de_mode == DeMode::HvOnly) ? -1 : AppConfig::PIN_DE;
        for (int i = 0; i < 24; ++i) {
            panel_config.data_gpio_nums[i] = -1;
        }
        for (int i = 0; i < panel_config.data_width; ++i) {
            panel_config.data_gpio_nums[i] = AppConfig::DATA_PINS[i];
        }
        panel_config.timings.pclk_hz = p.pclk_hz;
        panel_config.timings.h_res = stride_px_;
        panel_config.timings.v_res = AppConfig::V_RES;
        panel_config.timings.hsync_pulse_width = p.hsync_pw;
        panel_config.timings.hsync_back_porch = p.hbp;
        panel_config.timings.hsync_front_porch = p.hfp;
        panel_config.timings.vsync_pulse_width = p.vsync_pw;
        panel_config.timings.vsync_back_porch = p.vbp;
        panel_config.timings.vsync_front_porch = p.vfp;
        panel_config.timings.flags.hsync_idle_low = !p.hsync_pol;
        panel_config.timings.flags.vsync_idle_low = !p.vsync_pol;
        panel_config.timings.flags.de_idle_high = p.de_pol;
        panel_config.timings.flags.pclk_active_neg = p.pclk_pol;

        panel_config.flags.fb_in_psram = (p.fb_location == FbLocation::Psram);
        panel_config.flags.no_fb = (p.num_fbs == 0);
        panel_config.flags.double_fb = (p.num_fbs == 2);
        panel_config.num_fbs = p.num_fbs;
        panel_config.bounce_buffer_size_px = p.bounce_lines * stride_px_;

        if (esp_lcd_new_rgb_panel(&panel_config, &panel_) != ESP_OK) {
            ESP_LOGE(kTag, "Failed to init RGB panel");
            return false;
        }

        esp_lcd_panel_reset(panel_);
        esp_lcd_panel_init(panel_);
        ESP_LOGI(kTag, "RGB panel init OK");
        nv3052c_.apply(p);
        ESP_LOGI(kTag, "NV3052C init sequence applied");
        vTaskDelay(pdMS_TO_TICKS(p.delay_after_init_ms));
        vTaskDelay(pdMS_TO_TICKS(p.delay_before_stream_ms));

        int bk_pin = AppConfig::PIN_BK_LIGHT;
        if (bk_pin >= 0) {
            gpio_config_t cfg = {};
            cfg.pin_bit_mask = 1ULL << bk_pin;
            cfg.mode = GPIO_MODE_OUTPUT;
            gpio_config(&cfg);
            gpio_set_level(static_cast<gpio_num_t>(bk_pin), 1);
        }
        nv3052c_.set_backlight(true);
        return true;
    }

    void deinit() {
        if (panel_) {
            esp_lcd_panel_del(panel_);
            panel_ = nullptr;
        }
        if (fb_raw_) {
            heap_caps_free(fb_raw_);
            fb_raw_ = nullptr;
            fb_aligned_ = nullptr;
        }
    }

    void render(const ParameterSet& p, PatternRenderer& renderer) {
        if (!panel_ || !fb_aligned_) {
            return;
        }
        ESP_LOGI(kTag, "Render: starting pattern render");
        std::string overlay = p.to_string();
        ESP_LOGI(kTag, "Render: drawing pattern to framebuffer");
        renderer.render(fb_aligned_, AppConfig::H_RES, AppConfig::V_RES, stride_px_, p.color_format, p.pattern, p.byte_order, overlay);
        esp_task_wdt_reset();
        ESP_LOGI(kTag, "Render: pattern complete, drawing to panel");
        esp_lcd_panel_draw_bitmap(panel_, 0, 0, AppConfig::H_RES, AppConfig::V_RES, fb_aligned_);
        ESP_LOGI(kTag, "Render: done");
    }

    int stride_px() const {
        return stride_px_;
    }

    void* fb_ptr() const {
        return fb_aligned_;
    }

    void draw_framebuffer() {
        if (!panel_ || !fb_aligned_) {
            ESP_LOGE(kTag, "draw_framebuffer: panel or framebuffer not ready");
            return;
        }
        ESP_LOGI(kTag, "draw_framebuffer: drawing to panel");
        esp_lcd_panel_draw_bitmap(panel_, 0, 0, AppConfig::H_RES, AppConfig::V_RES, fb_aligned_);
        ESP_LOGI(kTag, "draw_framebuffer: done");
    }

private:
    int data_width_for_format(ColorFormat fmt) {
        switch (fmt) {
            case ColorFormat::RGB565: return 16;
            case ColorFormat::RGB666: return 18;
            case ColorFormat::RGB888: return 24;
        }
        return 16;
    }

    int bytes_per_pixel(ColorFormat fmt) {
        switch (fmt) {
            case ColorFormat::RGB565: return 2;
            case ColorFormat::RGB666: return 3;
            case ColorFormat::RGB888: return 3;
        }
        return 2;
    }

    int alignment_bytes(AlignmentMode mode) {
        switch (mode) {
            case AlignmentMode::Align4: return 4;
            case AlignmentMode::Align8: return 8;
            case AlignmentMode::Align16: return 16;
            case AlignmentMode::Align32: return 32;
            case AlignmentMode::Misaligned: return 4;
        }
        return 4;
    }

    void allocate_framebuffer(size_t size, AlignmentMode align, FbLocation loc) {
        size_t alignment = alignment_bytes(align);
        size_t raw_size = size + alignment + 4;

        auto try_allocate = [&](uint32_t caps) -> bool {
            fb_raw_ = static_cast<uint8_t*>(heap_caps_malloc(raw_size, caps));
            return fb_raw_ != nullptr;
        };

        if (loc == FbLocation::Psram) {
            if (!try_allocate(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)) {
                ESP_LOGW(kTag, "PSRAM alloc failed (%u bytes), falling back to generic 8-bit heap", static_cast<unsigned>(raw_size));
                try_allocate(MALLOC_CAP_8BIT);
            }
        } else {
            if (!try_allocate(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)) {
                ESP_LOGW(kTag, "Internal alloc failed (%u bytes), falling back to generic 8-bit heap", static_cast<unsigned>(raw_size));
                try_allocate(MALLOC_CAP_8BIT);
            }
        }

        if (!fb_raw_) {
            ESP_LOGE(kTag, "Failed to allocate framebuffer (%u bytes)", static_cast<unsigned>(raw_size));
            ESP_LOGE(kTag, "Largest free block SPIRAM=%u INTERNAL=%u 8BIT=%u",
                     static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)),
                     static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                     static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
            return;
        }
        uintptr_t base = reinterpret_cast<uintptr_t>(fb_raw_);
        uintptr_t aligned = (base + (alignment - 1)) & ~(alignment - 1);
        if (align == AlignmentMode::Misaligned) {
            aligned += 1;
        }
        fb_aligned_ = reinterpret_cast<uint8_t*>(aligned);
        std::memset(fb_aligned_, 0, size);
    }

    esp_lcd_panel_handle_t panel_ = nullptr;
    uint8_t* fb_raw_ = nullptr;
    uint8_t* fb_aligned_ = nullptr;
    int stride_px_ = AppConfig::H_RES;
    Nv3052cDriver nv3052c_;
};

int64_t now_ms() {
    return esp_timer_get_time() / 1000;
}

class ConfigWatchdog {
public:
    void start(int64_t now, int timeout_ms) {
        start_ms_ = now;
        timeout_ms_ = timeout_ms;
    }

    bool expired(int64_t now) const {
        return timeout_ms_ > 0 && (now - start_ms_) >= timeout_ms_;
    }

private:
    int64_t start_ms_ = 0;
    int timeout_ms_ = 0;
};

class App {
public:
    void run() {
        init();
        loop();
    }

private:
    void init() {
        ESP_LOGI(kTag, "TFT experimenter starting");
        esp_task_wdt_config_t wdt_cfg = {};
        wdt_cfg.timeout_ms = 12000;
        wdt_cfg.idle_core_mask = 0;
        wdt_cfg.trigger_panic = true;
        esp_task_wdt_init(&wdt_cfg);
        esp_task_wdt_add(nullptr);

        buttons_.init(AppConfig::PIN_BTN_UP, AppConfig::PIN_BTN_DOWN);
        signature_.init(AppConfig::PIN_DE_MONITOR);

        apply_current();
    }

    void loop() {
        while (true) {
            esp_task_wdt_reset();

            if (buttons_.up_pressed()) {
                if (sweep_.advance()) {
                    apply_current();
                }
                manual_hold_until_ms_ = now_ms() + AppConfig::MANUAL_HOLD_MS;
            } else if (buttons_.down_pressed()) {
                if (sweep_.retreat()) {
                    apply_current();
                }
                manual_hold_until_ms_ = now_ms() + AppConfig::MANUAL_HOLD_MS;
            }

            const ParameterSet& p = sweep_.current();
            ESP_LOGI(kTag, "Loop: about to render");
            display_.render(p, renderer_);
            ESP_LOGI(kTag, "Loop: render complete");
            signature_.on_frame(renderer_.last_non_black(), renderer_.last_pattern_signature());

            if (signature_.is_valid()) {
                sweep_.record_valid();
                ESP_LOGI(kTag, "Valid output signature detected; terminating sweep");
                hold_configuration(p);
            }

            int64_t now = now_ms();
            bool auto_enabled = now >= manual_hold_until_ms_;
            bool timed_out = config_watchdog_.expired(now);
            if (auto_enabled && timed_out) {
                if (sweep_.advance()) {
                    apply_current();
                } else {
                    ESP_LOGI(kTag, "Sweep complete; holding last configuration");
                    hold_configuration(p);
                }
            }

            vTaskDelay(pdMS_TO_TICKS(50));
        }
    }

    void apply_current() {
        const ParameterSet& p = sweep_.current();
        ESP_LOGI(kTag, "Applying parameter set\n%s", p.to_string().c_str());
        printf("\n=== TFT PARAMETER SET ===\n%s\n", p.to_string().c_str());
        if (!display_.init(p)) {
            ESP_LOGE(kTag, "Display init failed for current parameters");
        } else {
            ESP_LOGI(kTag, "Display init SUCCESS - entering event loop");
        }
        signature_.reset();
        config_watchdog_.start(now_ms(), AppConfig::CONFIG_EVAL_MS);
    }

    void hold_configuration(const ParameterSet& p) {
        while (true) {
            esp_task_wdt_reset();
            display_.render(p, renderer_);
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }

    ButtonHandler buttons_{};
    ParameterSweep sweep_{};
    PatternRenderer renderer_{};
    SignatureDetector signature_{};
    DisplayDriver display_{};
    ConfigWatchdog config_watchdog_{};
    int64_t manual_hold_until_ms_ = 0;
};

} // namespace

extern "C" void app_main() {
    if (ENABLE_SIMPLE_TEST_MODE) {
        // Simple test: fill screen with solid colors and verify display works
        ESP_LOGI(kTag, "=== SIMPLE TEST MODE ===");
        
        ParameterSet p;
        p.color_format = ColorFormat::RGB565;
        p.fb_location = FbLocation::Psram;
        p.num_fbs = 1;
        
        DisplayDriver display;
        if (!display.init(p)) {
            ESP_LOGE(kTag, "Display init failed in test mode");
            return;
        }
        
        ESP_LOGI(kTag, "Display init OK, filling framebuffer with solid color");
        esp_task_wdt_config_t wdt_cfg = {};
        esp_task_wdt_init(&wdt_cfg);
        esp_task_wdt_add(nullptr);
        
        // Fill framebuffer with test pattern: alternating red/green/blue
        uint16_t* fb = (uint16_t*)display.fb_ptr();
        if (fb) {
            ESP_LOGI(kTag, "Filling framebuffer with RED");
            uint16_t red_565 = (31 << 11) | (0 << 5) | 0;  // R: max, G: 0, B: 0
            for (int i = 0; i < 720 * 720 / 3; i++) fb[i] = red_565;
            
            ESP_LOGI(kTag, "Filling with GREEN");
            uint16_t green_565 = (0 << 11) | (63 << 5) | 0;  // R: 0, G: max, B: 0
            for (int i = 720 * 720 / 3; i < 2 * 720 * 720 / 3; i++) fb[i] = green_565;
            
            ESP_LOGI(kTag, "Filling with BLUE");
            uint16_t blue_565 = (0 << 11) | (0 << 5) | 31;  // R: 0, G: 0, B: max
            for (int i = 2 * 720 * 720 / 3; i < 720 * 720; i++) fb[i] = blue_565;
            
            ESP_LOGI(kTag, "Drawing framebuffer to panel");
            display.draw_framebuffer();
            ESP_LOGI(kTag, "TEST: Screen should show 3 color bands (R/G/B)");
        } else {
            ESP_LOGE(kTag, "Failed to get framebuffer pointer");
        }
        
        // Loop forever
        while (true) {
            esp_task_wdt_reset();
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
    
    App app;
    app.run();
}
