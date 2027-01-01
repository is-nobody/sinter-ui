// source/render/ui_titlebar.c
// Custom titlebar renderer for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_render.h"
#include "ui_text.h"
#include "ui_window.h"
#include "ui_layer.h"
#include <stdlib.h>
#include <string.h>

#ifdef __APPLE__
#include "ui_window_macos.h"          // system traffic-light inset query
#endif

// draws the window title inside [region_left, region_right], truncating with "..." as needed
static int draw_title_fitted(UiContext* ctx, int region_left, int region_right,
                             bool right_align, float baseline, float fs) {
    int tlen = (int)strlen(ctx->title);
    if (tlen == 0 || !ctx->font) return 0;
    int avail = region_right - region_left;
    if (avail <= 0) return 0;

    float full_w = ui_text_measure_cached(ctx, ctx->title, tlen, fs);
    if (full_w <= (float)avail) {                             // whole title fits
        float x = right_align ? (float)region_right - full_w
                              : (float)region_left;
        ui_draw_text_at(ctx, x, baseline, ctx->title, tlen, fs, UI_C_TB_FG);
        return (int)full_w;
    }

    static const char ell[] = "...";
    float ell_w = ui_text_measure_cached(ctx, ell, 3, fs);
    if ((float)avail <= ell_w) return 0;                      // not even "..." fits

    float budget = (float)avail - ell_w;                      // width left for the prefix
    int cut = 0;                                              // byte length of the kept prefix
    float cut_w = 0.0f;
    int i = 0;
    while (i < tlen) {                                        // grow the prefix codepoint by codepoint
        int next = ui_utf8_next(ctx->title, i, tlen);
        float w  = ui_text_measure_cached(ctx, ctx->title, next, fs);
        if (w > budget) break;                                // this codepoint would overflow
        i = next;
        cut = i;
        cut_w = w;
    }
    if (cut <= 0) {                                           // even one glyph doesn't fit: just "..."
        float x = right_align ? (float)region_right - ell_w
                              : (float)region_left;
        ui_draw_text_at(ctx, x, baseline, ell, 3, fs, UI_C_TB_FG);
        return (int)ell_w;
    }

    float total = cut_w + ell_w;                              // prefix + ellipsis
    float x = right_align ? (float)region_right - total
                          : (float)region_left;
    ui_draw_text_at(ctx, x, baseline, ctx->title, cut, fs, UI_C_TB_FG);
    ui_draw_text_at(ctx, x + cut_w, baseline, ell, 3, fs, UI_C_TB_FG);
    return (int)total;
}

// rect of titlebar button id (1 min, 2 max, 3 close); false without custom chrome
bool ui_titlebar_button_rect(UiContext* ctx, int id,
                             int* out_x, int* out_y, int* out_w, int* out_h) {
#ifdef __APPLE__
    (void)ctx; (void)id;                                        // system traffic lights
    (void)out_x; (void)out_y; (void)out_w; (void)out_h;         // replace ours on macos
    return false;
#endif
    if (!ui_titlebar_visible(ctx) || id < 1 || id > 3) return false;   // nothing to hit
    int w = ctx->win_w;
    int h = UI_ZPX(UI_TITLEBAR_H);
    if (w <= 0 || h <= 0) return false;                          // degenerate surface

    // same layout the renderer uses, so damage rects match the drawn buttons
    const int sz  = UI_ZPX(UI_TB_BTN_SZ);
    const int gap = UI_ZPX(UI_TB_BTN_GAP);
    const int pr  = UI_ZPX(UI_TB_BTN_PAD);
    int by  = (h - sz) / 2;
    if (by < UI_ZPX(UI_TB_RESIZE)) by = UI_ZPX(UI_TB_RESIZE);                    // keep clear of the resize strip
    int bx3 = w - pr - sz;
    int bx2 = bx3 - gap - sz;
    int bx1 = bx2 - gap - sz;

    int xs[3] = { bx1, bx2, bx3 };                               // min, max, close
    *out_x = xs[id - 1];
    *out_y = by;
    *out_w = sz;
    *out_h = sz;
    return true;
}

// macos draws the system traffic lights instead of custom buttons, so the
// whole custom-button painting path below is compiled out there
#ifndef __APPLE__

// blends two 0xAARRGGBB colors; t = 0 gives a, t = 1 gives b; result is opaque
static uint32_t tb_mix(uint32_t a, uint32_t b, float t) {
    uint32_t out = 0xFF000000u;
    for (int sh = 0; sh < 24; sh += 8) {
        float ca = (float)((a >> sh) & 0xFF);
        float cb = (float)((b >> sh) & 0xFF);
        out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << sh;
    }
    return out;
}

// press dip, same timing and depth as the menubar label press
#define TB_PRESS_SEC 0.15f                   // press dip in or out, seconds
#define TB_PRESS_DIP 0.10f                   // scale lost at full press

