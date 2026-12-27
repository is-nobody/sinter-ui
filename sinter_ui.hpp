// sinter_ui.hpp
// Public C++ API of the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifndef SINTER_UI_HPP
#define SINTER_UI_HPP

#include <vector>
#include "sinter_ui.h"

#include <initializer_list>
#include <type_traits>

namespace sinter {

// widget options, mirroring SinterUIOpts field for field; zero/null = "not set"
class Opts {
public:
    const char* id        = nullptr;  // stable identity, reported back by events
    const char* css_class = nullptr;  // styling tag for hosts
    const char* icon      = nullptr;  // built-in glyph drawn inside the widget
    double      width     = 0.0;      // explicit pixel width, 0 = auto
    double      height    = 0.0;      // explicit pixel height, 0 = auto
    double      size      = 0.0;      // glyph size for Opts::icon, 0 = default
    bool        disabled  = false;    // greyed out, input-ignoring
    bool        checked   = false;    // initial checkbox state

    Opts&       with_id(const char* v) { id = v;        return *this; }  // fluent setter
    Opts&    with_class(const char* v) { css_class = v; return *this; }  // fluent setter
    Opts&      with_icon(const char* v) { icon = v;     return *this; }  // fluent setter
    Opts&         with_width(double v) { width = v;     return *this; }  // fluent setter
    Opts&        with_height(double v) { height = v;    return *this; }  // fluent setter
    Opts&         with_size(double v) { size = v;       return *this; }  // fluent setter
    Opts& with_disabled(bool v = true) { disabled = v;  return *this; }  // fluent setter
    Opts&  with_checked(bool v = true) { checked = v;   return *this; }  // fluent setter

    SinterUIOpts to_c() const {                                           // plain-c view
        SinterUIOpts o;
        o.id = id; o.css_class = css_class; o.size_name = icon;
        o.width = width; o.height = height; o.size = size;
        o.disabled = disabled;
        o.checked = checked;
        return o;
    }
};

// thin, copyable, non-owning handle to a context-owned widget
class Node {
public:
    Node() : node_(nullptr) {}                                    // null handle
    explicit Node(SinterUINode* n) : node_(n) {}                    // wrap raw c handle

    SinterUINode* c_node() const { return node_; }                  // raw handle for c api calls
    explicit operator bool() const { return node_ != nullptr; }   // null check

    friend bool operator==(const Node& a, const Node& b) { return a.node_ == b.node_; }
    friend bool operator!=(const Node& a, const Node& b) { return a.node_ != b.node_; }

private:
    SinterUINode* node_;                                            // non-owning pointer
};

// borrowed view over an event handed to a poll callback; do not store
class Event {
public:
    explicit Event(const SinterUIEvent* ev) : ev_(ev) {}

    const char* type() const { return sinter_ui_event_type(ev_); }                    // "click", "change", ...
    const char* id() const   { return sinter_ui_event_id(ev_); }                      // source widget's Opts::id
    double num(const char* key) const { return sinter_ui_event_num(ev_, key); }       // numeric field
    const char* str(const char* key) const { return sinter_ui_event_str(ev_, key); }  // borrowed pointer

private:
    const SinterUIEvent* ev_;
};

// non-copyable facade over a SinterUIContext; the context stays owned by the caller
class Ui {
public:
    explicit Ui(SinterUIContext* ctx) : ctx_(ctx) {}
    Ui(const Ui&) = delete;
    Ui& operator=(const Ui&) = delete;

    SinterUIContext* ctx() const { return ctx_; }                    // raw context
    bool open(const char* title, int width, int height) {          // opens the native window
        return sinter_ui_open(ctx_, title, width, height);
    }

    // leaf widgets
    Node button(const char* label);                                // push button with text
    Node button(const char* label, Opts opts);
    Node label(const char* text);                                  // body text line
    Node label(const char* text, Opts opts);
    Node heading(const char* text);                                // heading text, larger font
    Node heading(const char* text, Opts opts);
    Node icon(const char* name);                                   // built-in icon glyph
    Node icon(const char* name, Opts opts);                        // opts.size scales it
    Node separator();                                              // horizontal rule
    Node separator(Opts opts);
    Node spacer();                                                 // flexible gap
    Node spacer(Opts opts);                                        // fixed gap via width/height
    Node checkbox(const char* label);                              // checkbox with text
    Node checkbox(const char* label, Opts opts);                   // opts.checked = initial state
    Node input(const char* text);                                  // single-line text input
    Node input(const char* text, Opts opts);
    Node dropdown(const char* selected, std::initializer_list<const char*> items);  // select
    Node dropdown(const char* selected, std::initializer_list<const char*> items, Opts opts);

    // containers
    Node column(std::initializer_list<Node> kids);                 // vertical stack
    Node column(std::initializer_list<Node> kids, Opts opts);
    Node row(std::initializer_list<Node> kids);                    // horizontal row
    Node row(std::initializer_list<Node> kids, Opts opts);
    Node grid(int cols, std::initializer_list<Node> kids);         // row-major, cols columns
    Node grid(int cols, std::initializer_list<Node> kids, Opts opts);

