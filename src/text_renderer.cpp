#include "text_renderer.hpp"

void TextRenderer::drawText(uint8_t *buffer, int width, int height, int stride, int x, int y, const char *text, uint16_t color) {
    int cursor = x;
    for (const char *p = text; *p; ++p) {
        drawChar(buffer, width, height, stride, cursor, y, *p, color);
        cursor += 6;
    }
}

void TextRenderer::drawChar(uint8_t *buffer, int width, int height, int stride, int x, int y, char c, uint16_t color) {
    uint8_t glyph[5] = {0};
    if (!glyphFor(c, glyph)) {
        glyphFor('?', glyph);
    }
    for (int col = 0; col < 5; ++col) {
        uint8_t bits = glyph[col];
        for (int row = 0; row < 7; ++row) {
            if (bits & (1 << row)) {
                int px = x + col;
                int py = y + row;
                if (px >= 0 && py >= 0 && px < width && py < height) {
                    uint16_t *dst = reinterpret_cast<uint16_t *>(buffer + py * stride + px * 2);
                    *dst = color;
                }
            }
        }
    }
}

bool TextRenderer::glyphFor(char c, uint8_t out[5]) {
    switch (c) {
        case '0': return setGlyph(out, {0x3E, 0x45, 0x49, 0x51, 0x3E});
        case '1': return setGlyph(out, {0x00, 0x21, 0x7F, 0x01, 0x00});
        case '2': return setGlyph(out, {0x23, 0x45, 0x49, 0x49, 0x31});
        case '3': return setGlyph(out, {0x22, 0x41, 0x49, 0x49, 0x36});
        case '4': return setGlyph(out, {0x0C, 0x14, 0x24, 0x7F, 0x04});
        case '5': return setGlyph(out, {0x72, 0x51, 0x51, 0x51, 0x4E});
        case '6': return setGlyph(out, {0x3E, 0x49, 0x49, 0x49, 0x26});
        case '7': return setGlyph(out, {0x40, 0x47, 0x48, 0x50, 0x60});
        case '8': return setGlyph(out, {0x36, 0x49, 0x49, 0x49, 0x36});
        case '9': return setGlyph(out, {0x32, 0x49, 0x49, 0x49, 0x3E});
        case 'A': return setGlyph(out, {0x1F, 0x24, 0x44, 0x24, 0x1F});
        case 'B': return setGlyph(out, {0x7F, 0x49, 0x49, 0x49, 0x36});
        case 'C': return setGlyph(out, {0x3E, 0x41, 0x41, 0x41, 0x22});
        case 'D': return setGlyph(out, {0x7F, 0x41, 0x41, 0x22, 0x1C});
        case 'E': return setGlyph(out, {0x7F, 0x49, 0x49, 0x49, 0x41});
        case 'F': return setGlyph(out, {0x7F, 0x48, 0x48, 0x48, 0x40});
        case 'G': return setGlyph(out, {0x3E, 0x41, 0x49, 0x49, 0x2E});
        case 'H': return setGlyph(out, {0x7F, 0x08, 0x08, 0x08, 0x7F});
        case 'I': return setGlyph(out, {0x00, 0x41, 0x7F, 0x41, 0x00});
        case 'J': return setGlyph(out, {0x02, 0x01, 0x41, 0x7E, 0x40});
        case 'K': return setGlyph(out, {0x7F, 0x08, 0x14, 0x22, 0x41});
        case 'L': return setGlyph(out, {0x7F, 0x01, 0x01, 0x01, 0x01});
        case 'M': return setGlyph(out, {0x7F, 0x20, 0x10, 0x20, 0x7F});
        case 'N': return setGlyph(out, {0x7F, 0x20, 0x10, 0x08, 0x7F});
        case 'O': return setGlyph(out, {0x3E, 0x41, 0x41, 0x41, 0x3E});
        case 'P': return setGlyph(out, {0x7F, 0x48, 0x48, 0x48, 0x30});
        case 'Q': return setGlyph(out, {0x3E, 0x41, 0x45, 0x42, 0x3D});
        case 'R': return setGlyph(out, {0x7F, 0x48, 0x4C, 0x4A, 0x31});
        case 'S': return setGlyph(out, {0x32, 0x49, 0x49, 0x49, 0x26});
        case 'T': return setGlyph(out, {0x40, 0x40, 0x7F, 0x40, 0x40});
        case 'U': return setGlyph(out, {0x7E, 0x01, 0x01, 0x01, 0x7E});
        case 'V': return setGlyph(out, {0x7C, 0x02, 0x01, 0x02, 0x7C});
        case 'W': return setGlyph(out, {0x7F, 0x02, 0x04, 0x02, 0x7F});
        case 'X': return setGlyph(out, {0x63, 0x14, 0x08, 0x14, 0x63});
        case 'Y': return setGlyph(out, {0x70, 0x08, 0x07, 0x08, 0x70});
        case 'Z': return setGlyph(out, {0x43, 0x45, 0x49, 0x51, 0x61});
        case '-': return setGlyph(out, {0x08, 0x08, 0x08, 0x08, 0x08});
        case ':': return setGlyph(out, {0x00, 0x36, 0x36, 0x00, 0x00});
        case '.': return setGlyph(out, {0x00, 0x00, 0x01, 0x00, 0x00});
        case '/': return setGlyph(out, {0x02, 0x04, 0x08, 0x10, 0x20});
        case ' ': return setGlyph(out, {0x00, 0x00, 0x00, 0x00, 0x00});
        case '?': return setGlyph(out, {0x20, 0x40, 0x4D, 0x50, 0x20});
        default: return false;
    }
}

bool TextRenderer::setGlyph(uint8_t out[5], std::initializer_list<uint8_t> data) {
    int i = 0;
    for (auto val : data) {
        out[i++] = val;
    }
    return true;
}
