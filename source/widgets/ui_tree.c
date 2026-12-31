// source/widgets/ui_tree.c
// Tree widget: descriptor flattening, hit testing, click handling, and rendering
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_widgets.h"
#include "ui_core.h"
#include "ui_table.h"
#include "ui_text.h"
#include "ui_render.h"
#include "ui_layer.h"
#include <string.h>
#include <stdlib.h>
#include <math.h>

// row motion of one wk_tree; every array is indexed like tree_nodes
struct UiTreeMotion {
    UiTween*  hover;    // 0 at rest, 1 while the row is hovered
    UiTween*  press;    // 0 up, 1 while the row is pressed
    UiTween*  turn;     // disclosure: 0 collapsed, 1 expanded
    UiTween*  reveal;   // 0 just revealed by an expansion, 1 settled
    int       cap;      // rows allocated in each array above
    int       key_n;    // rows at the last build, all arrays valid below this
    uint64_t* keys;     // key hash of each row at the last build, in row order
};

static void tree_motion_sync(UiContext* ctx, Widget* w);   // defined with the motion code below

// copies n bytes into the per-frame arena, null-terminated
static Str tree_arena_dup(UiContext* ctx, const char* s, int n) {
    char* p = (char*)ui_arena_alloc(ctx, (size_t)n + 1);
    if (n > 0) memcpy(p, s, (size_t)n);
    p[n] = 0;
    Str r; r.ptr = p; r.len = n;
    return r;
}

// counts the visible rows in a node array, honoring each node's expanded flag
static int tree_count_visible(UiContext* ctx, Table* arr) {
    int n = arr->array_part ? arr->array_count : 0;
    int total = 0;
    for (int i = 0; i < n; i++) {
        Value nv = arr->array_part[i];
        if (!IS_TABLE(nv)) continue;
        Table* nt = AS_TABLE(nv);
        total++;
        if (!ui_table_get_bool_key(nt, ctx->key_cache[UK_EXPANDED], false)) continue;
        Value cv = MAKE_NONE();
        if (!uival_table_get(nt, ctx->key_cache[UK_NODES], &cv)) continue;
        if (IS_TABLE(cv)) total += tree_count_visible(ctx, AS_TABLE(cv));
        uival_value_decref(cv);
    }
    return total;
}

// FNV-1a over the bytes of a key, stable across rebuilds
static uint64_t tree_hash_str(Str s) {
    uint64_t h = 1469598103934665603ull;
    for (int i = 0; i < s.len; i++) {
        h ^= (uint8_t)s.ptr[i];
        h *= 1099511628211ull;
    }
    return h;
}

// walks a node array depth-first, filling w->tree_nodes and only descending
// into nodes whose expanded flag is set; parent is the row index of the node
// that owns this array, -1 for the root
static void tree_fill_nodes(UiContext* ctx, Widget* w, Table* arr,
                            int depth, int* cursor, int parent) {
    int n = arr->array_part ? arr->array_count : 0;
    for (int i = 0; i < n; i++) {
        Value nv = arr->array_part[i];
        if (!IS_TABLE(nv)) continue;
        Table* nt = AS_TABLE(nv);

        StrView lv, kv;
        Str label = {NULL, 0}, key = {NULL, 0};
        if (ui_table_get_str_view(nt, ctx->key_cache[UK_LABEL], &lv))
            label = tree_arena_dup(ctx, lv.ptr, lv.len);
        if (ui_table_get_str_view(nt, ctx->key_cache[UK_KEY], &kv))
            key = tree_arena_dup(ctx, kv.ptr, kv.len);

        bool expanded = ui_table_get_bool_key(nt, ctx->key_cache[UK_EXPANDED], false);

        Value cv = MAKE_NONE();
        Table* ct = NULL;
        bool has_children = false;
        if (uival_table_get(nt, ctx->key_cache[UK_NODES], &cv) && IS_TABLE(cv)) {
            ct = AS_TABLE(cv);
            has_children = (ct->array_part && ct->array_count > 0);
        }

        int self = (*cursor)++;
        TreeNode* node = &w->tree_nodes[self];
        node->label        = label;
        node->key          = key;
        node->depth        = depth;
        node->has_children = has_children;
        node->expanded     = expanded;
        node->parent       = parent;
        node->key_hash     = tree_hash_str(key.len > 0 ? key : label);

        if (expanded && ct)
            tree_fill_nodes(ctx, w, ct, depth + 1, cursor, self);

        uival_value_decref(cv);
    }
}

