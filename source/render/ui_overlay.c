// source/render/ui_overlay.c
// Host overlay window pass for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_internal.h"
#include "ui_widgets.h"
#include "ui_render.h"
#include "ui_window.h"
#include "ui_text.h"
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define UI_OVERLAY_MAX        16     // mirrors the platform backend slot count

// grows the shared scratch pixel buffer to w*h, keeping it across frames
static uint32_t* overlay_scratch(UiContext* ctx, int w, int h) {
    const size_t need = (size_t)w * (size_t)h;
    if ((size_t)ctx->overlay_pixels_cap >= need && ctx->overlay_pixels)
        return ctx->overlay_pixels;
    uint32_t* p = (uint32_t*)realloc(ctx->overlay_pixels, need * sizeof(uint32_t));
    if (!p) return NULL;
    ctx->overlay_pixels = p;
    ctx->overlay_pixels_cap = (int)need;
    return p;
}

// renders one widget into its own per-pixel-alpha buffer and uploads it
static void render_alpha_overlay(UiContext* ctx, Widget* w) {
    if (!ctx->window || !w || !ctx->overlay_render || w->w < 1.0f || w->h < 1.0f) return;

    const int width  = (int)lroundf(w->w);
    const int height = (int)lroundf(w->h);
    const int x = (int)lroundf(w->x);
    const int y = (int)lroundf(w->y);
    if (width <= 0 || height <= 0) return;

    uint32_t* pixels = overlay_scratch(ctx, width, height);
    if (!pixels) return;

    memset(pixels, 0, (size_t)width * (size_t)height * sizeof(uint32_t));
    ui_painter_init_alpha_stride(pixels, width, height, width);
    ui_painter_clear(0x00000000u);

    if (ctx->overlay_render)
        ctx->overlay_render(ctx, w, 0, 0, width, height);

    // restore the painter to the main framebuffer
    ui_painter_init_stride(ctx->pixels, ctx->win_w, ctx->win_h,
                           ui_window_stride(ctx->window));

    // premultiply rgba into the straight-alpha layout the platform expects
    for (int i = 0; i < width * height; i++) {
        const uint32_t px = pixels[i];
        const uint32_t a  = (px >> 24) & 0xFFu;
        const uint32_t r  = ((px >> 16) & 0xFFu) * a;
        const uint32_t g  = ((px >>  8) & 0xFFu) * a;
        const uint32_t b  = ( px        & 0xFFu) * a;
        pixels[i] = (a << 24)
                  | ((((r + 127u) / 255u) & 0xFFu) << 16)
                  | ((((g + 127u) / 255u) & 0xFFu) << 8)
                  |  (((b + 127u) / 255u) & 0xFFu);
    }
    ui_window_set_overlay_alpha_pixels(ctx->window, x, y, width, height,
                                       pixels, width);
}

// syncs every native overlay window with the laid-out widget tree
void ui_overlays_sync(UiContext* ctx) {
    if (!ctx || !ctx->window || !ctx->root) return;

    int rects[UI_OVERLAY_MAX][5];               // x, y, w, h, per_pixel_alpha
    int count = 0;

    // open menubar dropdown / context menu, plus every open submenu of the
    // chain, ride above the child window too (each is its own opaque window)
    int menu_rects[UI_OVERLAY_MAX][4];
    int menu_count = ui_menubar_open_rects(ctx, menu_rects, UI_OVERLAY_MAX);
    menu_count += ui_context_menu_rects(ctx, menu_rects + menu_count,
                                        UI_OVERLAY_MAX - menu_count);
    for (int i = 0; i < menu_count && count < UI_OVERLAY_MAX; i++) {
        rects[count][0] = menu_rects[i][0]; rects[count][1] = menu_rects[i][1];
        rects[count][2] = menu_rects[i][2]; rects[count][3] = menu_rects[i][3];
        rects[count][4] = 0;                    // cropped from the main framebuffer
        count++;
    }

    // widgets flagged as overlays: their own per-pixel-alpha surfaces
    Widget* alpha[UI_OVERLAY_MAX];
    int alpha_count = 0;
    for (int i = 0; i < ctx->pool_used && count < UI_OVERLAY_MAX; i++) {
        Widget* w = &ctx->pool[i];
        if (!w->visible || !w->overlay) continue;
        if (w->w < 1.0f || w->h < 1.0f) continue;
        if (!ctx->overlay_render) continue;      // nobody to paint it
        rects[count][0] = (int)lroundf(w->x);
        rects[count][1] = (int)lroundf(w->y);
        rects[count][2] = (int)lroundf(w->w);
        rects[count][3] = (int)lroundf(w->h);
        rects[count][4] = 1;                    // per-pixel alpha surface
        alpha[alpha_count++] = w;
        count++;
    }

    // flatten into the platform layout: x, y, w, h, alpha per rect
    int flat[UI_OVERLAY_MAX * 5];
    for (int i = 0; i < count; i++)
        for (int j = 0; j < 5; j++)
            flat[i * 5 + j] = rects[i][j];

#if SINTERUI_WITH_3D_API
    ui_window_set_overlay_rects(ctx->window, (const int*)flat, count);
#endif  // SINTERUI_WITH_3D_API

    for (int i = 0; i < alpha_count; i++)
        render_alpha_overlay(ctx, alpha[i]);
}

// releases the shared overlay scratch buffer
void ui_overlays_free(UiContext* ctx) {
    if (!ctx) return;
    free(ctx->overlay_pixels);
    ctx->overlay_pixels = NULL;
    ctx->overlay_pixels_cap = 0;
}