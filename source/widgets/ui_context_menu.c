// source/widgets/ui_context_menu.c
// Context menu lifecycle, rendering and input for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_menu.h"
#include "ui_widgets.h"
#include "ui_core.h"
#include "ui_render.h"
#include "ui_window.h"
#include "ui_text.h"
#include <stdlib.h>
#include <string.h>

// resolves the visible top-left of the current menu, clamped to the window
static void cm_panel_rect(UiContext* ctx, UiContextMenu* cm,
                          int* out_x, int* out_y, int* out_w, int* out_h) {
    int w;
    int h = menu_measure_panel(ctx, cm->items, cm->item_count, &w);
    int x = cm->px;
    int y = cm->py;
    if (x + w > ctx->win_w - 4) x = ctx->win_w - 4 - w;
    if (y + h > ctx->win_h - 4) y = ctx->win_h - 4 - h;
    if (x < 4) x = 4;
    if (y < 4) y = 4;
    *out_x = x; *out_y = y; *out_w = w; *out_h = h;
}

// grows a rect to also cover the submenu anchored to item idx, recursing down the open chain
static void cm_union_submenu(UiContext* ctx, UiMenuPath* path, int depth,
                              UiMenuItem* items, int count,
                              int px, int py, int pw, int* x0, int* y0, int* x1, int* y1) {
    int idx = (depth < path->len) ? path->idx[depth] : -1;
    if (depth >= 8 || idx < 0 || idx >= count || !items[idx].submenu) return;

    int sx, sy, sw;
    int sh = menu_measure_submenu(ctx, items, idx, px, py, pw, &sx, &sy, &sw);
    if (sx < *x0) *x0 = sx;                                // fold the submenu rect in
    if (sy < *y0) *y0 = sy;
    if (sx + sw > *x1) *x1 = sx + sw;
    if (sy + sh > *y1) *y1 = sy + sh;

    cm_union_submenu(ctx, path, depth + 1, items[idx].submenu, items[idx].submenu_count,
                     sx, sy, sw, x0, y0, x1, y1);
}

// rect covered by the open context menu and its submenu chain; false when closed
bool ui_context_menu_rect(UiContext* ctx, int* out_x, int* out_y, int* out_w, int* out_h) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return false;                        // nothing on screen

    int px, py, pw, ph;
    cm_panel_rect(ctx, cm, &px, &py, &pw, &ph);
    int x0 = px, y0 = py, x1 = px + pw, y1 = py + ph;     // panel footprint
    cm_union_submenu(ctx, &cm->path, 0, cm->items, cm->item_count,
                     px, py, pw, &x0, &y0, &x1, &y1);      // plus open submenus

    *out_x = x0; *out_y = y0; *out_w = x1 - x0; *out_h = y1 - y0;
    return true;
}

// damages the whole open context menu footprint: the panel plus submenu chain
static void cm_overlay(UiContext* ctx) {
    int x, y, w, h;
    if (ui_context_menu_rect(ctx, &x, &y, &w, &h))
        ui_overlay_damage_add(ctx, x, y, w, h);
}

// opens a context menu from a descriptor at (px, py)
void ui_context_menu_set(UiContext* ctx, Value items_descr, int px, int py) {
    ui_context_menu_close(ctx);                              // drop any existing menu
    if (!IS_TABLE(items_descr)) return;
    if (ctx->dialog.active) return;                          // never over a modal

    Table* t = AS_TABLE(items_descr);
    int n = t->array_part ? t->array_count : 0;
    if (n <= 0) return;

    UiContextMenu* cm = &ctx->context_menu;
    cm->items = (UiMenuItem*)calloc((size_t)n, sizeof(UiMenuItem));
    if (!cm->items) return;
    cm->item_cap = n;

    for (int i = 0; i < n; i++) {
        Value child = t->array_part[i];
        if (IS_NONE(child)) break;
        if (menu_item_parse(ctx, child, &cm->items[cm->item_count]))
            cm->item_count++;
    }
    if (cm->item_count == 0) {
        free(cm->items);
        cm->items = NULL;
        cm->item_cap = 0;
        return;
    }

    cm->active     = true;
    cm->px         = px;
    cm->py         = py;
    cm->hover_idx  = -1;
    menu_path_reset(&cm->path, 0);
    memset(cm->hover_fade, 0, sizeof(cm->hover_fade));   // fades start at rest
    cm->anim_t     = 0.0;
    cm->open_started_at = sinter_ui_monotonic_seconds();

    if (ctx->tooltip_shown_id) ui_tooltip_hide(ctx);        // menus sit above tooltips

    if (ui_menubar_has_open(ctx)) ui_menubar_handle_escape(ctx);  // exclusive with menubar

    ctx->redraw_needed = true;
    cm_overlay(ctx);                                        // panel + submenus repaint
}

// closes any open context menu
void ui_context_menu_close(UiContext* ctx) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return;
    cm_overlay(ctx);                                        // damage before items go away
    menu_items_free(cm->items, cm->item_count);
    cm->items = NULL;
    cm->item_count = 0;
    cm->item_cap = 0;
    cm->active = false;
    cm->hover_idx = -1;
    menu_path_reset(&cm->path, 0);
    ctx->redraw_needed = true;
}

// releases every allocation and zeroes the menu (shutdown path)
void ui_context_menu_free(UiContext* ctx) {
    menu_items_free(ctx->context_menu.items, ctx->context_menu.item_count);
    memset(&ctx->context_menu, 0, sizeof(UiContextMenu));
    menu_path_reset(&ctx->context_menu.path, 0);
}