// flattens a node descriptor array into w->tree_nodes
void tree_build_nodes(UiContext* ctx, Widget* w, Table* arr) {
    int total = tree_count_visible(ctx, arr);
    if (total <= 0) {
        w->tree_nodes = NULL;
        w->tree_node_count = 0;
        tree_motion_sync(ctx, w);
        return;
    }
    w->tree_nodes = (TreeNode*)ui_arena_alloc(ctx, sizeof(TreeNode) * (size_t)total);
    memset(w->tree_nodes, 0, sizeof(TreeNode) * (size_t)total);
    w->tree_node_count = total;
    int cursor = 0;
    tree_fill_nodes(ctx, w, arr, 0, &cursor, -1);
    tree_motion_sync(ctx, w);
}

// row index for a local y offset, or -1 when outside the row range
static int tree_row_at(Widget* w, int local_y) {
    if (local_y < UI_ZPX(UI_TREE_PAD)) return -1;              // above the first row
    int idx = (local_y - UI_ZPX(UI_TREE_PAD)) / UI_ZPX(UI_TREE_ROW_H);
    if (idx < 0 || idx >= w->tree_node_count) return -1;
    return idx;
}

// draws a sharp, pixel-perfect 1px chevron without anti-aliasing
static void tree_draw_disclosure(int x, int y, bool expanded, uint32_t c) {
    if (expanded) { // ▼
        ui_painter_fill_rect(x - 3, y - 1, 1, 1, c);
        ui_painter_fill_rect(x - 2, y,     1, 1, c);
        ui_painter_fill_rect(x - 1, y + 1, 1, 1, c);
        ui_painter_fill_rect(x,     y + 2, 1, 1, c);
        ui_painter_fill_rect(x + 1, y + 1, 1, 1, c);
        ui_painter_fill_rect(x + 2, y,     1, 1, c);
        ui_painter_fill_rect(x + 3, y - 1, 1, 1, c);
    } else {        // ▶
        ui_painter_fill_rect(x - 2, y - 3, 1, 1, c);
        ui_painter_fill_rect(x - 1, y - 2, 1, 1, c);
        ui_painter_fill_rect(x,     y - 1, 1, 1, c);
        ui_painter_fill_rect(x + 1, y,     1, 1, c);
        ui_painter_fill_rect(x,     y + 1, 1, 1, c);
        ui_painter_fill_rect(x - 1, y + 2, 1, 1, c);
        ui_painter_fill_rect(x - 2, y + 3, 1, 1, c);
    }
}

// refreshes the hovered row after content scrolled under a stationary cursor
bool tree_hover_after_scroll(UiContext* ctx, Widget* w, int px, int py,
                             int* out_old, int* out_new) {
    if (!w || w->kind != WK_TREE || w->tree_node_count <= 0) return false;
    if (!w->hovered) return false;                       // hover belongs elsewhere

    // row under the pointer using the current, already-scrolled geometry
    int row = -1;
    if (px >= (int)w->x && px < (int)w->x + (int)w->w) {
        int local_y = py - (int)w->y - UI_ZPX(UI_TREE_PAD);     // skip the inner top pad
        if (local_y >= 0) {
            row = local_y / UI_ZPX(UI_TREE_ROW_H);
            if (row >= w->tree_node_count) row = -1;    // below the last row
        }
    }

    int old = w->hover_row;                              // row the render believes
    if (row == old) return false;                        // nothing to resync

    WidgetState* s = ui_state_get(ctx, w->id);
    s->hover_row = row;                                  // state follows the content
    w->hover_row  = row;                                 // renderer reads this one
    *out_old = old;
    *out_new = row;
    return true;
}

