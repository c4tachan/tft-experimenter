#pragma once

#include <cstdint>
#include <initializer_list>

class TextRenderer {
public:
    void drawText(uint8_t *buffer, int width, int height, int stride, int x, int y, const char *text, uint16_t color);

private:
    void drawChar(uint8_t *buffer, int width, int height, int stride, int x, int y, char c, uint16_t color);
    bool glyphFor(char c, uint8_t out[5]);
    bool setGlyph(uint8_t out[5], std::initializer_list<uint8_t> data);
};
