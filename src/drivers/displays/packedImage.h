#ifndef PACKED_IMAGE_H
#define PACKED_IMAGE_H

#include <stdint.h>

// Losslessly packed RGB565 image, produced by pack_screen_images.py.
//
// Every row is run-length encoded on its own, so any row can be drawn without
// unpacking the ones above it, and only one row is ever held in RAM. A row is a
// sequence of chunks, pixels being little-endian RGB565:
//   0x00..0x7F, then n+1 pixels  -> copy those pixels
//   0x80..0xFF, then one pixel   -> repeat it (n - 0x80 + 2) times
struct PackedImage {
    uint16_t width;
    uint16_t height;
    const uint16_t* rows; // offset of each row in data
    const uint8_t* data;
};

#define PACKED_IMAGE_MAX_WIDTH 320

inline void unpackImageRow(const PackedImage& img, uint16_t row, uint16_t* out)
{
    const uint8_t* p = img.data + img.rows[row];
    uint16_t* const end = out + img.width;
    while (out < end) {
        const uint8_t control = *p++;
        if (control & 0x80) {
            const uint16_t pixel = p[0] | (p[1] << 8);
            p += 2;
            for (uint8_t n = control - 0x80 + 2; n && out < end; n--) *out++ = pixel;
        } else {
            for (uint8_t n = control + 1; n && out < end; n--, p += 2) *out++ = p[0] | (p[1] << 8);
        }
    }
}

// Shared by every draw. Static, not on the stack: the screen task's is small.
// Screens are only ever drawn from one task.
inline uint16_t* packedImageLine()
{
    static uint16_t line[PACKED_IMAGE_MAX_WIDTH];
    return line;
}

// Same result as gfx.pushImage(x, y, img.width, rows, pixels). gfx is a TFT_eSPI
// or a TFT_eSprite; both clip each row to their own bounds.
template <typename Gfx>
void drawPackedImage(Gfx& gfx, int32_t x, int32_t y, const PackedImage& img, uint16_t rows)
{
    uint16_t* const line = packedImageLine();
    if (img.width > PACKED_IMAGE_MAX_WIDTH) return;
    if (rows > img.height) rows = img.height;
    for (uint16_t row = 0; row < rows; row++) {
        const int32_t top = y + row;
        if (top < 0) continue;
        if (top >= gfx.height()) break;
        unpackImageRow(img, row, line);
        gfx.pushImage(x, top, img.width, 1, line);
    }
}

template <typename Gfx>
void drawPackedImage(Gfx& gfx, int32_t x, int32_t y, const PackedImage& img)
{
    drawPackedImage(gfx, x, y, img, img.height);
}

#endif // PACKED_IMAGE_H