// scratch pixels for a pressed button, grown on demand
static uint32_t* tb_press_px  = NULL;
static int       tb_press_cap = 0;

// paints one button's background and glyph, centred on (cx, cy) in the current target;
// every size goes through UI_ZPX so the glyph scales with the button and the zoom
static void paint_tb_button(UiContext* ctx, int id, int bx, int by, int sz,
                            int cx, int cy, uint32_t fg, uint32_t bg) {
    const int rad = UI_ZPX(6);                       // button corner radius
    if (bg != UI_C_TB_BG)
        ui_painter_fill_round(bx, by, sz, sz, rad, bg);

    const int box = UI_ZPX(9);                       // icon box, 9px at 100% zoom
    const int ox  = cx - box / 2;                    // icon box origin
    const int oy  = cy - box / 2;

    if (id == 1) {                                   // minimize: 10px line, 1px tall
        const int w = UI_ZPX(10);
        ui_painter_fill_rect(cx - w / 2, cy, w, 1, fg);
    } else if (id == 2) {                            // maximize / restore / fullscreen
        // fullscreen and maximize share the same "restore" glyph
        bool maxed = ctx->window &&
                     (ui_window_is_maximized(ctx->window) ||
                      ui_window_is_fullscreen(ctx->window));
        if (!maxed) {
            // 9px outline at 100%, 1px stroke, no aa
            ui_painter_stroke_rect(ox, oy, box, box, fg);
        } else {
            // two overlapping 8px outlines; the rear one is punched out
            // where the front one overlaps so the stroke weight stays 1px
            const int inner = UI_ZPX(8);
            const int rx = ox + UI_ZPX(1), ry = oy;                 // rear
            const int fx = ox - UI_ZPX(1), fy = oy + UI_ZPX(2);     // front
            ui_painter_stroke_rect(rx, ry, inner, inner, fg);
            ui_painter_fill_rect(fx, fy, inner, inner, bg);         // erase front footprint
            ui_painter_stroke_rect(fx, fy, inner, inner, fg);
        }
    } else {                                         // close: 9px X, no aa at 100%
        blit_close_x_sized(ox, oy, box, fg);
    }
}

// paints a pressed button shrunk about its centre: draw it offscreen, then scale it
static void paint_tb_button_pressed(UiContext* ctx, int id, int bx, int by, int sz,
                                    uint32_t fg, uint32_t bg, float press) {
    size_t need = (size_t)sz * (size_t)sz;
    if ((int)need > tb_press_cap) {
        uint32_t* px = (uint32_t*)realloc(tb_press_px, need * sizeof(uint32_t));
        if (!px) {                                   // oom: draw without the dip
            paint_tb_button(ctx, id, bx, by, sz, bx + sz / 2, by + sz / 2, fg, bg);
            return;
        }
        tb_press_px  = px;
        tb_press_cap = (int)need;
    }

    ui_painter_target_begin(tb_press_px, sz, sz);
    ui_painter_fill_rect(0, 0, sz, sz, UI_C_TB_BG);  // match the titlebar behind the button
    paint_tb_button(ctx, id, 0, 0, sz, sz / 2, sz / 2, fg, bg);
    ui_painter_target_end();

    float s  = 1.0f - TB_PRESS_DIP * press;
    float cx = bx + sz * 0.5f;
    float cy = by + sz * 0.5f;
    ui_layer_draw(tb_press_px, 0, bx, by, sz, sz, (float)UI_ZPX(6), cx, cy, s, 0.0f, 1.0f);
}

#endif  // !__APPLE__ custom-button painting path

// true while a titlebar button's hover fade or press dip is still easing
bool ui_titlebar_animating(UiContext* ctx) {
#ifdef __APPLE__
    (void)ctx;                                                  // no custom buttons on macos
    return false;
#endif
    if (!ui_titlebar_visible(ctx)) return false;
    for (int i = 0; i < 3; i++)
        if (ctx->tb_hover[i].v != ctx->tb_hover[i].to ||
            ctx->tb_press[i].v != ctx->tb_press[i].to) return true;
    return false;
}

// damages the easing buttons so the titlebar keeps moving
void ui_titlebar_tick(UiContext* ctx) {
    if (!ui_titlebar_animating(ctx)) return;
    for (int i = 0; i < 3; i++) {
        if (ctx->tb_hover[i].v == ctx->tb_hover[i].to &&
            ctx->tb_press[i].v == ctx->tb_press[i].to) continue;
        int x, y, w, h;
        if (ui_titlebar_button_rect(ctx, i + 1, &x, &y, &w, &h))
            ui_overlay_damage_add(ctx, x, y, w, h);
    }
    ctx->redraw_needed = true;
}

