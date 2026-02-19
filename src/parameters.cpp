#include "parameters.hpp"

#include <cstdio>

std::string ParameterSet::toString(size_t index, size_t total) const {
    char buf[512];
    snprintf(buf, sizeof(buf),
             "IDX %04u/%04u PCLK %.1fMHz H(%d/%d/%d) V(%d/%d/%d) FMT %s BO %s RGB %s PAT %s FB %d %s",
             static_cast<unsigned>(index + 1),
             static_cast<unsigned>(total),
             static_cast<double>(pclk_hz) / 1000000.0,
             timing.hsync_pulse_width,
             timing.hsync_back_porch,
             timing.hsync_front_porch,
             timing.vsync_pulse_width,
             timing.vsync_back_porch,
             timing.vsync_front_porch,
             colorFormatName(color_format),
             byteOrderName(byte_order),
             rgbOrderName(rgb_order),
             patternName(pattern),
             num_framebuffers,
             framebuffer_location == FramebufferLocation::Psram ? "PSRAM" : "SRAM");
    return std::string(buf);
}

std::string ParameterSet::toUartString(size_t index, size_t total) const {
    char buf[1024];
    snprintf(buf, sizeof(buf),
             "IDX=%04u/%04u PCLK=%d HSW=%d HBP=%d HFP=%d VSW=%d VBP=%d VFP=%d FMT=%s BO=%s RGB=%s PITCH=%d ALIGN=%s BB=%d GAMMA=%d BR=%u BL=%u NVFMT=%s INV=%d MADCTL=%d DMA=%d MAXDMA=%d FB=%d FBLOC=%s PAT=%s SCAN=%d RST=%d DRST=%d DINIT=%d DSTR=%d DE=%d HV=%d",
             static_cast<unsigned>(index + 1),
             static_cast<unsigned>(total),
             pclk_hz,
             timing.hsync_pulse_width,
             timing.hsync_back_porch,
             timing.hsync_front_porch,
             timing.vsync_pulse_width,
             timing.vsync_back_porch,
             timing.vsync_front_porch,
             colorFormatName(color_format),
             byteOrderName(byte_order),
             rgbOrderName(rgb_order),
             pitch_bytes,
             alignmentName(start_alignment),
             bounce_buffer_lines,
             gamma_curve,
             brightness,
             backlight_value,
             colorFormatName(nv3052c_rgb_mode),
             static_cast<int>(inversion),
             static_cast<int>(madctl),
             dma_burst_bytes,
             dma_max_transfer,
             num_framebuffers,
             framebuffer_location == FramebufferLocation::Psram ? "PSRAM" : "SRAM",
             patternName(pattern),
             static_cast<int>(scan_direction),
             reset_pulse_ms,
             delay_after_reset_ms,
             delay_after_init_ms,
             delay_before_stream_ms,
             enable_de_mode ? 1 : 0,
             enable_hv_mode ? 1 : 0);
    return std::string(buf);
}

const char *ParameterSet::colorFormatName(ColorFormat fmt) {
    switch (fmt) {
        case ColorFormat::Rgb565: return "RGB565";
        case ColorFormat::Rgb666Packed: return "RGB666";
        case ColorFormat::Rgb888: return "RGB888";
    }
    return "UNKNOWN";
}

const char *ParameterSet::byteOrderName(ByteOrder bo) {
    return bo == ByteOrder::Swap ? "SWAP" : "NORMAL";
}

const char *ParameterSet::alignmentName(AlignmentMode mode) {
    switch (mode) {
        case AlignmentMode::Align4: return "A4";
        case AlignmentMode::Align8: return "A8";
        case AlignmentMode::Align16: return "A16";
        case AlignmentMode::Align32: return "A32";
        case AlignmentMode::Misaligned: return "MIS";
    }
    return "A4";
}

const char *ParameterSet::patternName(PatternType p) {
    switch (p) {
        case PatternType::Solid: return "SOLID";
        case PatternType::Gradient: return "GRAD";
        case PatternType::Checkerboard: return "CHECK";
        case PatternType::Bars: return "BARS";
        case PatternType::WalkingBit: return "WALK";
        case PatternType::Diagonal: return "DIAG";
    }
    return "UNKNOWN";
}

const char *ParameterSet::rgbOrderName(RgbOrder order) {
    return order == RgbOrder::BGR ? "BGR" : "RGB";
}
