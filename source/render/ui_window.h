// source/render/ui_window.h
// Public window backend declarations for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifndef UI_WINDOW_H
#define UI_WINDOW_H
#include <stdbool.h>
#include <stdint.h>

typedef struct UiWindow UiWindow;                        // opaque native window handle

typedef enum {
    UW_EV_NONE = 0,                                      // no event
    UW_EV_CLOSE,                                         // window close requested
    UW_EV_RESIZE,                                        // client area resized
    UW_EV_EXPOSE,                                        // client area needs repainting
    UW_EV_KEYDOWN,                                       // key pressed, possibly with text
    UW_EV_MOUSEMOVE,                                     // pointer moved
    UW_EV_MOUSEDOWN,                                     // mouse button pressed
    UW_EV_MOUSEUP,                                       // mouse button released
    UW_EV_SCROLL,                                        // wheel scrolled
} UiWinEventKind;                                        // native event kind discriminator

typedef struct {
    UiWinEventKind kind;                                 // which kind of event this is
    int x, y, w, h;                                      // pointer position or new size, depending on kind
    int key;                                             // sinter keycode for key events
    int button;                                          // mouse button number for click events
    int mods;                                            // modifier bitmask for key events
    double scroll_dy;                                    // wheel delta for scroll events
    char utf8[32];                                       // utf-8 text produced by the key, if any
    int  utf8_len;                                       // byte length of utf8 payload
} UiWinEvent;

// host hook invoked on repaint
typedef void (*UiPaintCallback)(void* user, int w, int h);

#if SINTERUI_WITH_3D_API
// aggregated viewport input state for hosts that embed a 3d child window
// (engine integration: camera controls, gizmo axis keys, pointer deltas)
typedef struct {
    bool viewport_hovered;    // pointer inside the child window and not over an overlay
    bool focused;             // the host window has keyboard focus
    bool right_mouse_down;
    bool left_mouse_down;
    float mouse_x, mouse_y;   // pointer position in child-window coordinates
    int viewport_width, viewport_height;
    bool key_w, key_a, key_s, key_d;
    bool key_q, key_e, key_c, key_v, key_space;
    bool key_shift, key_ctrl;
    bool key_escape, key_reset;
    bool key_f1, key_f2, key_f3, key_f4;
    bool key_f11;
    bool key_x, key_y, key_z;   // gizmo axis constraints
    bool key_delete;
    float mouse_dx, mouse_dy;   // per-frame delta while the pointer is captured
    float scroll_y;             // wheel delta accumulated since the last poll
} UiViewportInput;
#endif  // SINTERUI_WITH_3D_API

// create and show a native window; decorated=false strips system chrome
UiWindow* ui_window_create(int w, int h, const char* title, bool decorated);

// destroy a native window
void ui_window_destroy(UiWindow* w);

// update the window title
void ui_window_set_title(UiWindow* w, const char* title);

// install a paint hook
void ui_window_set_paint_callback(UiWindow* w, UiPaintCallback cb, void* user);

// framebuffer the painter should write into
uint32_t* ui_window_pixels(UiWindow* w);

// row pitch of the framebuffer in pixels; can exceed the window width
int ui_window_stride(UiWindow* w);

// current client width in pixels
int ui_window_width(UiWindow* w);

// current client height in pixels
int ui_window_height(UiWindow* w);

// request a new client size
void ui_window_resize(UiWindow* w, int nw, int nh);

// blit the framebuffer to the screen
void ui_window_present(UiWindow* w);

// blit only the given rects
void ui_window_present_rects(UiWindow* w, const int* quads, int n);

// block until input, up to the timeout
bool ui_window_wait(UiWindow* w, int timeout_ms);

// waits until the absolute monotonic deadline
bool ui_window_wait_until(UiWindow* w, double deadline);

// display timing: refresh period in seconds plus the most recent vsync
bool ui_window_display_timing(UiWindow* w, double* out_period, double* out_last_vsync);

// pop the next pending event
bool ui_window_poll(UiWindow* w, UiWinEvent* out);

// true while the window is still open
bool ui_window_is_open(UiWindow* w);

// ask the window to close
void ui_window_close(UiWindow* w);

// true when the native window is currently maximized
bool ui_window_is_maximized(UiWindow* w);

// iconify / minimize the window
void ui_window_minimize(UiWindow* w);

