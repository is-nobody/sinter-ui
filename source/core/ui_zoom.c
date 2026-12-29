// source/core/ui_zoom.c
// Page zoom for the Sinter UI library: scales every metric and font size together
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_internal.h"
#include "ui_core.h"

// zoom factor read by UI_ZPX / UI_ZFS in ui_theme.h (1.0 = 100%)
float ui_zoom_scale = 1.0f;

// sets the zoom in percent: 25 to 250 is applied, anything else (including NaN) resets to 100
void ui_zoom_set_percent(UiContext* ctx, double percent) {
    if (!(percent >= 25.0 && percent <= 250.0)) percent = 100.0;
    float next = (float)(percent / 100.0);
    if (next == ui_zoom_scale) return;                  // already at this zoom

    ui_zoom_scale = next;
    if (!ctx) return;
    ctx->descr_hash_valid = false;                      // force a fresh tree build and relayout
    ctx->full_repaint     = true;                       // every pixel changes with the scale
    ctx->redraw_needed    = true;
    if (ctx->window) rebuild_and_draw(ctx);             // repaint now when a window is open
}