// The custom titlebar is absent in fullscreen: AppKit hides its traffic lights,
// so the content area must reclaim the entire top strip as well.
bool ui_titlebar_visible(UiContext* ctx) {
    return ctx && ctx->custom_chrome &&
           !(ctx->window && ui_window_is_fullscreen(ctx->window));
}

// paints the custom titlebar across the top of the framebuffer
void ui_render_titlebar(UiContext* ctx) {
    if (!ui_titlebar_visible(ctx)) return;              // disabled or fullscreen

    int w = ctx->win_w;
    int h = UI_ZPX(UI_TITLEBAR_H);
    if (w <= 0 || h <= 0) return;                        // degenerate surface

    ui_painter_fill_rect(0, 0, w, h - 1, UI_C_TB_BG);    // titlebar background
    ui_painter_fill_rect(0, h - 1, w, 1, UI_C_BORDER);   // hairline underneath

#ifndef __APPLE__
    // three floating 28x28 buttons pinned to the right with a small gap
    // (macos: the system traffic lights replace them, see below)
    double now = sinter_ui_monotonic_seconds();          // hover fades run on the wall clock
    const int sz  = UI_ZPX(UI_TB_BTN_SZ);
    const int gap = UI_ZPX(UI_TB_BTN_GAP);
    const int pr  = UI_ZPX(UI_TB_BTN_PAD);
    int by  = (h - sz) / 2;
    if (by < UI_ZPX(UI_TB_RESIZE)) by = UI_ZPX(UI_TB_RESIZE);            // keep buttons clear of the resize strip
    int bx3 = w - pr - sz;
    int bx2 = bx3 - gap - sz;
    int bx1 = bx2 - gap - sz;

    int xs[3] = { bx1, bx2, bx3 };
    for (int i = 0; i < 3; i++) {
        int id = i + 1;                                  // 1 min, 2 max, 3 close
        int bx = xs[i];

        // hover eases in and out; the press dip eases in on press and back on release
        UiTween* ht = &ctx->tb_hover[i];
        ui_tween_step(ht, ctx->tb_hot == id ? 1.0f : 0.0f, MENU_HOVER_SEC, now);
        UiTween* pt = &ctx->tb_press[i];
        ui_tween_step(pt, ctx->tb_active == id ? 1.0f : 0.0f, TB_PRESS_SEC, now);

        uint32_t fg = tb_mix(UI_C_TB_BTN, 0xFFFFFFFFu, ht->v);     // icon brightens
        uint32_t bg = tb_mix(UI_C_TB_BG, UI_C_TB_BTN_HOV, ht->v);  // background fades in
        if (ctx->tb_active == id) {
            bg = UI_C_TB_BTN_ACT;
            fg = 0xFFFFFFFFu;
        }

        if (pt->v > 0.0f) {                              // mid-press or easing out of one
            paint_tb_button_pressed(ctx, id, bx, by, sz, fg, bg, pt->v);
        } else {
            paint_tb_button(ctx, id, bx, by, sz, bx + sz / 2, by + sz / 2, fg, bg);
        }
    }
#endif

    // window title placement
    const int right_pad = 10;                         // gap before the minimize button
    float fs   = UI_ZFS(UI_FS_BODY);
    float base = (h + fs * 0.7f) * 0.5f;              // default: centered in the strip

#ifdef __APPLE__
    // the system traffic lights sit in the top-left corner: start the title
    // right after them (the inset already measures from the window edge) and
    // ride the same line vertically, like a native macos titlebar
    int left_pad = (ctx->window ? ui_window_macos_titlebar_left_inset(ctx->window)
                                : UI_ZPX(14));
    // The title uses the shared 35px strip centerline.  The native traffic
    // lights keep their own AppKit position; the left inset above remains tied
    // to the actual right edge of those three buttons.

    int region_left  = left_pad;
    int region_right = w - right_pad;
    draw_title_fitted(ctx, region_left, region_right, false, base, fs);      // left-aligned
    ctx->title_end_x = 0;                          // no in-window menubar on macos
#else
    int left_pad  = 14;                               // gap from the window edge
    if (ctx->menubar) {
        int region_right = bx1 - right_pad;           // right edge of the title area
        int region_left  = left_pad + ui_menubar_preferred_width(ctx)
                                    + UI_ZPX(UI_MENU_BAR_TITLE_GAP);
        if (region_left > region_right) region_left = region_right;  // squeezed window
        int drawn_w = draw_title_fitted(ctx, region_left, region_right,
                                        true, base, fs);             // right-aligned
        ctx->title_end_x = (drawn_w > 0) ? (region_right - drawn_w - 4)
                                         : region_right;
    } else {
        int region_left  = left_pad;
        int region_right = bx1 - right_pad;
        draw_title_fitted(ctx, region_left, region_right, false, base, fs);  // left-aligned
        ctx->title_end_x = 0;                          // unused without a menubar
    }
#endif
}