    // commit
    void render(std::initializer_list<Node> roots);                // atomic: commit + drop staged nodes
    void render(Node root);                                        // single-root convenience
    void clear();                                                  // drop tree without rendering

private:
    SinterUIContext* ctx_;                                           // non-owning context pointer
};

// pumps the context once and invokes fn per queued event, in order
template <typename F>
inline void poll_events(SinterUIContext* ctx, F&& fn) {
    using Fn = std::remove_reference_t<F>;                         // strip the reference
    auto thunk = [](const SinterUIEvent* ev, void* ud) {             // c callback trampoline
        Fn& f = *static_cast<Fn*>(ud);
        f(Event(ev));
    };
    Fn* fn_ptr = &fn;                                              // safe for lvalue lambdas
    sinter_ui_poll_events(ctx, static_cast<SinterUIHandler>(thunk), fn_ptr);
}

#if SINTERUI_WITH_3D_API
// aggregated camera / gizmo input for the viewport child window
struct ViewportInput {
    bool viewport_hovered = false;
    bool focused          = false;
    bool right_mouse_down = false;
    bool left_mouse_down  = false;
    float mouse_x = 0.0f, mouse_y = 0.0f;
    int  viewport_width = 0, viewport_height = 0;
    bool key_w = false, key_a = false, key_s = false, key_d = false;
    bool key_q = false, key_e = false, key_c = false, key_v = false, key_space = false;
    bool key_shift = false, key_ctrl = false;
    bool key_escape = false, key_reset = false;
    bool key_f1 = false, key_f2 = false, key_f3 = false, key_f4 = false;
    bool key_f11 = false;
    bool key_x = false, key_y = false, key_z = false;   // gizmo axis constraints
    bool key_delete = false;
    float mouse_dx = 0.0f, mouse_dy = 0.0f;
    float scroll_y = 0.0f;
};

inline bool is_open(Ui& ui) { return sinter_ui_is_open(ui.ctx()); }
inline void set_nowait(Ui& ui, bool nowait) { sinter_ui_set_nowait(ui.ctx(), nowait); }
inline void window_size(Ui& ui, int& w, int& h) {
    sinter_ui_window_size_px(ui.ctx(), &w, &h);
}
inline bool widget_rect(Ui& ui, const char* id, int out_rect[4]) {
    return sinter_ui_widget_rect(ui.ctx(), id, out_rect);
}
inline bool widget_focused(Ui& ui, const char* id) {
    return sinter_ui_widget_focused(ui.ctx(), id);
}
inline bool viewport_ensure_child(Ui& ui) {
    return sinter_ui_viewport_ensure_child(ui.ctx());
}
inline void viewport_set_bounds(Ui& ui, int x, int y, int w, int h) {
    sinter_ui_viewport_set_bounds(ui.ctx(), x, y, w, h);
}
inline uintptr_t viewport_child_window(Ui& ui) {
    return sinter_ui_viewport_child_window(ui.ctx());
}
inline uintptr_t native_window(Ui& ui) { return sinter_ui_native_window(ui.ctx()); }
inline void* native_display(Ui& ui) { return sinter_ui_native_display(ui.ctx()); }
inline void viewport_poll_input(Ui& ui, ViewportInput& out) {
    SinterUIViewportInput native;
    sinter_ui_viewport_poll_input(ui.ctx(), &native);
    out.viewport_hovered = native.viewport_hovered;
    out.focused          = native.focused;
    out.right_mouse_down = native.right_mouse_down;
    out.left_mouse_down  = native.left_mouse_down;
    out.mouse_x          = native.mouse_x;
    out.mouse_y          = native.mouse_y;
    out.viewport_width   = native.viewport_width;
    out.viewport_height  = native.viewport_height;
    out.key_w = native.key_w;   out.key_a = native.key_a;
    out.key_s = native.key_s;   out.key_d = native.key_d;
    out.key_q = native.key_q;   out.key_e = native.key_e;
    out.key_c = native.key_c;   out.key_v = native.key_v;
    out.key_space = native.key_space;
    out.key_shift = native.key_shift;
    out.key_ctrl  = native.key_ctrl;
    out.key_escape = native.key_escape;
    out.key_reset  = native.key_reset;
    out.key_f1 = native.key_f1; out.key_f2 = native.key_f2;
    out.key_f3 = native.key_f3; out.key_f4 = native.key_f4;
    out.key_f11 = native.key_f11;
    out.key_x = native.key_x;   out.key_y = native.key_y;
    out.key_z = native.key_z;
    out.key_delete = native.key_delete;
    out.mouse_dx = native.mouse_dx;
    out.mouse_dy = native.mouse_dy;
    out.scroll_y = native.scroll_y;
}
inline void viewport_set_mouse_capture(Ui& ui, bool enabled) {
    sinter_ui_viewport_set_mouse_capture(ui.ctx(), enabled);
}

// transparent 3d host area; kids are floating overlay widgets (optional)
Node viewport(Ui& ui, Opts opts = {});                       // transparent 3d host area
Node viewport(Ui& ui, std::initializer_list<Node> kids, Opts opts = {});
Node viewport(Ui& ui, const std::vector<Node>& kids, Opts opts = {});

#endif  // SINTERUI_WITH_3D_API

} // namespace sinter

#endif // SINTER_UI_HPP