// toggle between maximized and restored
void ui_window_toggle_maximize(UiWindow* w);

// clamp the window to a minimum client size
void ui_window_set_min_size(UiWindow* w, int min_w, int min_h);

// begin an interactive window-manager move (titlebar drag)
void ui_window_begin_drag(UiWindow* w);

// begin an interactive resize from the given edge
void ui_window_begin_resize(UiWindow* w, const char* edge);

// set a resize cursor hint while hovering a border, or null for default
void ui_window_set_resize_cursor(UiWindow* w, const char* edge);

// place a utf-8 string on the system clipboard; owns an internal copy
void ui_window_clipboard_set(UiWindow* w, const char* text, int len);

// fetch the current clipboard contents as utf-8
bool ui_window_clipboard_get(UiWindow* w, char** out_text, int* out_len);

// create a frameless, always-on-top popup for notifications
UiWindow* ui_window_create_popup(int x, int y, int w, int h, const char* title);

// move a window to the given screen position
void ui_window_move(UiWindow* w, int x, int y);

// fetch the work area of the monitor the window sits on
void ui_window_work_area(UiWindow* w, int* ox, int* oy, int* ow, int* oh);

// ask the host to repaint the window
void ui_window_invalidate(UiWindow* w);

// acks a pending resize synchronization (X11 only; no-op elsewhere)
void ui_window_sync_ack(UiWindow* w);

// toggles the window between fullscreen and windowed
void ui_window_toggle_fullscreen(UiWindow* w);

// true when the window is currently fullscreen
bool ui_window_is_fullscreen(UiWindow* w);

#if SINTERUI_WITH_3D_API
// creates the native child window used as the host's render surface when
// missing; safe to call every frame. false when the platform refuses.
bool ui_window_viewport_ensure_child(UiWindow* w);

// moves / resizes the viewport child window
void ui_window_viewport_set_bounds(UiWindow* w, int x, int y, int cw, int ch);

// xid of the viewport child window (Window on x11, HWND bits on win32), 0 = none
uintptr_t ui_window_viewport_child(UiWindow* w);

// native handle of the top-level window (xid / HWND), 0 = none
uintptr_t ui_window_native_handle(UiWindow* w);

// Display* on x11, null elsewhere
void* ui_window_native_display(UiWindow* w);

// aggregated camera / gizmo input for the viewport child window
void ui_window_viewport_poll_input(UiWindow* w, UiViewportInput* out);

// grabs the pointer over the viewport (camera orbit); hides the cursor
void ui_window_viewport_set_mouse_capture(UiWindow* w, bool enabled);

// syncs the floating overlay windows with the given rects. rects is 5 ints
// per overlay (x, y, w, h, per_pixel_alpha); count is the number of overlays
void ui_window_set_overlay_rects(UiWindow* w, const int* rects, int count);

// uploads premultiplied-argb pixels into the overlay matching (x, y, w, h)
void ui_window_set_overlay_alpha_pixels(UiWindow* w, int x, int y, int width,
                                        int height, const uint32_t* pixels,
                                        int stride);

// repositions visible overlay windows after the host window moved
void ui_window_reposition_overlays(UiWindow* w);

// releases overlay + child windows owned by the platform state
void ui_window_overlays_shutdown(UiWindow* w);
#endif  // SINTERUI_WITH_3D_API

// shows or hides the platform soft keyboard
void ui_window_ime_show(UiWindow* w, bool show);

// tells the platform soft keyboard what text the focused editor holds
void ui_window_ime_sync(UiWindow* w, const char* text, int text_len,
                        int cursor_byte, int sel_byte, bool multiline);

// one filter row for the native open-file dialog
typedef struct {
    const char* name;     // display name, e.g. "Images"
    const char* pattern;  // semicolon-separated globs, e.g. "*.png;*.jpg"
} UiFileFilter;

// shows the native "open file" picker
char* ui_window_open_file(UiWindow* w, const char* title,
                          const char* default_path,
                          const UiFileFilter* filters);

// shows the native "open folder" picker. same ownership rules
char* ui_window_open_folder(UiWindow* w, const char* title,
                            const char* default_path);

// shows the native "save file" picker; returns the picked path, or null
char* ui_window_save_file(UiWindow* w, const char* title,
                          const char* default_path,
                          const UiFileFilter* filters);

#endif