#pragma once

#include <cstdint>
#include "parameters.hpp"

class PatternRenderer {
public:
    void render(uint8_t *buffer, int width, int height, int stride, const ParameterSet &params, size_t index, size_t total);

private:
    void renderSolid(uint8_t *buffer, int width, int height, int stride, size_t index);
    void renderGradient(uint8_t *buffer, int width, int height, int stride);
    void renderCheckerboard(uint8_t *buffer, int width, int height, int stride);
    void renderBars(uint8_t *buffer, int width, int height, int stride);
    void renderWalkingBit(uint8_t *buffer, int width, int height, int stride);
    void renderDiagonal(uint8_t *buffer, int width, int height, int stride);

    void drawFiducials(uint8_t *buffer, int width, int height, int stride);
    void drawAlignmentGrid(uint8_t *buffer, int width, int height, int stride);
    void drawSquare(uint8_t *buffer, int stride, int x, int y, int size, uint16_t color);
    void drawCross(uint8_t *buffer, int stride, int cx, int cy, int size, uint16_t color);
    void drawLine(uint8_t *buffer, int stride, int x1, int y1, int x2, int y2, uint16_t color);
    void drawCenterCrosshair(uint8_t *buffer, int width, int height, int stride);
    void drawCircleMask(uint8_t *buffer, int width, int height, int stride);
    uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b);
    void applyPixelAdjustments(uint8_t *buffer, int width, int height, int stride, const ParameterSet &params);
};
