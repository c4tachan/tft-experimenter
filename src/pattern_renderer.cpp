#include "pattern_renderer.hpp"

#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config.hpp"
#include "text_renderer.hpp"

namespace {
TextRenderer gText;
}

void PatternRenderer::render(uint8_t *buffer, int width, int height, int stride, const ParameterSet &params, size_t index, size_t total) {
    switch (params.pattern) {
        case PatternType::Solid:
            renderSolid(buffer, width, height, stride, index);
            break;
        case PatternType::Gradient:
            renderGradient(buffer, width, height, stride);
            break;
        case PatternType::Checkerboard:
            renderCheckerboard(buffer, width, height, stride);
            break;
        case PatternType::Bars:
            renderBars(buffer, width, height, stride);
            break;
        case PatternType::WalkingBit:
            renderWalkingBit(buffer, width, height, stride);
            break;
        case PatternType::Diagonal:
            renderDiagonal(buffer, width, height, stride);
            break;
    }

    drawFiducials(buffer, width, height, stride);
    drawAlignmentGrid(buffer, width, height, stride);
    drawCircleMask(buffer, width, height, stride);
    drawCenterCrosshair(buffer, width, height, stride);
    applyPixelAdjustments(buffer, width, height, stride, params);

    char line1[64];
    char line2[64];
    char line3[64];
    char line4[64];
    char line5[64];
    snprintf(line1, sizeof(line1), "IDX %04u/%04u", static_cast<unsigned>(index + 1), static_cast<unsigned>(total));
    snprintf(line2, sizeof(line2), "PCLK %.1fMHZ", static_cast<double>(params.pclk_hz) / 1000000.0);
    snprintf(line3, sizeof(line3), "H %d/%d/%d V %d/%d/%d", params.timing.hsync_pulse_width, params.timing.hsync_back_porch, params.timing.hsync_front_porch,
             params.timing.vsync_pulse_width, params.timing.vsync_back_porch, params.timing.vsync_front_porch);
    snprintf(line4, sizeof(line4), "FMT %s BO %s", ParameterSet::colorFormatName(params.color_format), ParameterSet::byteOrderName(params.byte_order));
    snprintf(line5, sizeof(line5), "PAT %s FB %d", ParameterSet::patternName(params.pattern), params.num_framebuffers);

    const char *lines[] = {line1, line2, line3, line4, line5};
    constexpr int kLineCount = 5;
    constexpr int kCharAdvancePx = 6;
    constexpr int kLineAdvancePx = 10;
    constexpr int kTextHeightPx = 7;
    constexpr int kPadX = 12;
    constexpr int kPadY = 10;

    int max_line_chars = 0;
    for (const char *text : lines) {
        int len = 0;
        while (text[len] != '\0') {
            ++len;
        }
        if (len > max_line_chars) {
            max_line_chars = len;
        }
    }

    int text_block_w = max_line_chars * kCharAdvancePx;
    int text_block_h = (kLineCount - 1) * kLineAdvancePx + kTextHeightPx;

    int box_x0 = (width - text_block_w) / 2 - kPadX;
    int box_y0 = (height - text_block_h) / 2 - kPadY;
    int box_x1 = box_x0 + text_block_w + (kPadX * 2);
    int box_y1 = box_y0 + text_block_h + (kPadY * 2);

    if (box_x0 < 0) box_x0 = 0;
    if (box_y0 < 0) box_y0 = 0;
    if (box_x1 > width) box_x1 = width;
    if (box_y1 > height) box_y1 = height;

    for (int y = box_y0; y < box_y1; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = box_x0; x < box_x1; ++x) {
            row[x] = 0x0000;
        }
    }

    for (int x = box_x0; x < box_x1; ++x) {
        reinterpret_cast<uint16_t *>(buffer + box_y0 * stride)[x] = 0xFFFF;
        reinterpret_cast<uint16_t *>(buffer + (box_y1 - 1) * stride)[x] = 0xFFFF;
    }
    for (int y = box_y0; y < box_y1; ++y) {
        reinterpret_cast<uint16_t *>(buffer + y * stride)[box_x0] = 0xFFFF;
        reinterpret_cast<uint16_t *>(buffer + y * stride)[box_x1 - 1] = 0xFFFF;
    }

    int text_x = (width - text_block_w) / 2;
    int text_y = (height - text_block_h) / 2;
    for (int i = 0; i < kLineCount; ++i) {
        gText.drawText(buffer, width, height, stride, text_x, text_y + i * kLineAdvancePx, lines[i], 0xFFFF);
    }
}

