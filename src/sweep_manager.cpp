#include "sweep_manager.hpp"

#include <algorithm>
#include <initializer_list>

#include "config.hpp"

namespace {
template <typename T, typename Setter>
void sweepValues(std::vector<ParameterSet> &out, const ParameterSet &baseline, Setter setter, std::initializer_list<T> values) {
    for (const auto &v : values) {
        ParameterSet s = baseline;
        setter(s, v);
        out.push_back(s);
    }
}
} // namespace

SweepManager::SweepManager() {
    plan_ = buildPlan();
}

const ParameterSet &SweepManager::current() const {
    return plan_[index_];
}

size_t SweepManager::index() const {
    return index_;
}

size_t SweepManager::total() const {
    return plan_.size();
}

void SweepManager::next() {
    if (index_ + 1 < plan_.size()) {
        index_++;
    }
}

void SweepManager::prev() {
    if (index_ > 0) {
        index_--;
    }
}

std::vector<ParameterSet> SweepManager::buildPlan() {
    std::vector<ParameterSet> out;
    ParameterSet baseline = defaultBaseline();
    out.push_back(baseline);

        sweepValues(out, baseline, [](ParameterSet &s, ColorFormat v){ s.color_format = v; },
                {ColorFormat::Rgb565, ColorFormat::Rgb666Packed, ColorFormat::Rgb888});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.pitch_bytes = v; },
                {kDisplayWidth * 2, kDisplayWidth * 2 + 4, kDisplayWidth * 2 + 8, kDisplayWidth * 2 + 16});
        sweepValues(out, baseline, [](ParameterSet &s, ByteOrder v){ s.byte_order = v; },
                {ByteOrder::Normal, ByteOrder::Swap});
        sweepValues(out, baseline, [](ParameterSet &s, AlignmentMode v){ s.start_alignment = v; },
                {AlignmentMode::Align4, AlignmentMode::Align8, AlignmentMode::Align16, AlignmentMode::Align32, AlignmentMode::Misaligned});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.bounce_buffer_lines = v; }, {1,2,4,8,16});

        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.hsync_pulse_width = v; }, {1,2,4,6});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.hsync_back_porch = v; }, {20,44,60});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.hsync_front_porch = v; }, {20,46,60});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.vsync_pulse_width = v; }, {4,16,32});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.vsync_back_porch = v; }, {8,16,32});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.timing.vsync_front_porch = v; }, {10,50,80});

        for (int v : pixelClockSequence(6000000, 20000000)) {
          ParameterSet s = baseline;
          s.pclk_hz = v;
          out.push_back(s);
        }
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.hsync_idle_low = v; }, {true, false});
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.vsync_idle_low = v; }, {true, false});
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.de_idle_high = v; }, {true, false});
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.pclk_active_neg = v; }, {true, false});

        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.gamma_curve = v; }, {0,1,2,3});
        sweepValues(out, baseline, [](ParameterSet &s, uint8_t v){ s.brightness = v; }, {0x20,0x80,0xFF});
        sweepValues(out, baseline, [](ParameterSet &s, uint8_t v){ s.backlight_value = v; }, {0x20,0x80,0xFF});
        sweepValues(out, baseline, [](ParameterSet &s, ColorFormat v){ s.nv3052c_rgb_mode = v; },
                {ColorFormat::Rgb565, ColorFormat::Rgb666Packed});
        sweepValues(out, baseline, [](ParameterSet &s, ScanDirection v){ s.madctl = v; },
                {ScanDirection::Deg0, ScanDirection::Deg90, ScanDirection::Deg180, ScanDirection::Deg270});
        sweepValues(out, baseline, [](ParameterSet &s, InversionMode v){ s.inversion = v; },
                {InversionMode::Off, InversionMode::Column, InversionMode::Row});
        sweepValues(out, baseline, [](ParameterSet &s, RgbOrder v){ s.rgb_order = v; }, {RgbOrder::RGB, RgbOrder::BGR});

        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.dma_burst_bytes = v; }, {16,32,64});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.dma_max_transfer = v; }, {4096,8192,16384,32768});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.num_framebuffers = v; }, {0,1,2});
        sweepValues(out, baseline, [](ParameterSet &s, FramebufferLocation v){ s.framebuffer_location = v; },
                {FramebufferLocation::Internal, FramebufferLocation::Psram});
        sweepValues(out, baseline, [](ParameterSet &s, PatternType v){ s.pattern = v; },
                {PatternType::Solid, PatternType::Gradient, PatternType::Checkerboard, PatternType::Bars, PatternType::WalkingBit, PatternType::Diagonal});
        sweepValues(out, baseline, [](ParameterSet &s, ScanDirection v){ s.scan_direction = v; },
                {ScanDirection::Deg0, ScanDirection::Deg90, ScanDirection::Deg180, ScanDirection::Deg270});

        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.reset_pulse_ms = v; }, {5,10,20,50,100});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.delay_after_reset_ms = v; }, {5,10,20,50,100});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.delay_after_init_ms = v; }, {5,10,20,50,100});
        sweepValues(out, baseline, [](ParameterSet &s, int v){ s.delay_before_stream_ms = v; }, {5,10,20,50,100});
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.enable_de_mode = v; }, {true, false});
        sweepValues(out, baseline, [](ParameterSet &s, bool v){ s.enable_hv_mode = v; }, {true, false});

    for (int hsync : {2,4}) {
        for (int hbp : {30,44}) {
            for (int hfp : {30,46}) {
                ParameterSet s = baseline;
                s.timing.hsync_pulse_width = hsync;
                s.timing.hsync_back_porch = hbp;
                s.timing.hsync_front_porch = hfp;
                out.push_back(s);
            }
        }
    }

    return out;
}

ParameterSet SweepManager::defaultBaseline() {
    ParameterSet p = {};
    p.pitch_bytes = kDisplayWidth * 2;
    p.color_format = ColorFormat::Rgb565;
    p.byte_order = ByteOrder::Normal;
    p.start_alignment = AlignmentMode::Align8;
    p.bounce_buffer_lines = 4;
    p.timing = {2, 44, 46, 16, 16, 50};
    p.pclk_hz = 12 * 1000 * 1000;
    p.hsync_idle_low = true;
    p.vsync_idle_low = true;
    p.de_idle_high = false;
    p.pclk_active_neg = false;
    p.gamma_curve = 0;
    p.brightness = 0x80;
    p.backlight_value = 0xFF;
    p.nv3052c_rgb_mode = ColorFormat::Rgb565;
    p.madctl = ScanDirection::Deg0;
    p.inversion = InversionMode::Off;
    p.rgb_order = RgbOrder::RGB;
    p.dma_burst_bytes = 16;
    p.dma_max_transfer = 8192;
    p.num_framebuffers = 2;
    p.framebuffer_location = FramebufferLocation::Psram;
    p.pattern = PatternType::Checkerboard;
    p.scan_direction = ScanDirection::Deg0;
    p.reset_pulse_ms = 10;
    p.delay_after_reset_ms = 120;
    p.delay_after_init_ms = 120;
    p.delay_before_stream_ms = 10;
    p.enable_de_mode = true;
    p.enable_hv_mode = true;
    return p;
}

std::vector<int> SweepManager::pixelClockSequence(int minHz, int maxHz) {
    std::vector<int> result;
    int low = minHz;
    int high = maxHz;
    for (int i = 0; i < 6; ++i) {
        int mid = (low + high) / 2;
        result.push_back(mid);
        result.push_back(low);
        result.push_back(high);
        low += (mid - low) / 2;
        high -= (high - mid) / 2;
    }
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}