// emits the click, right-click or change event for a press on the tree widget
void tree_handle_press(UiContext* ctx, Widget* w, int button) {
    int ly = ctx->input.y - (int)w->y;
    int row = tree_row_at(w, ly);
    if (row < 0) return;

    TreeNode* n = &w->tree_nodes[row];

    UiEvent ev; memset(&ev, 0, sizeof(ev));
    ev.widget_id = w->id;
    ev.mouse_x = ctx->input.x;
    ev.mouse_y = ctx->input.y;
    strncpy(ev.widget_type, "tree", 15);
    if (n->key.ptr && n->key.len > 0) {
        int copy = n->key.len < 63 ? n->key.len : 63;
        memcpy(ev.key_name, n->key.ptr, (size_t)copy);
        ev.key_name[copy] = 0;
    }

    if (button == 3) {
        ev.kind = EV_RIGHT_CLICK;                        // never toggle on right-click
    } else if (n->has_children) {
        ev.kind       = EV_CHANGE;                       // whole row toggles for parents
        ev.bool_value = !n->expanded;
    } else {
        ev.kind = EV_CLICK;                              // leaves just get selected
    }

    ui_event_push(ctx, &ev);
    ctx->redraw_needed = true;
}

// ---------------------------------------------------------------------------
// row motion

// blends a toward b by t: t 0 gives a, t 1 gives b
static uint32_t tree_mix(uint32_t a, uint32_t b, float t) {
    uint32_t out = 0;
    for (int sh = 0; sh < 32; sh += 8) {
        float ca = (float)((a >> sh) & 0xFF);
        float cb = (float)((b >> sh) & 0xFF);
        out |= (uint32_t)(ca + (cb - ca) * t + 0.5f) << sh;
    }
    return out;
}

// a colour at strength a: a 1 is c in full, a 0 is the panel the rows sit on
static uint32_t tree_fade(uint32_t c, float a) {
    if (a >= 1.0f) return c;
    if (a <= 0.0f) return UI_C_PANEL;
    return tree_mix(UI_C_PANEL, c, a);
}

// sorts key hashes ascending, for the lookups in tree_has_hash
static int tree_cmp_u64(const void* a, const void* b) {
    uint64_t x = *(const uint64_t*)a, y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

// true when h is one of the n sorted hashes
static bool tree_has_hash(const uint64_t* sorted, int n, uint64_t h) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (sorted[mid] == h) return true;
        if (sorted[mid] < h) lo = mid + 1;
        else                 hi = mid - 1;
    }
    return false;
}

// puts one tween at rest on v, with no motion pending
static void tree_tween_settle(UiTween* t, float v) {
    t->v = v;
    t->from = v;
    t->to = v;
    t->t0 = 0.0;
    t->dur = 0.0f;
}

// grows every motion array to hold n rows; new rows start at rest, revealed
static bool tree_motion_grow(UiTreeMotion* m, int n) {
    if (n <= m->cap) return true;
    int cap = n + 16;
    UiTween* a[4];
    for (int k = 0; k < 4; k++) {
        a[k] = (UiTween*)calloc((size_t)cap, sizeof(UiTween));
        if (!a[k]) {
            for (int j = 0; j < k; j++) free(a[j]);
            return false;
        }
    }
    UiTween* old[4] = { m->hover, m->press, m->turn, m->reveal };
    for (int k = 0; k < 4; k++) {
        if (m->cap > 0) memcpy(a[k], old[k], sizeof(UiTween) * (size_t)m->cap);
        free(old[k]);
    }
    m->hover  = a[0];
    m->press  = a[1];
    m->turn   = a[2];
    m->reveal = a[3];
    for (int i = m->cap; i < cap; i++) tree_tween_settle(&m->reveal[i], 1.0f);
    m->cap = cap;
    return true;
}

