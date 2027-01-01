// source/core/ui_zoom.c
// Page zoom for the Sinter UI library: scales every metric and font size together
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_internal.h"
#include "ui_core.h"

// zoom factor read by UI_ZPX / UI_ZFS in ui_theme.h (1.0 = 100%)
float ui_zoom_scale = 1.0f;

// composition parts of ui_zoom_scale: the user-facing zoom and the platform
// backing multiplier (device pixels per logical pixel; macos retina = 2.0)
float ui_zoom_user    = 1.0f;
float ui_zoom_backing = 1.0f;

// recomposes ui_zoom_scale from both factors
static void ui_zoom_recompose(void) {
    ui_zoom_scale = ui_zoom_user * ui_zoom_backing;
}

// sets the zoom in percent: 25 to 250 is applied, anything else (including NaN) resets to 100
void ui_zoom_set_percent(UiContext* ctx, double percent) {
    if (!(percent >= 25.0 && percent <= 250.0)) percent = 100.0;
    float next = (float)(percent / 100.0);
    if (next == ui_zoom_user) return;                   // already at this zoom

    ui_zoom_user = next;
    ui_zoom_recompose();                                // ui_zoom_scale = user * backing
    if (!ctx) return;
    ctx->descr_hash_valid = false;                      // force a fresh tree build and relayout
    ctx->full_repaint     = true;                       // every pixel changes with the scale
    ctx->redraw_needed    = true;
    if (ctx->window) rebuild_and_draw(ctx);             // repaint now when a window is open
}

// sets the platform backing (device pixel) multiplier and recomposes the scale.
// the macos backend calls this when a window learns its screen's scale factor;
// every other platform stays at 1.0 and the call is a no-op
void ui_zoom_set_backing(float backing) {
    if (!(backing >= 0.25f && backing <= 8.0f)) backing = 1.0f;  // sanity gate
    if (backing == ui_zoom_backing) return;             // unchanged: nothing to recompose

    ui_zoom_backing = backing;
    ui_zoom_recompose();
}
