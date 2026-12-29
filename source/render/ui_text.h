// source/render/ui_text.h
// Public text-rendering declarations for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifndef UI_TEXT_H
#define UI_TEXT_H
#include <stdint.h>
#include <stddef.h>

// opaque loaded truetype font
typedef struct UiFont UiFont;

// text sizes are quantized to 1/UI_TEXT_SIZE_STEPS of a pixel so that glyph
// cache entries and advance tables are shared between identical sizes. A
// quarter-pixel step (was half a pixel) keeps fractional sizes, such as the
// hover/press animations, close to their true size and advance widths, while
// still bounding the number of cached bitmaps.
#define UI_TEXT_SIZE_STEPS 4.0f

// glyphs are positioned at 1/UI_TEXT_SUBPIXEL_STEPS of a pixel horizontally.
// each glyph is cached once per phase, so spacing follows the true advances
// instead of drifting up to half a pixel per glyph from whole-pixel rounding.
#define UI_TEXT_SUBPIXEL_STEPS 4

// quantizes a pixel size to the shared size key used by the glyph cache
static inline uint16_t ui_text_size_q(float size) {
    return (uint16_t)(size * UI_TEXT_SIZE_STEPS + 0.5f);
}

// decode a ttf from memory
UiFont* ui_font_load_memory(const uint8_t* data, size_t len);

// self-extract and load the builtin sinter font compiled into the binary
UiFont* ui_font_load_embedded(void);

// load the platform's default ui font
UiFont* ui_font_load_system(void);

// release a font and its glyph cache
void ui_font_free(UiFont* f);

// true when the font pointer is usable
int ui_font_has(UiFont* f);

// advance the font's frame counter
void ui_font_tick(UiFont* f);

// advance width in pixels
float ui_text_measure(UiFont* f, const char* s, int len, float size);

// count of utf-8 codepoints in a buffer
int ui_text_codepoints(const char* s, int len);

// rasterize into a framebuffer
float ui_text_draw(UiFont* f, uint32_t* fb, int fbw, int fbh,
                   float x, float baseline, const char* s, int len,
                   float size, uint32_t color);

// set the active scissor for text drawing; pass an empty rect to disable
void ui_text_set_clip(int x0, int y0, int x1, int y1);

// set the row pitch used by ui_text_draw; must match the framebuffer stride
void ui_text_set_stride(int stride);

// count codepoints in a byte range
int ui_utf8_len(const char* s, int byte_len);

// offset of the previous codepoint
int ui_utf8_prev(const char* s, int off);

// offset of the next codepoint
int ui_utf8_next(const char* s, int off, int byte_len);

#endif