// reconciles the motion with a fresh build: rows that an expansion just made
// visible start their reveal, and rows past the new count go to rest
static void tree_motion_sync(UiContext* ctx, Widget* w) {
    int n = w->tree_node_count;
    WidgetState* s = ui_state_get(ctx, w->id);
    UiTreeMotion* m = s->tree_motion;
    if (!m) {
        if (n <= 0) return;                                  // nothing to move yet
        m = (UiTreeMotion*)calloc(1, sizeof(UiTreeMotion));
        if (!m) return;
        s->tree_motion = m;
    }
    if (!tree_motion_grow(m, n)) return;                     // oom: keep the old rows

    int prev_n = m->key_n;
    double now = sinter_ui_monotonic_seconds();

    bool same = (n == prev_n);
    for (int i = 0; same && i < n; i++)
        if (w->tree_nodes[i].key_hash != m->keys[i]) same = false;

    if (!same) {
        uint64_t* sorted = NULL;                             // last build's keys, sorted
        if (prev_n > 0) {
            sorted = (uint64_t*)malloc(sizeof(uint64_t) * (size_t)prev_n);
            if (!sorted) return;
            memcpy(sorted, m->keys, sizeof(uint64_t) * (size_t)prev_n);
            qsort(sorted, (size_t)prev_n, sizeof(uint64_t), tree_cmp_u64);
        }

        int revealed = 0;
        for (int i = 0; i < n; i++) {
            TreeNode* nd = &w->tree_nodes[i];
            if (i >= prev_n)                                 // a row slot the last build lacked
                tree_tween_settle(&m->turn[i], nd->expanded ? 1.0f : 0.0f);

            // a row is revealed when it is new and its parent was already there:
            // that is an expansion of a parent that stayed on screen
            if (tree_has_hash(sorted, prev_n, nd->key_hash)) continue;
            if (nd->parent < 0) continue;                    // root rows never reveal
            if (!tree_has_hash(sorted, prev_n, w->tree_nodes[nd->parent].key_hash)) continue;

            int k = revealed < UI_TREE_REVEAL_MAX_ST ? revealed : UI_TREE_REVEAL_MAX_ST;
            UiTween* r = &m->reveal[i];
            r->v    = 0.0f;
            r->from = 0.0f;
            r->to   = 1.0f;
            r->t0   = now + (double)k * UI_TREE_REVEAL_STAGGER;   // siblings cascade in
            r->dur  = UI_TREE_REVEAL_SEC;
            revealed++;
        }
        free(sorted);
    }

    for (int i = n; i < prev_n; i++) {                       // rows gone: back to rest
        tree_tween_settle(&m->hover[i], 0.0f);
        tree_tween_settle(&m->press[i], 0.0f);
        tree_tween_settle(&m->turn[i],  0.0f);
        tree_tween_settle(&m->reveal[i], 1.0f);
    }

    if (n > 0) {
        uint64_t* keys = (uint64_t*)realloc(m->keys, sizeof(uint64_t) * (size_t)n);
        if (!keys) return;
        for (int i = 0; i < n; i++) keys[i] = w->tree_nodes[i].key_hash;
        m->keys = keys;
    } else {
        free(m->keys);
        m->keys = NULL;
    }
    m->key_n = n;
}

// advances every row's motion; damages the tree while anything moves
void ui_tree_tick(UiContext* ctx, double now) {
    for (int p = 0; p < ctx->pool_used; p++) {
        Widget* w = &ctx->pool[p];
        if (w->kind != WK_TREE || w->tree_node_count <= 0) continue;
        WidgetState* s = ui_state_get(ctx, w->id);
        UiTreeMotion* m = s->tree_motion;
        if (!m) continue;

        int n = m->key_n < w->tree_node_count ? m->key_n : w->tree_node_count;
        int hover_row = w->hovered ? w->hover_row : -1;
        int press_row = w->pressed ? tree_row_at(w, ctx->input.y - (int)floorf(w->y + 0.5f)) : -1;

        bool moved = false;
        for (int i = 0; i < n; i++) {
            moved |= ui_tween_step(&m->hover[i], i == hover_row ? 1.0f : 0.0f,
                                   UI_TREE_FADE_SEC, now);
            moved |= ui_tween_step(&m->press[i], i == press_row ? 1.0f : 0.0f,
                                   UI_TREE_PRESS_SEC, now);
            moved |= ui_tween_step(&m->turn[i], w->tree_nodes[i].expanded ? 1.0f : 0.0f,
                                   UI_TREE_TURN_SEC, now);
            moved |= ui_tween_step(&m->reveal[i], 1.0f, UI_TREE_REVEAL_SEC, now);
        }

        if (moved) {
            int x  = (int)floorf(w->x + 0.5f), y  = (int)floorf(w->y + 0.5f);
            int ww = (int)floorf(w->w + 0.5f), hh = (int)floorf(w->h + 0.5f);
            ui_overlay_damage_add(ctx, x, y, ww, hh);        // rows repaint inside the panel
            ctx->redraw_needed = true;
        }
    }
}

// true while any wk_tree row is still easing
bool ui_tree_animating(UiContext* ctx) {
    for (int i = 0; i < ctx->state.count; i++) {
        UiTreeMotion* m = ctx->state.entries[i].tree_motion;
        if (!m) continue;
        for (int r = 0; r < m->key_n; r++) {
            if (m->hover[r].v   != m->hover[r].to  ||
                m->press[r].v   != m->press[r].to  ||
                m->turn[r].v    != m->turn[r].to   ||
                m->reveal[r].v  != m->reveal[r].to) return true;
        }
    }
    return false;
}

