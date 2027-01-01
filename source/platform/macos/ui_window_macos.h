// source/platform/macos/ui_window_macos.h
// Internal macOS/Cocoa backend declarations for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifndef UI_WINDOW_MACOS_H
#define UI_WINDOW_MACOS_H

#ifdef __APPLE__

#include "ui_window.h"
#include "ui_theme.h"
#include <stdbool.h>
#include <stdint.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#include <objc/runtime.h>
#include <objc/message.h>

// foundation's NSInteger is a typedef for long on every 64-bit apple target
typedef long NSInteger;

// foundation's NSUInteger is a typedef for unsigned long on every 64-bit apple target
typedef unsigned long NSUInteger;

// NSPoint-shaped helper matching the ABI of the real NSPoint (2 doubles x, y)
typedef struct { double x, y; } SinterNSPoint;

// NSRect-shaped helper matching the ABI of the real NSRect (4 doubles in order x, y, w, h)
typedef struct { double x, y, w, h; } SinterNSRect;

// platform window state for the macos backend
struct UiWindow {
    id       ns_app;                 // nsapplication shared instance
    id       ns_window;              // nswindow, subclassed for borderless key windows
    id       ns_view;                // nsview, subclassed and layer-backed
    id       ns_layer;               // calayer backing the view
    id       ns_delegate;            // sinteruiwindowdelegate (windowshouldclose etc.)

    uint32_t* pixels;                // owned pixel buffer (bgra, non-premultiplied)
    int       w, h;                  // visible window size in device pixels
    int       buf_w, buf_h;          // pixel pitch of the buffer (>= w, h)
    int       point_w;               // window size in cocoa points (w / ui_scale)
    int       point_h;
    double    backing_scale;         // legacy field, mirrors ui_scale
    double    ui_scale;              // device pixels per cocoa point (retina: 2.0)

    CGColorSpaceRef cg_space;        // device rgb colorspace, cached across presents

    bool     open;                   // false once closed
    bool     decorated;              // false = custom titlebar
    bool     is_popup;               // true for frameless notification popups
    bool     maximized;              // cached maximize state
    bool     fullscreen;             // cached fullscreen state

    int      min_w, min_h;           // minimum client size, 0 = unset

    bool       pending_set;          // whether pending is populated
    UiWinEvent pending;              // pending event queued by the delegate

    int      mods;                   // last modifier bitmask

    char*    clipboard_text;         // owned copy of what we last put on the pasteboard
    int      clipboard_len;          // length of that copy

    const char* cursor_edge;         // last edge passed to set_resize_cursor, null = arrow

    UiPaintCallback paint_cb;        // host paint callback, or null
    void*           paint_user;      // opaque pointer passed to the callback

    uint32_t pending_high_surrogate; // surrogate pair carry between key events

    // system traffic lights (close/min/zoom): frames in window coords, points,
    // bottom-up origin; cached because the query costs several objc dispatches
    SinterNSRect traffic[3];         // close, minimize, zoom button frames
    double       traffic_max_x;      // right edge of the traffic strip, window coords
    int          traffic_center_y;   // button-row vertical center, top-down ui px
    bool         traffic_valid;      // true while traffic[] is current
};

// encode a utf-32 codepoint into utf-8; returns bytes written
int macos_encode_utf8(uint32_t cp, char* out);

// translate a macos virtual keycode into a sinter keysym (x11-style)
int macos_map_keycode(unsigned short keycode);

// lazily create the sinteruiwindow runtime subclass
Class macos_sinter_window_class(void);

// lazily create the sinteruiview runtime subclass
Class macos_sinter_view_class(void);

// lazily create the sinteruiwindowdelegate runtime subclass
Class macos_sinter_delegate_class(void);

// initialise the shared nsapplication on first use
int macos_init_app(void);

// convert a utf-8 c string into a fresh nsstring
id macos_nsstring_from_utf8(const char* s);

// convert an nsstring into a freshly allocated utf-8 c string
char* macos_utf8_from_nsstring(id nsstr);

// forward declaration; the full struct is defined in ui_internal.h
typedef struct UiContext UiContext;

// adopt the window's current backing scale: re-derive ui_scale, resize the
// pixel buffer, sync the layer contents scale, and follow through in the ui zoom
void macos_apply_backing_scale(UiWindow* w);

// re-query the system traffic-light button frames into window coordinates
void macos_traffic_cache(UiWindow* w);

// detect system-driven frame changes and queue a resize event for the ui
void macos_poll_frame(UiWindow* w);

// left inset in ui pixels taken by the system traffic lights in the titlebar
int ui_window_macos_titlebar_left_inset(UiWindow* w);

// baseline (ui px) that vertically centers the window title on the system
// traffic-light row; false when the lights are unavailable (caller falls back)
bool ui_window_macos_titlebar_title_base(UiWindow* w, float fs, float* out_base);

// true when the native event belongs to appkit (traffic lights, resize edges,
// menu bar key equivalents) and must be dispatched through nssapplication
// sendEvent: instead of being translated for the ui
bool macos_event_system_owned(UiWindow* w, id ev);

// system menu bar bridge (ui_window_macos_menu.c): mirrors the menubar
// descriptor into the real nsmenu hierarchy and removes it again
void macos_menubar_sync(UiContext* ctx);
void macos_menubar_clear(UiContext* ctx);
bool macos_menubar_active(void);

#endif
#endif