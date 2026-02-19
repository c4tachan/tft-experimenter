#pragma once

#include <string>
#include <cstdint>

enum class ColorFormat {
    Rgb565,
    Rgb666Packed,
    Rgb888
};

enum class ByteOrder {
    Normal,
    Swap
};

enum class AlignmentMode {
    Align4,
    Align8,
    Align16,
    Align32,
    Misaligned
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
    Deg0,
    Deg90,
    Deg180,
    Deg270,
    MirrorX,
    MirrorY
};

enum class InversionMode {
    Off,
    Column,
    Row
};

enum class RgbOrder {
    RGB,
    BGR
};

enum class FramebufferLocation {
    Internal,
    Psram
};

struct Timing {
    int hsync_pulse_width;
    int hsync_back_porch;
    int hsync_front_porch;
    int vsync_pulse_width;
    int vsync_back_porch;
    int vsync_front_porch;
};

struct ParameterSet {
    int pitch_bytes;
    ColorFormat color_format;
    ByteOrder byte_order;
    AlignmentMode start_alignment;
    int bounce_buffer_lines;
    Timing timing;
    int pclk_hz;
    bool hsync_idle_low;
    bool vsync_idle_low;
    bool de_idle_high;
    bool pclk_active_neg;
    int gamma_curve;
    uint8_t brightness;
    uint8_t backlight_value;
    ColorFormat nv3052c_rgb_mode;
    ScanDirection madctl;
    InversionMode inversion;
    RgbOrder rgb_order;
    int dma_burst_bytes;
    int dma_max_transfer;
    int num_framebuffers;
    FramebufferLocation framebuffer_location;
    PatternType pattern;
    ScanDirection scan_direction;
    int reset_pulse_ms;
    int delay_after_reset_ms;
    int delay_after_init_ms;
    int delay_before_stream_ms;
    bool enable_de_mode;
    bool enable_hv_mode;

    std::string toString(size_t index, size_t total) const;
    std::string toUartString(size_t index, size_t total) const;

    static const char *colorFormatName(ColorFormat fmt);
    static const char *byteOrderName(ByteOrder bo);
    static const char *alignmentName(AlignmentMode mode);
    static const char *patternName(PatternType p);
    static const char *rgbOrderName(RgbOrder order);
};