void PatternRenderer::renderSolid(uint8_t *buffer, int width, int height, int stride, size_t index) {
    uint16_t color = 0xF800;
    switch (index % 6) {
        case 0: color = 0xF800; break;
        case 1: color = 0x07E0; break;
        case 2: color = 0x001F; break;
        case 3: color = 0xFFE0; break;
        case 4: color = 0xF81F; break;
        case 5: color = 0x07FF; break;
    }
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            row[x] = color;
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::renderGradient(uint8_t *buffer, int width, int height, int stride) {
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            uint8_t r = static_cast<uint8_t>((x * 255) / (width - 1));
            uint8_t g = static_cast<uint8_t>((y * 255) / (height - 1));
            uint8_t b = static_cast<uint8_t>(255 - r);
            row[x] = rgb565(r, g, b);
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::renderCheckerboard(uint8_t *buffer, int width, int height, int stride) {
    const int block = 24;
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            bool on = ((x / block) + (y / block)) % 2 == 0;
            row[x] = on ? 0xFFFF : 0x0000;
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::renderBars(uint8_t *buffer, int width, int height, int stride) {
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            int band = (x * 6) / width;
            uint16_t color = 0xFFFF;
            switch (band) {
                case 0: color = 0xF800; break;
                case 1: color = 0x07E0; break;
                case 2: color = 0x001F; break;
                case 3: color = 0xFFE0; break;
                case 4: color = 0xF81F; break;
                case 5: color = 0x07FF; break;
            }
            row[x] = color;
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::renderWalkingBit(uint8_t *buffer, int width, int height, int stride) {
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            uint8_t bit = static_cast<uint8_t>((x / 8) % 6);
            uint16_t color = 0x0000;
            switch (bit) {
                case 0: color = 0x001F; break;
                case 1: color = 0x07E0; break;
                case 2: color = 0xF800; break;
                case 3: color = 0x07FF; break;
                case 4: color = 0xF81F; break;
                case 5: color = 0xFFE0; break;
            }
            row[x] = color;
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::renderDiagonal(uint8_t *buffer, int width, int height, int stride) {
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            int d = (x + y) % 40;
            row[x] = (d < 20) ? 0xFFFF : 0x0000;
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

void PatternRenderer::drawFiducials(uint8_t *buffer, int width, int height, int stride) {
    drawSquare(buffer, stride, 40, 40, 40, 0xF800);
    drawSquare(buffer, stride, width - 80, 40, 40, 0x07E0);
    drawSquare(buffer, stride, 40, height - 80, 40, 0x001F);
    drawSquare(buffer, stride, width - 80, height - 80, 40, 0xFFFF);
    drawCross(buffer, stride, width / 2, height / 2, 20, 0xFFFF);
}

void PatternRenderer::drawSquare(uint8_t *buffer, int stride, int x, int y, int size, uint16_t color) {
    for (int j = 0; j < size; ++j) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + (y + j) * stride);
        for (int i = 0; i < size; ++i) {
            row[x + i] = color;
        }
    }
}

void PatternRenderer::drawCross(uint8_t *buffer, int stride, int cx, int cy, int size, uint16_t color) {
    for (int i = -size; i <= size; ++i) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + (cy + i) * stride);
        row[cx] = color;
    }
    uint16_t *row = reinterpret_cast<uint16_t *>(buffer + cy * stride);
    for (int i = -size; i <= size; ++i) {
        row[cx + i] = color;
    }
}

void PatternRenderer::drawCenterCrosshair(uint8_t *buffer, int width, int height, int stride) {
    const int cx = width / 2;
    const int cy = height / 2;

    const int arm = (width < height ? width : height) / 3;
    const int thickness = 9;
    const uint16_t crosshairColor = 0xFFE0;

    int half_thickness = thickness / 2;

    int y_start = cy - half_thickness;
    int y_end = cy + half_thickness;
    int x_start = cx - arm;
    int x_end = cx + arm;

    if (y_start < 0) y_start = 0;
    if (y_end >= height) y_end = height - 1;
    if (x_start < 0) x_start = 0;
    if (x_end >= width) x_end = width - 1;

    for (int y = y_start; y <= y_end; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = x_start; x <= x_end; ++x) {
            row[x] = crosshairColor;
        }
    }

    int x_v_start = cx - half_thickness;
    int x_v_end = cx + half_thickness;
    int y_v_start = cy - arm;
    int y_v_end = cy + arm;

    if (x_v_start < 0) x_v_start = 0;
    if (x_v_end >= width) x_v_end = width - 1;
    if (y_v_start < 0) y_v_start = 0;
    if (y_v_end >= height) y_v_end = height - 1;

    for (int y = y_v_start; y <= y_v_end; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = x_v_start; x <= x_v_end; ++x) {
            row[x] = crosshairColor;
        }
    }
}