// frees the row motion of a tree's state
void tree_motion_release(WidgetState* s) {
    UiTreeMotion* m = s->tree_motion;
    if (!m) return;
    free(m->hover);
    free(m->press);
    free(m->turn);
    free(m->reveal);
    free(m->keys);
    free(m);
    s->tree_motion = NULL;
}

// ---------------------------------------------------------------------------
// drawing

// draws the entire tree into its own rectangle
void tree_render(UiContext* ctx, Widget* w, int x, int y, int ww, int hh) {
    if (ww <= 0 || hh <= 0) return;

    // panel background with a subtle border
    ui_painter_fill_round(x, y, ww, hh, UI_ZPX(UI_RADIUS), UI_C_PANEL);
    ui_painter_stroke_round(x, y, ww, hh, UI_ZPX(UI_RADIUS), UI_C_BORDER);
    if (w->tree_node_count == 0) return;                            // nothing to draw

    int pad     = UI_ZPX(UI_TREE_PAD);                                       // inner padding of the row area
    int inner_x = x + pad;                                           // left edge of the row area
    int inner_w = ww - pad * 2;                                      // row area width
    int inner_y = y + pad;                                           // top edge of the first row
    int row_h   = UI_ZPX(UI_TREE_ROW_H);
    float slide = (float)UI_ZPX(UI_TREE_REVEAL_SLIDE);

    // a row the motion arrays do not cover rests where it is
    UiTreeMotion* m = ui_state_get(ctx, w->id)->tree_motion;
    int mn = m ? m->key_n : 0;

    // guides pass: draw every indent guide first so row highlights paint over them
    for (int i = 0; i < w->tree_node_count; i++) {
        TreeNode* n = &w->tree_nodes[i];
        float a   = i < mn ? m->reveal[i].v : 1.0f;                  // 1 once settled
        float ryf = (float)(inner_y + i * row_h) + (a - 1.0f) * slide;
        int   ry  = (int)lroundf(ryf);
        uint32_t gc = tree_fade(UI_C_TREE_GUIDE, a);
        for (int d = 0; d < n->depth; d++) {                         // one guide per ancestor depth
            int gx = inner_x + UI_ZPX(UI_TREE_INNER_PAD) + d * w->tree_indent + 4;  // align with chevron center (old place)
            int gy = ry;
            int gh = row_h;
            // first child of a parent: extend the guide up to reach the parent's disclosure
            if (i > 0 && w->tree_nodes[i-1].depth <= d) {
                int gap = 10;
                gy -= (row_h / 2 - gap);
                gh += (row_h / 2 - gap);
            }
            ui_painter_fill_rect(gx, gy, 1, gh, gc);                 // 1px vertical guide
        }
    }

    // highlight + content pass
    for (int i = 0; i < w->tree_node_count; i++) {
        TreeNode* n = &w->tree_nodes[i];
        bool  known = i < mn;
        float a     = known ? m->reveal[i].v : 1.0f;                 // reveal, 1 settled
        float hv    = known ? m->hover[i].v  : 0.0f;                 // hover fade
        float pv    = known ? m->press[i].v  : 0.0f;                 // press dip
        float tv    = known ? m->turn[i].v   : (n->expanded ? 1.0f : 0.0f);  // disclosure turn
        float ryf   = (float)(inner_y + i * row_h) + (a - 1.0f) * slide;
        int   ry    = (int)lroundf(ryf);

        int indent_x = inner_x + UI_ZPX(UI_TREE_INNER_PAD) + n->depth * w->tree_indent;

        bool selected = (w->tree_selected.len > 0) &&
                        (n->key.len == w->tree_selected.len) &&
                        (memcmp(n->key.ptr, w->tree_selected.ptr, (size_t)n->key.len) == 0);

        // rounded selection / hover / press highlight, inset from the row edges;
        // the press dips its scale about the centre, like the menubar chip
        if (selected || hv > 0.0f || pv > 0.0f) {
            uint32_t bg = selected ? UI_C_TREE_SEL_BG                    // selected: persistent highlight
                                   : tree_mix(UI_C_PANEL, UI_C_TREE_HOVER_BG, hv);  // hover: fades in
            if (pv > 0.0f) bg = tree_mix(bg, UI_C_TREE_PRESS_BG, pv);   // press: strongest fill
            bg = tree_fade(bg, a);

            // start past the disclosure slot, so leaves and parents line up
            int hl_x = indent_x + UI_ZPX(UI_TREE_DISC_W) - 2;
            int hl_w = inner_x + inner_w - 2 - hl_x;
            int hl_y = ry + 1;
            int hl_h = row_h - 2;
            float s  = 1.0f - UI_TREE_PRESS_DIP * pv;
            if (hl_w > 0) {
                if (s >= 1.0f)
                    ui_painter_fill_round(hl_x, hl_y, hl_w, hl_h, UI_ZPX(UI_TREE_SEL_RADIUS), bg);
                else
                    ui_layer_draw(NULL, bg, hl_x, hl_y, hl_w, hl_h, UI_ZPX(UI_TREE_SEL_RADIUS),
                                  hl_x + hl_w * 0.5f, hl_y + hl_h * 0.5f, s, 0.0f, 1.0f);
            }
        }

        // disclosure triangle at the row's indent slot; mid-turn the two carets cross-fade
        if (n->has_children) {
            uint32_t cc = tree_fade(UI_C_TREE_CHEVRON, a);
            int cx = indent_x + 4;
            int cy = ry + row_h / 2;
            if (tv <= 0.0f)      tree_draw_disclosure(cx, cy, false, cc);
            else if (tv >= 1.0f) tree_draw_disclosure(cx, cy, true,  cc);
            else {
                tree_draw_disclosure(cx, cy, false, tree_fade(cc, 1.0f - tv));
                tree_draw_disclosure(cx, cy, true,  tree_fade(cc, tv));
            }
        }

        // label starting right of the disclosure slot, reserved on every row so
        // siblings share one text column with or without children
        int text_offset = UI_ZPX(UI_TREE_DISC_W) * 2 - 4;
        float lx   = (float)(indent_x + text_offset);
        float base = ryf + (row_h + UI_ZFS(UI_FS_BODY) * 0.7f) * 0.5f;
        
        if (n->label.ptr && n->label.len > 0 && ctx->font) {
            uint32_t fg = tree_fade(selected ? UI_C_TREE_SEL_FG : UI_C_FG, a);  // brighter text when selected
            int label_max_w = (inner_x + inner_w - 2) - (int)lx;     // available width before the right edge
            
            if (label_max_w > 0) {
                float full_w = ui_text_measure_cached(ctx, n->label.ptr, n->label.len, UI_ZFS(UI_FS_BODY));
                
                if (full_w <= (float)label_max_w + 0.5f) {
                    // whole label fits
                    ui_draw_text_at(ctx, lx, base, n->label.ptr, n->label.len, UI_ZFS(UI_FS_BODY), fg);
                } else {
                    // truncate with "..." like Chrome
                    const char ell[] = "...";
                    float ell_w = ui_text_measure_cached(ctx, ell, 3, UI_ZFS(UI_FS_BODY));
                    
                    if ((float)label_max_w > ell_w) {
                        float budget = (float)label_max_w - ell_w;   // space left for the prefix
                        int cut = 0;                                 // byte length of the kept prefix
                        float cut_w = 0.0f;                          // measured width of that prefix
                        int j = 0;                                   // byte cursor
                        
                        while (j < n->label.len) {                   // grow the prefix one codepoint at a time
                            int next = ui_utf8_next(n->label.ptr, j, n->label.len);
                            float w2 = ui_text_measure_cached(ctx, n->label.ptr, next, UI_ZFS(UI_FS_BODY));
                            if (w2 > budget) break;                  // this codepoint would overflow
                            j = next;
                            cut = j;
                            cut_w = w2;
                        }
                        
                        if (cut > 0) {                               // some prefix survived
                            ui_draw_text_at(ctx, lx, base, n->label.ptr, cut, UI_ZFS(UI_FS_BODY), fg);
                            ui_draw_text_at(ctx, lx + cut_w, base, ell, 3, UI_ZFS(UI_FS_BODY), fg);
                        } else if ((float)label_max_w >= ell_w) {    // first char too wide, but ellipsis fits
                            ui_draw_text_at(ctx, lx, base, ell, 3, UI_ZFS(UI_FS_BODY), fg);
                        }
                    }
                }
            }
        }
    }
}