// true when a context menu is currently on screen
bool ui_context_menu_has_open(UiContext* ctx) {
    return ctx->context_menu.active;
}

// paints the context menu and its open submenu chain
void ui_context_menu_render(UiContext* ctx) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return;

    int px, py, pw, ph;
    cm_panel_rect(ctx, cm, &px, &py, &pw, &ph);

    int hover     = menu_find_hover_item(ctx, cm->items, cm->item_count,
                                         px, py, pw, ph, ctx->input.x, ctx->input.y);
    int next_open = (cm->path.len > 0) ? cm->path.idx[0] : -1;

    menu_draw_dropdown_panel(ctx, cm->items, cm->item_count,
                             px, py, pw, ph, hover, next_open, &cm->hover_fade[0]);

    int last = 0;                                       // deepest panel painted
    if (next_open >= 0 && next_open < cm->item_count &&
        cm->items[next_open].submenu_count > 0)
        last = menu_draw_submenu_chain(ctx, &cm->path, 1, cm->items, next_open,
                                       px, py, pw, ctx->input.x, ctx->input.y,
                                       cm->hover_fade);
    for (int d = last + 1; d < MENU_FADE_DEPTH; d++)    // closed depths snap to rest
        menu_hover_fade_clear(&cm->hover_fade[d]);
}

// true while a row hover fade in the open context menu is still easing
bool ui_context_menu_animating(UiContext* ctx) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return false;
    for (int d = 0; d < MENU_FADE_DEPTH; d++)
        if (menu_hover_fade_busy(&cm->hover_fade[d])) return true;
    return false;
}

// repaints the context menu while its hover fades are moving
void ui_context_menu_tick(UiContext* ctx) {
    if (!ui_context_menu_animating(ctx)) return;
    ctx->redraw_needed = true;
    cm_overlay(ctx);                                    // fades repaint the panel
}

// handles a pointer move while the menu is open; always consumes
void ui_context_menu_handle_mousemove(UiContext* ctx, int x, int y) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return;

    int px, py, pw, ph;
    cm_panel_rect(ctx, cm, &px, &py, &pw, &ph);

    cm->hover_idx = menu_find_hover_item(ctx, cm->items, cm->item_count,
                                         px, py, pw, ph, x, y);
    menu_update_path_recursive(ctx, &cm->path, 0, cm->items, cm->item_count,
                               px, py, pw, ph, x, y);

    // every move repaints: a row's hover fade may change at any depth,
    // and the fades run on their own once started
    ctx->redraw_needed = true;
    cm_overlay(ctx);
}

// handles a pointer press while the menu is open; always consumes
bool ui_context_menu_handle_mousedown(UiContext* ctx, int x, int y) {
    UiContextMenu* cm = &ctx->context_menu;
    if (!cm->active) return false;

    int px, py, pw, ph;
    cm_panel_rect(ctx, cm, &px, &py, &pw, &ph);

    // click inside the top-level panel?
    if (x >= px && x < px + pw && y >= py && y < py + ph) {
        int h = menu_find_hover_item(ctx, cm->items, cm->item_count,
                                     px, py, pw, ph, x, y);
        if (h >= 0) {
            if (cm->items[h].submenu_count > 0) {
                cm->path.idx[0] = h;
                cm->path.len    = 1;
                for (int i = 1; i < 8; i++) cm->path.idx[i] = -1;
            } else {
                menu_fire_item_event(ctx, &cm->items[h]);
                ui_context_menu_close(ctx);
            }
        }
        ctx->redraw_needed = true;
        cm_overlay(ctx);                                    // selection or submenu changed
        return true;
    }

    // click inside an open submenu?
    int r = menu_click_submenu_chain(ctx, &cm->path, 0,
                                     cm->items, cm->item_count,
                                     px, py, pw, x, y);
    if (r >= 0) {
        if (r == 1) ui_context_menu_close(ctx);
        ctx->redraw_needed = true;
        cm_overlay(ctx);                                    // submenu opened or closed
        return true;
    }

    // click outside: dismiss and consume so the click doesn't reach the widget below
    ui_context_menu_close(ctx);
    return true;
}

// host integration: rects of the context menu plus its open submenu chain.
// the first rect is the top-level panel; returns how many were written.
int ui_context_menu_rects(UiContext* ctx, int (*out)[4], int max) {
    UiContextMenu* cm = &ctx->context_menu;
    if (max <= 0 || !cm->active || cm->item_count <= 0) return 0;

    int px, py, pw, ph;
    cm_panel_rect(ctx, cm, &px, &py, &pw, &ph);
    if (pw <= 0 || ph <= 0) return 0;

    int n = 0;
    out[n][0] = px; out[n][1] = py; out[n][2] = pw; out[n][3] = ph;
    n++;

    int next = (cm->path.len > 0) ? cm->path.idx[0] : -1;
    if (next >= 0 && next < cm->item_count && cm->items[next].submenu_count > 0)
        n += menu_collect_chain_rects(ctx, &cm->path, 1, cm->items, next,
                                      px, py, pw, out + n, max - n);
    return n;
}

// handles escape while a menu is open; returns true when consumed
bool ui_context_menu_handle_escape(UiContext* ctx) {
    if (!ctx->context_menu.active) return false;
    ui_context_menu_close(ctx);
    return true;
}