void PatternRenderer::drawLine(uint8_t *buffer, int stride, int x1, int y1, int x2, int y2, uint16_t color) {
    int dx = x2 - x1;
    int dy = y2 - y1;
    int steps = (dx > dy) ? (dx > 0 ? dx : -dx) : (dy > 0 ? dy : -dy);
    if (steps == 0) return;
    
    for (int i = 0; i <= steps; ++i) {
        int x = x1 + (dx * i) / steps;
        int y = y1 + (dy * i) / steps;
        if (x >= 0 && y >= 0) {
            uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
            row[x] = color;
        }
    }
}

void PatternRenderer::drawAlignmentGrid(uint8_t *buffer, int width, int height, int stride) {
    uint16_t gridColor = 0x8410;  // Dark gray
    uint16_t centerColor = 0xFFFF; // White
    
    // Draw grid lines at regular intervals (every 60 pixels)
    const int gridSpacing = 60;
    
    for (int x = gridSpacing; x < width; x += gridSpacing) {
        drawLine(buffer, stride, x, 0, x, height - 1, gridColor);
    }
    
    for (int y = gridSpacing; y < height; y += gridSpacing) {
        drawLine(buffer, stride, 0, y, width - 1, y, gridColor);
    }
    
    // Draw brighter lines at center and halfway points
    int midX = width / 2;
    int midY = height / 2;
    int quarter1X = width / 4;
    int quarter3X = (3 * width) / 4;
    int quarter1Y = height / 4;
    int quarter3Y = (3 * height) / 4;
    
    // Vertical center line
    drawLine(buffer, stride, midX, 0, midX, height - 1, centerColor);
    // Horizontal center line
    drawLine(buffer, stride, 0, midY, width - 1, midY, centerColor);
    
    // Quarter lines (yellow)
    uint16_t quarterColor = 0xFFE0;
    drawLine(buffer, stride, quarter1X, 0, quarter1X, height - 1, quarterColor);
    drawLine(buffer, stride, quarter3X, 0, quarter3X, height - 1, quarterColor);
    drawLine(buffer, stride, 0, quarter1Y, width - 1, quarter1Y, quarterColor);
    drawLine(buffer, stride, 0, quarter3Y, width - 1, quarter3Y, quarterColor);
    
    // Edge measurement ticks (small marks every 40 pixels)
    const int tickSpacing = 40;
    const int tickSize = 8;
    uint16_t tickColor = 0xF800;  // Red
    
    for (int x = tickSpacing; x < width; x += tickSpacing) {
        // Top and bottom edges
        drawLine(buffer, stride, x, 0, x, tickSize, tickColor);
        drawLine(buffer, stride, x, height - 1 - tickSize, x, height - 1, tickColor);
    }
    
    for (int y = tickSpacing; y < height; y += tickSpacing) {
        // Left and right edges
        drawLine(buffer, stride, 0, y, tickSize, y, tickColor);
        drawLine(buffer, stride, width - 1 - tickSize, y, width - 1, y, tickColor);
    }
}

void PatternRenderer::drawCircleMask(uint8_t *buffer, int width, int height, int stride) {
    int cx = width / 2;
    int cy = height / 2;
    int r2 = kDisplayRadius * kDisplayRadius;
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            int dx = x - cx;
            int dy = y - cy;
            if (dx * dx + dy * dy > r2) {
                row[x] = 0x0000;
            }
        }
        if ((y & 0x0F) == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}

uint16_t PatternRenderer::rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return static_cast<uint16_t>(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

void PatternRenderer::applyPixelAdjustments(uint8_t *buffer, int width, int height, int stride, const ParameterSet &params) {
    if (params.byte_order == ByteOrder::Normal && params.rgb_order == RgbOrder::RGB) {
        return;
    }
    for (int y = 0; y < height; ++y) {
        uint16_t *row = reinterpret_cast<uint16_t *>(buffer + y * stride);
        for (int x = 0; x < width; ++x) {
            uint16_t pix = row[x];
            if (params.rgb_order == RgbOrder::BGR) {
                uint16_t r = (pix & 0xF800) >> 11;
                uint16_t g = (pix & 0x07E0);
                uint16_t b = (pix & 0x001F) << 11;
                pix = static_cast<uint16_t>(b | g | r);
            }
            if (params.byte_order == ByteOrder::Swap) {
                pix = static_cast<uint16_t>((pix << 8) | (pix >> 8));
            }
            row[x] = pix;
        }
    }
}
