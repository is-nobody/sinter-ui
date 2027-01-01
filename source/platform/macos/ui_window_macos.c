// source/platform/macos/ui_window_macos.c
// Cocoa window core: create/destroy/resize/framebuffer for the Sinter UI library
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifdef __APPLE__

#include "ui_window_macos.h"
#include "ui_internal.h"                      // uicontext for the backing-scale path
#include "ui_metrics.h"                       // present stopwatch, no-op in release
#include "sinter_ui_value.h"                    // monotonic clock for the pacing domain
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ApplicationServices/ApplicationServices.h>
#include <CoreVideo/CVDisplayLink.h>           // vsync period and phase
#include <mach/mach_time.h>                     // mach_timebase_info for vsync math

// lookup a class by name
#define OBJC_CLS(n)  ((id)objc_getClass(n))

// intern a selector
#define OBJC_SEL(n)  sel_registerName(n)

// msgSend cast for id f()
#define MSG_id0(r, s)             ((id      (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for id f(id)
#define MSG_id1(r, s, a)          ((id      (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(a))

// msgSend cast for id f(nsinteger)
#define MSG_id_i(r, s, a)         ((id      (*)(id, SEL, NSInteger))objc_msgSend)((id)(r), (SEL)(s), (NSInteger)(a))

// msgSend cast for void f()
#define MSG_void0(r, s)           ((void    (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for void f(id)
#define MSG_void1(r, s, a)        ((void    (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(a))

// msgSend cast for void f(bool)
#define MSG_void_b(r, s, a)       ((void    (*)(id, SEL, BOOL))objc_msgSend)((id)(r), (SEL)(s), (BOOL)(a))

// msgSend cast for void f(nsinteger)
#define MSG_void_i(r, s, a)       ((void    (*)(id, SEL, NSInteger))objc_msgSend)((id)(r), (SEL)(s), (NSInteger)(a))

// msgSend cast for void f(double)
#define MSG_void_d(r, s, a)       ((void    (*)(id, SEL, double))objc_msgSend)((id)(r), (SEL)(s), (double)(a))

// msgSend cast for bool f()
#define MSG_bool0(r, s)           ((BOOL    (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// window initialiser takes the rect as the first argument
typedef id (*InitWithRectFn)(id, SEL, SinterNSRect, NSInteger, NSInteger, BOOL);

// dispatch an initWithContentRect:styleMask:backing:defer: call
#define MSG_init_window(r, s, rect, style, backing, defer) \
    ((InitWithRectFn)objc_msgSend)((id)(r), (SEL)(s), (SinterNSRect)(rect), \
                                    (NSInteger)(style), (NSInteger)(backing), (BOOL)(defer))

// view initialiser takes only the rect
typedef id (*InitWithFrameFn)(id, SEL, SinterNSRect);

// dispatch an initWithFrame: call on a view
#define MSG_init_view(r, s, rect) \
    ((InitWithFrameFn)objc_msgSend)((id)(r), (SEL)(s), (SinterNSRect)(rect))

// setter taking an nssize-shaped struct by value
typedef void (*SetSizeFn)(id, SEL, SinterNSRect);

// dispatch a setter that takes an nssize struct
#define MSG_set_size(r, s, sz) ((SetSizeFn)objc_msgSend)((id)(r), (SEL)(s), (SinterNSRect)(sz))

// msgSend cast for double f()
#define MSG_double0(r, s)         ((double   (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for unsigned long f() (NSWindow styleMask)
#define MSG_ulong0(r, s)          ((unsigned long (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for id f(nsuinteger)
#define MSG_id_ul(r, s, a)        ((id       (*)(id, SEL, unsigned long))objc_msgSend)((id)(r), (SEL)(s), (unsigned long)(a))

// msgSend cast for id f(id, selector) — initWithTitle:action:keyEquivalent:
#define MSG_id_item(r, s, t, a, k) \
    ((id      (*)(id, SEL, id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(t), (SEL)(a), (id)(k))

// msgSend cast for id f(id, selector, id) — initWithTitle:
#define MSG_id_id(r, s, a)        ((id      (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(a))

// msgSend cast for void f(nsuinteger)
#define MSG_void_ul(r, s, a)      ((void    (*)(id, SEL, unsigned long))objc_msgSend)((id)(r), (SEL)(s), (unsigned long)(a))

// fetch an nsrect-shaped property honoring the platform abi (stret on x86_64)
static SinterNSRect msg_rect(id r, SEL s) {
#if defined(__x86_64__) && !defined(__arm64__)
    SinterNSRect out;
    ((void (*)(SinterNSRect*, id, SEL))objc_msgSend_stret)(&out, (id)r, (SEL)s);
    return out;
#else
    return ((SinterNSRect (*)(id, SEL))objc_msgSend)(r, s);
#endif
}

// dispatch a convertRect:toView:/fromView: shaped call (rect in, rect out)
static SinterNSRect msg_rect_rect_id(id r, SEL s, SinterNSRect rect, id v) {
#if defined(__x86_64__) && !defined(__arm64__)
    SinterNSRect out;
    typedef void (*Fn)(SinterNSRect*, id, SEL, SinterNSRect, id);
    ((Fn)objc_msgSend_stret)(&out, (id)r, (SEL)s, (SinterNSRect)rect, (id)v);
    return out;
#else
    return ((SinterNSRect (*)(id, SEL, SinterNSRect, id))objc_msgSend)(r, s, rect, v);
#endif
}

// setter taking an nspoint-shaped struct by value
typedef void (*SetPointFn)(id, SEL, SinterNSRect);

// dispatch a setter that takes an nspoint struct
#define MSG_set_point(r, s, pt) ((SetPointFn)objc_msgSend)((id)(r), (SEL)(s), (SinterNSRect)(pt))

// associated object key for delegate -> uiwindow mapping
static const char kUiWindowKey;

// runtime classes, created on first use
static Class g_win_cls      = NULL;
static Class g_view_cls     = NULL;
static Class g_delegate_cls = NULL;
static int   g_app_inited   = 0;

// nswindowstylemask bits
#define NS_WIN_STYLE_TITLED          (1u << 0)
#define NS_WIN_STYLE_CLOSABLE        (1u << 1)
#define NS_WIN_STYLE_MINIATURIZABLE  (1u << 2)
#define NS_WIN_STYLE_RESIZABLE       (1u << 3)
#define NS_WIN_STYLE_FULL_SIZE       (1u << 15) // NSWindowStyleMaskFullSizeContentView
#define NS_WIN_STYLE_FULLSCREEN      (1u << 14) // NSWindowStyleMaskFullScreen

// nswindow.titleVisibility value meaning "no title text"
#define NS_WIN_TITLE_HIDDEN          1

// nswindowbutton tag values, used with standardWindowButton:
#define NS_WIN_BTN_CLOSE             0
#define NS_WIN_BTN_MINI              1
#define NS_WIN_BTN_ZOOM              2

// nsbackingstorebuffered
#define NS_BACKING_BUFFERED          2

// nsapplicationactivationpolicyregular
#define NS_APP_ACTIVATION_REGULAR    0

// nswindowlevel floating
#define NS_WINDOW_LEVEL_FLOATING     3

// a plain borderless nswindow refuses key status unless we say otherwise
static BOOL sinter_win_can_become_key(id self, SEL _cmd) {
    (void)self; (void)_cmd; return YES;                      // borderless windows must accept keys
}

// borderless windows also need to opt in to main-window status
static BOOL sinter_win_can_become_main(id self, SEL _cmd) {
    (void)self; (void)_cmd; return YES;                      // and become the main window
}

// the layer-backed view wants to be first responder so keys reach us
static BOOL sinter_view_accepts_first(id self, SEL _cmd) {
    (void)self; (void)_cmd; return YES;                      // view participates in the responder chain
}

// top-down coordinates to match the rest of the ui library
static BOOL sinter_view_is_flipped(id self, SEL _cmd) {
    (void)self; (void)_cmd; return YES;                      // match the win32/x11 origin convention
}

// we handle titlebar dragging ourselves
static BOOL sinter_view_no_drag(id self, SEL _cmd) {
    (void)self; (void)_cmd; return NO;                       // do not drag from a mouse-down
}

// translate a system close request into a pending close event and refuse the actual close
static BOOL sinter_delegate_should_close(id self, SEL _cmd, id sender) {
    (void)_cmd; (void)sender;                                // unused arguments
    UiWindow* w = (UiWindow*)objc_getAssociatedObject(self, &kUiWindowKey);  // retrieve the owning window
    if (w && w->open) {
        w->pending_set  = true;                              // queue a close event
        w->pending.kind = UW_EV_CLOSE;
        w->open         = false;
    }
    return NO;                                               // let the library decide when to destroy
}

// appkit fires this synchronously during live resizes (native resize edges,
// fullscreen animation, zoom). the pump is blocked inside appkit's own event
// loop then, so this is the only place live resize feedback can come from
static void sinter_delegate_did_resize(id self, SEL _cmd, id notif) {
    (void)_cmd; (void)notif;                                 // unused arguments
    UiWindow* w = (UiWindow*)objc_getAssociatedObject(self, &kUiWindowKey);  // owning window
    if (!w) return;                                          // detached delegate

    macos_poll_frame(w);                                     // refresh buffer + queue resize

    // repaint straight into the new buffer so the ui tracks the drag live;
    // the queued UW_EV_RESIZE reaches the host afterwards, debounced as usual
    if (w->pixels && w->paint_cb) w->paint_cb(w->paint_user, w->w, w->h);
}

// the window moved between displays or the display's scale changed: adopt the
// new device pixel density and let the ui re-render at it
static void sinter_delegate_backing_changed(id self, SEL _cmd, id notif) {
    (void)_cmd; (void)notif;                                 // unused arguments
    UiWindow* w = (UiWindow*)objc_getAssociatedObject(self, &kUiWindowKey);  // owning window
    if (!w) return;                                          // detached delegate

    float zoom_before = ui_zoom_scale;                       // detect an actual change
    macos_apply_backing_scale(w);                            // buffer + layer + zoom

    if (ui_zoom_scale != zoom_before && w->paint_user) {     // density really moved
        UiContext* ctx = (UiContext*)w->paint_user;          // the host context
        ctx->descr_hash_valid = false;                       // metrics changed: rebuild
        ctx->geometry_dirty   = true;
        ctx->full_repaint     = true;
        ctx->redraw_needed    = true;
    }
    if (w->paint_cb) w->paint_cb(w->paint_user, w->w, w->h); // repaint at the new scale
}

// build the three runtime classes; safe to call repeatedly
static void macos_setup_classes(void) {
    if (g_win_cls && g_view_cls && g_delegate_cls) return;   // already built

    if (!g_win_cls) {
        Class base = objc_getClass("NSWindow");              // nswindow as base class
        g_win_cls = objc_allocateClassPair(base, "SinterUIWindow", 0);
        class_addMethod(g_win_cls, OBJC_SEL("canBecomeKeyWindow"),
                        (IMP)sinter_win_can_become_key, "B@:");  // enable key status
        class_addMethod(g_win_cls, OBJC_SEL("canBecomeMainWindow"),
                        (IMP)sinter_win_can_become_main, "B@:"); // enable main status
        objc_registerClassPair(g_win_cls);
    }
    if (!g_view_cls) {
        Class base = objc_getClass("NSView");                // nsview as base class
        g_view_cls = objc_allocateClassPair(base, "SinterUIView", 0);
        class_addMethod(g_view_cls, OBJC_SEL("acceptsFirstResponder"),
                        (IMP)sinter_view_accepts_first, "B@:");  // accept keyboard focus
        class_addMethod(g_view_cls, OBJC_SEL("isFlipped"),
                        (IMP)sinter_view_is_flipped, "B@:");     // top-left origin
        class_addMethod(g_view_cls, OBJC_SEL("mouseDownCanMoveWindow"),
                        (IMP)sinter_view_no_drag, "B@:");        // no implicit window drag
        objc_registerClassPair(g_view_cls);
    }
    if (!g_delegate_cls) {
        Class base = objc_getClass("NSObject");              // nsobject as base class
        g_delegate_cls = objc_allocateClassPair(base, "SinterUIWindowDelegate", 0);
        class_addMethod(g_delegate_cls, OBJC_SEL("windowShouldClose:"),
                        (IMP)sinter_delegate_should_close, "B@:@");  // close handshake
        class_addMethod(g_delegate_cls, OBJC_SEL("windowDidResize:"),
                        (IMP)sinter_delegate_did_resize, "v@:@");    // no-op resize notification
        class_addMethod(g_delegate_cls, OBJC_SEL("windowDidChangeBackingProperties:"),
                        (IMP)sinter_delegate_backing_changed, "v@:@");  // dpi change
        objc_registerClassPair(g_delegate_cls);
    }
}

// return the sinteruiwindow runtime class, building it on first use
Class macos_sinter_window_class(void)   { macos_setup_classes(); return g_win_cls; }

// return the sinteruiview runtime class, building it on first use
Class macos_sinter_view_class(void)     { macos_setup_classes(); return g_view_cls; }

// return the sinteruiwindowdelegate runtime class, building it on first use
Class macos_sinter_delegate_class(void) { macos_setup_classes(); return g_delegate_cls; }

// Set the process name before NSApplication is created.  AppKit uses the
// process/bundle name as the fallback application-menu label for an
// unbundled executable; changing it after sharedApplication/finishLaunching
// is too late on some macOS releases.  Guard the selector for SDK/runtime
// versions that do not expose this older Foundation method.
static void macos_set_process_name(const char* name) {
    if (!name || !name[0]) return;
    id procinfo = MSG_id0(OBJC_CLS("NSProcessInfo"), OBJC_SEL("processInfo"));
    SEL setter = OBJC_SEL("setProcessName:");
    BOOL supported = procinfo && ((BOOL (*)(id, SEL, SEL))objc_msgSend)(
        procinfo, OBJC_SEL("respondsToSelector:"), setter);
    if (!supported) return;
    id value = macos_nsstring_from_utf8(name);
    if (!value) return;
    MSG_void1(procinfo, setter, value);
    MSG_void0(value, OBJC_SEL("release"));
}

// initialise the shared nsapplication and set its activation policy
int macos_init_app(void) {
    if (g_app_inited) return 0;                              // already initialised

    id app = MSG_id0(OBJC_CLS("NSApplication"), OBJC_SEL("sharedApplication"));
    if (!app) return -1;                                     // no nsapplication: bail

    MSG_void_i(app, OBJC_SEL("setActivationPolicy:"), NS_APP_ACTIVATION_REGULAR);  // show in the dock

    MSG_void0(app, OBJC_SEL("finishLaunching"));             // complete startup before any window

    g_app_inited = 1;
    return 0;
}

// build a fresh nsstring from a utf-8 c string
id macos_nsstring_from_utf8(const char* s) {
    if (!s) s = "";                                          // null guard
    id alloc = MSG_id0(OBJC_CLS("NSString"), OBJC_SEL("alloc"));
    return MSG_id1(alloc, OBJC_SEL("initWithUTF8String:"), (id)s);  // owned nsstring
}

// duplicate an nsstring's utf-8 contents into a malloc'd buffer
char* macos_utf8_from_nsstring(id nsstr) {
    if (!nsstr) return NULL;
    const char* c = ((const char* (*)(id, SEL))objc_msgSend)(
        (id)nsstr, OBJC_SEL("UTF8String"));                  // borrow the utf-8 buffer
    if (!c) return NULL;
    size_t n = strlen(c);
    char* out = (char*)malloc(n + 1);                        // caller owns the copy
    if (!out) return NULL;
    memcpy(out, c, n + 1);
    return out;
}

// allocate a zeroed pixel buffer sized for the given dimensions
static int alloc_pixels(UiWindow* w, int pw, int ph) {
    w->pixels = (uint32_t*)calloc((size_t)pw * (size_t)ph, 4);  // bgra buffer
    if (!w->pixels) return 0;                                // oom
    w->buf_w = pw;
    w->buf_h = ph;
    return 1;
}

// release the current pixel buffer
static void free_pixels(UiWindow* w) {
    free(w->pixels);                                          // release the pixel buffer
    w->pixels = NULL;
}

// adopt the window's current backing scale factor as the device pixel density.
// called on window creation (the screen is known once the window is ordered
// front) and from windowDidChangeBackingProperties: when it changes later
void macos_apply_backing_scale(UiWindow* w) {
    if (!w || !w->ns_window) return;                         // null guard

    double s = MSG_double0(w->ns_window, OBJC_SEL("backingScaleFactor"));  // device px / point
    if (s <= 0.0) s = 1.0;                                   // sanity fallback
    w->ui_scale      = s;
    w->backing_scale = s;                                    // legacy mirror
    w->traffic_valid = false;                                // button frames may reflow

    if (w->ns_layer)
        MSG_void_d(w->ns_layer, OBJC_SEL("setContentsScale:"), s);  // 1 buffer px per device px

    ui_zoom_set_backing((float)s);                           // ui metrics follow the density

    int pw = (int)((double)w->point_w * s + 0.5);            // pixel dimensions for this density
    int ph = (int)((double)w->point_h * s + 0.5);
    if (pw <= 0) pw = 1;
    if (ph <= 0) ph = 1;
    if (pw == w->w && ph == w->h && w->pixels) return;       // buffer already correct

    free_pixels(w);                                          // rebuild at the new density
    w->w = pw;
    w->h = ph;
    if (!alloc_pixels(w, pw, ph)) return;                    // oom: painter sees a null buffer
    if (w->paint_cb) w->paint_cb(w->paint_user, w->w, w->h); // host repaints (no-op before init)
}

// cache the three standard traffic-light button frames. two coordinate sets
// are kept: window coordinates (comparable with locationInWindow, used by the
// event hit-testing) and the button-row vertical center in content-view
// coordinates converted to top-down ui pixels (the exact coordinate system
// the framebuffer painter uses, used to anchor the title to the button row).
// the cache is only published when appkit has actually laid the buttons out:
// querying right after orderFront can return zero frames, and caching those
// would poison every later use; callers simply retry on the next query
void macos_traffic_cache(UiWindow* w) {
    if (!w || !w->ns_window || !w->ns_view) return;          // null guard
    const int tags[3] = { NS_WIN_BTN_CLOSE, NS_WIN_BTN_MINI, NS_WIN_BTN_ZOOM };
    bool was_valid = w->traffic_valid;                       // transition detection
    double maxx = 0.0;
    double center_win = -1.0;                                // row center, window coords
    double center_view = -1.0;                               // row center, content-view coords
    bool laid_out = true;
    for (int i = 0; i < 3; i++) {
        id btn = ((id (*)(id, SEL, NSInteger))objc_msgSend)(
            w->ns_window, OBJC_SEL("standardWindowButton:"), (NSInteger)tags[i]);
        if (!btn) continue;                                  // style without that button
        SinterNSRect bounds = msg_rect(btn, OBJC_SEL("bounds"));       // button-local rect
        SinterNSRect inwin  = msg_rect_rect_id(btn, OBJC_SEL("convertRect:toView:"),
                                               bounds, (id)nil);        // window coords
        SinterNSRect inview = msg_rect_rect_id(btn, OBJC_SEL("convertRect:toView:"),
                                               bounds, w->ns_view);     // content coords
        if (inwin.w <= 0.0 || inwin.h <= 0.0) {              // not laid out yet
            laid_out = false;
            break;
        }
        w->traffic[i] = inwin;
        if (inwin.x + inwin.w > maxx) maxx = inwin.x + inwin.w;
        if (center_win < 0.0) {
            center_win  = inwin.y  + inwin.h * 0.5;          // all buttons share the row
            center_view = inview.y + inview.h * 0.5;
        }
    }
    if (!laid_out || maxx <= 0.0) {                          // keep the old answer invalid:
        w->traffic_valid   = false;                          // the next query retries
        w->traffic_max_x   = 0.0;
        w->traffic_center_y = 0;
        return;
    }
    w->traffic_max_x = maxx;
    w->traffic_valid = true;

    // flip the content-view center to top-down ui pixels: the painter's origin
    // is the content view's top-left, one buffer pixel per device pixel
    double s = w->ui_scale > 0.0 ? w->ui_scale : 1.0;
    SinterNSRect vf = msg_rect(w->ns_view, OBJC_SEL("frame"));         // view size, points
    w->traffic_center_y = (center_view >= 0.0)
        ? (int)((vf.h - center_view) * s + 0.5) : 0;

    // the titlebar title's position follows the buttons: when the frames land
    // for the first time (or move), repaint so the title sits on their line
    if (!was_valid && w->paint_cb && w->paint_user)
        w->paint_cb(w->paint_user, w->w, w->h);
}

// left inset, in ui pixels, taken by the system traffic lights at the top-left
// of a custom-chrome window; the titlebar renderer starts the title after it
int ui_window_macos_titlebar_left_inset(UiWindow* w) {
    if (!w || w->is_popup || w->decorated) return 0;         // only custom-chrome windows
    if (!w->traffic_valid) macos_traffic_cache(w);           // fill the cache on first use
    if (w->traffic_max_x <= 0.0)
        return UI_ZPX(56);                                   // buttons not laid out yet: safe minimum
    int inset = (int)(w->traffic_max_x * w->ui_scale + 0.5); // right edge in device pixels
    inset += UI_ZPX(8);                                      // small gap right after the buttons
    if (inset < UI_ZPX(56)) inset = UI_ZPX(56);              // never tighter than the strip
    return inset;
}

// baseline (ui px) that vertically centers the window title on the system
// traffic-light row, so the title sits on the same line as the buttons
bool ui_window_macos_titlebar_title_base(UiWindow* w, float fs, float* out_base) {
    if (!w || w->is_popup || w->decorated) return false;     // only custom-chrome windows
    if (!w->traffic_valid) macos_traffic_cache(w);           // fill the cache on first use
    if (!w->traffic_valid || w->traffic_center_y <= 0) return false;  // lights unavailable
    if (w->traffic_center_y >= w->h) return false;           // offscreen: nonsense answer
    // glyph caps span fs*0.7 above the baseline; center that span on the row
    float base = (float)w->traffic_center_y + fs * 0.35f;
    if (base < fs * 0.8f) return false;                      // would clip: fall back
    *out_base = base;
    return true;
}

// detect system-driven frame changes (native resize edges, fullscreen, zoom)
// and surface them as a pending resize event for the ui
void macos_poll_frame(UiWindow* w) {
    if (!w || !w->ns_view || !w->ns_window) return;          // null guard

    // Read AppKit state instead of guessing from the toggle request: fullscreen
    // can also be entered with the native green traffic-light button.
    unsigned long style = MSG_ulong0(w->ns_window, OBJC_SEL("styleMask"));
    w->fullscreen = (style & NS_WIN_STYLE_FULLSCREEN) != 0;

    SinterNSRect vf = msg_rect(w->ns_view, OBJC_SEL("frame"));  // content area, points
    double s = w->ui_scale > 0.0 ? w->ui_scale : 1.0;        // device pixels per point
    int pw = (int)(vf.w * s + 0.5);                          // pixel dimensions now
    int ph = (int)(vf.h * s + 0.5);
    if (pw <= 0 || ph <= 0) return;                          // degenerate during transitions
    if (pw == w->w && ph == w->h) return;                    // unchanged

    // grow the backing storage when the new size exceeds the pitch
    if (pw > w->buf_w || ph > w->buf_h || !w->pixels) {
        int cap_w = pw * 3 / 2; if (cap_w < pw + 64) cap_w = pw + 64;
        int cap_h = ph * 3 / 2; if (cap_h < ph + 64) cap_h = ph + 64;
        free_pixels(w);                                      // drop the old buffer
        if (!alloc_pixels(w, cap_w, cap_h)) {                // oom: report the size anyway
            w->w = pw; w->h = ph;
        }
    }
    w->point_w = (int)(vf.w + 0.5);                          // points follow the frame
    w->point_h = (int)(vf.h + 0.5);
    w->w = pw;
    w->h = ph;
    w->traffic_valid = false;                                // layout may have shifted

    // queue one resize event; a pending close keeps its slot
    if (!w->pending_set || w->pending.kind != UW_EV_CLOSE) {
        memset(&w->pending, 0, sizeof(w->pending));
        w->pending.kind = UW_EV_RESIZE;
        w->pending.w = pw;
        w->pending.h = ph;
        w->pending_set = true;
    }
}


// creates and shows a native window, decorated=false strips system chrome
UiWindow* ui_window_create(int w, int h, const char* title, bool decorated) {
    macos_set_process_name(title ? title : "Sinter UI");     // before AppKit reads the executable name
    macos_setup_classes();                                   // build the runtime classes
    if (macos_init_app() < 0) return NULL;                   // need nsapplication running

    UiWindow* win = (UiWindow*)calloc(1, sizeof(UiWindow));  // zeroed window struct
    if (!win) return NULL;

    // device pixel density: adopt the main screen's scale early, refined once
    // the window is on screen (macos_apply_backing_scale after orderFront)
    double scale = 1.0;
    id screen = MSG_id0(OBJC_CLS("NSScreen"), OBJC_SEL("mainScreen"));
    if (screen) {
        double f = MSG_double0(screen, OBJC_SEL("backingScaleFactor"));
        if (f > 0.0) scale = f;
    }

    win->decorated     = decorated;                          // remember chrome preference
    win->open          = true;
    win->ui_scale      = scale;
    win->backing_scale = scale;
    win->point_w       = w;                                  // requested size in points
    win->point_h       = h;
    win->w             = (int)((double)w * scale + 0.5);     // buffer size in device pixels
    win->h             = (int)((double)h * scale + 0.5);
    if (win->w <= 0) win->w = 1;
    if (win->h <= 0) win->h = 1;

    if (!alloc_pixels(win, win->w, win->h)) { free(win); return NULL; }  // bgra buffer

    NSInteger style = 0;                                     // borderless for popups
    if (decorated) {
        style = NS_WIN_STYLE_TITLED                          // normal titlebar
              | NS_WIN_STYLE_CLOSABLE                        // close button
              | NS_WIN_STYLE_MINIATURIZABLE                  // minimize button
              | NS_WIN_STYLE_RESIZABLE;                      // resize handles
    } else {
        // custom chrome: a titled window with a hidden, transparent titlebar
        // and a full-size content view. this keeps every system behavior we
        // want — native resize edges, the traffic-light buttons, rounded
        // corners — while we still paint the whole surface ourselves
        style = NS_WIN_STYLE_TITLED
              | NS_WIN_STYLE_CLOSABLE
              | NS_WIN_STYLE_MINIATURIZABLE
              | NS_WIN_STYLE_RESIZABLE
              | NS_WIN_STYLE_FULL_SIZE;
    }

    SinterNSRect rect = { 120, 120, (double)w, (double)h };    // initial placement in points

    id alloc = MSG_id0((id)g_win_cls, OBJC_SEL("alloc"));
    win->ns_window = MSG_init_window(alloc,
        OBJC_SEL("initWithContentRect:styleMask:backing:defer:"),
        rect, style, NS_BACKING_BUFFERED, NO);
    if (!win->ns_window) { free_pixels(win); free(win); return NULL; }

    id ns_title = macos_nsstring_from_utf8(title ? title : "Sinter UI");  // utf-8 -> nsstring
    MSG_void1(win->ns_window, OBJC_SEL("setTitle:"), ns_title);
    MSG_void0(ns_title, OBJC_SEL("release"));

    if (!decorated) {
        // hide the system title text; our own titlebar paints in its place
        MSG_void_i(win->ns_window, OBJC_SEL("setTitleVisibility:"), NS_WIN_TITLE_HIDDEN);
        MSG_void_b(win->ns_window, OBJC_SEL("setTitlebarAppearsTransparent:"), YES);
    }

    id valloc = MSG_id0((id)g_view_cls, OBJC_SEL("alloc"));
    win->ns_view = MSG_init_view(valloc, OBJC_SEL("initWithFrame:"), rect);  // content view
    MSG_void_b(win->ns_view, OBJC_SEL("setWantsLayer:"), YES);   // layer-backed so we can blit
    MSG_void1(win->ns_window, OBJC_SEL("setContentView:"), win->ns_view);

    id dalloc = MSG_id0((id)g_delegate_cls, OBJC_SEL("alloc"));
    win->ns_delegate = MSG_id0(dalloc, OBJC_SEL("init"));    // window delegate
    objc_setAssociatedObject(win->ns_delegate, &kUiWindowKey, (id)win,
                             OBJC_ASSOCIATION_ASSIGN);       // weak back-pointer to the window
    MSG_void1(win->ns_window, OBJC_SEL("setDelegate:"), win->ns_delegate);

    MSG_void_b(win->ns_window, OBJC_SEL("setAcceptsMouseMovedEvents:"), YES);  // hover without press

    win->ns_layer = MSG_id0(win->ns_view, OBJC_SEL("layer"));  // the backing calayer
    if (win->ns_layer) {
        id gravity = macos_nsstring_from_utf8("resize");     // stretch the image to fill
        MSG_void1(win->ns_layer, OBJC_SEL("setContentsGravity:"), gravity);
        MSG_void0(gravity, OBJC_SEL("release"));
        MSG_void_d(win->ns_layer, OBJC_SEL("setContentsScale:"), scale);  // 1:1 with device pixels
    }

    MSG_void1(win->ns_window, OBJC_SEL("makeKeyAndOrderFront:"), (id)nil);  // show and focus
    id app = MSG_id0(OBJC_CLS("NSApplication"), OBJC_SEL("sharedApplication"));
    MSG_void_b(app, OBJC_SEL("activateIgnoringOtherApps:"), YES);  // bring the app forward

    // the window is on screen now: adopt the real backing scale (it may differ
    // from the main screen's) and cache the system traffic-light frames
    macos_apply_backing_scale(win);
    macos_traffic_cache(win);

    return win;
}

// destroys the window and releases every resource it owns
void ui_window_destroy(UiWindow* w) {
    if (!w) return;                                          // null guard

    if (w->cg_space) {                                       // drop the cached colorspace
        CGColorSpaceRelease(w->cg_space);
        w->cg_space = NULL;
    }

    if (w->ns_window) {
        MSG_void1(w->ns_window, OBJC_SEL("setDelegate:"), (id)nil);  // detach the delegate
        MSG_void0(w->ns_window, OBJC_SEL("close"));          // close the ns window
        MSG_void0(w->ns_window, OBJC_SEL("release"));        // we alloc'd it
        w->ns_window = NULL;
    }
    if (w->ns_view) {
        MSG_void0(w->ns_view, OBJC_SEL("release"));          // content view, we alloc'd it
        w->ns_view = NULL;
    }
    if (w->ns_delegate) {
        MSG_void0(w->ns_delegate, OBJC_SEL("release"));      // delegate, we alloc'd it
        w->ns_delegate = NULL;
    }
    w->ns_layer = NULL;                                      // borrowed from the view

    free_pixels(w);                                          // free the pixel buffer
    free(w->clipboard_text);                                 // free our clipboard copy
    free(w);                                                 // free the window struct
}

// updates the native window title
void ui_window_set_title(UiWindow* w, const char* t) {
    if (!w || !w->ns_window) return;                         // null guard
    id s = macos_nsstring_from_utf8(t ? t : "");             // utf-8 -> nsstring
    MSG_void1(w->ns_window, OBJC_SEL("setTitle:"), s);
    macos_set_process_name(t);                               // update process fallback if supported
    MSG_void0(s, OBJC_SEL("release"));
}

// stores a paint callback the window can invoke on redraw
void ui_window_set_paint_callback(UiWindow* w, UiPaintCallback cb, void* user) {
    if (!w) return;                                          // null guard
    w->paint_cb   = cb;
    w->paint_user = user;
}

// returns a pointer to the current framebuffer
uint32_t* ui_window_pixels(UiWindow* w) { return w ? w->pixels : NULL; }

// row pitch of the framebuffer in pixels; can exceed the window width
int ui_window_stride(UiWindow* w) {
    return w ? w->buf_w : 0;
}

// current window width in pixels
int ui_window_width (UiWindow* w)       { return w ? w->w : 0; }

// current window height in pixels
int ui_window_height(UiWindow* w)       { return w ? w->h : 0; }

// resizes the window's backing storage to new pixel dimensions
void ui_window_resize(UiWindow* w, int nw, int nh) {
    if (!w || nw <= 0 || nh <= 0) return;                    // ignore degenerate sizes
    if (nw == w->w && nh == w->h) return;                    // unchanged

    double s = w->ui_scale > 0.0 ? w->ui_scale : 1.0;        // device pixels per point
    w->w = nw; w->h = nh;                                    // record the new visible size
    w->point_w = (int)((double)nw / s + 0.5);                // cocoa wants points
    w->point_h = (int)((double)nh / s + 0.5);

    // the buffer already covers the new size: keep it. the presenter emits
    // a cgimage whose bytes-per-row is buf_w * 4, so the painter's row pitch
    // matches and the resize becomes a metadata-only update.
    if (nw > w->buf_w || nh > w->buf_h || !w->pixels) {
        int cap_w = nw * 3 / 2; if (cap_w < nw + 64) cap_w = nw + 64;
        int cap_h = nh * 3 / 2; if (cap_h < nh + 64) cap_h = nh + 64;
        free_pixels(w);                                      // drop the old buffer
        if (!alloc_pixels(w, cap_w, cap_h)) return;          // allocate the new one
    }

    if (w->ns_window) {
        SinterNSRect sz = { 0, 0, (double)w->point_w, (double)w->point_h };  // points
        MSG_set_size(w->ns_window, OBJC_SEL("setContentSize:"), sz);
    }

    if (w->paint_cb) w->paint_cb(w->paint_user, w->w, w->h); // notify the host
}

// most recent output timestamp the display link thread observed, in mach ticks
static volatile uint64_t g_last_vsync_mach = 0;

// mach ticks to seconds through the timebase ratio
static double mach_ticks_to_sec(uint64_t ticks) {
    static mach_timebase_info_data_t tb;                    // filled once
    if (tb.denom == 0) mach_timebase_info(&tb);
    return (double)ticks * (double)tb.numer / (double)tb.denom / 1e9;
}

// the display link callback: records the target output time, nothing else
static CVReturn vsync_callback(CVDisplayLinkRef dl, const CVTimeStamp* now,
                               const CVTimeStamp* out, CVOptionFlags flags,
                               CVOptionFlags* flags_out, void* user) {
    (void)dl; (void)now; (void)flags; (void)flags_out; (void)user;
    g_last_vsync_mach = out->hostTime;                      // output time in mach ticks
    return kCVReturnSuccess;
}

// display timing: the nominal refresh period from the display link
bool ui_window_display_timing(UiWindow* w, double* out_period, double* out_last_vsync) {
    (void)w;                                                // display, not window, scoped
    static CVDisplayLinkRef dl = NULL;                      // created on first use
    static bool tried = false;                              // create only once
    if (!tried) {
        tried = true;
        if (CVDisplayLinkCreateWithActiveCGDisplays(&dl) == kCVReturnSuccess &&
            dl) {
            CVDisplayLinkSetOutputCallback(dl, vsync_callback, NULL);
            CVDisplayLinkStart(dl);                         // clock starts ticking
        }
    }
    if (!dl) {                                              // headless: open loop
        *out_last_vsync = 0.0;
        return false;
    }

    CVTime t = CVDisplayLinkGetNominalOutputVideoRefreshPeriod(dl);
    if (t.flags & kCVTimeIsIndefinite) {                    // no nominal rate
        *out_last_vsync = 0.0;
        return false;
    }
    if (t.timeScale <= 0 || t.timeValue <= 0) {              // degenerate answer
        *out_last_vsync = 0.0;
        return false;
    }
    double period = (double)t.timeValue / (double)t.timeScale;
    if (period <= 0.005 || period > 0.100) {                // sanity gate
        *out_last_vsync = 0.0;
        return false;
    }
    *out_period = period;
    *out_last_vsync = 0.0;                                   // phase unknown until a callback
    uint64_t v = g_last_vsync_mach;                          // one aligned read
    if (v != 0) {
        // re-stamp the sample into the pacing clock's domain
        uint64_t now_mach = mach_absolute_time();
        double age = now_mach >= v ? mach_ticks_to_sec(now_mach - v)
                                   : -mach_ticks_to_sec(v - now_mach);
        *out_last_vsync = sinter_ui_monotonic_seconds() - age;
    }
    return true;
}

// blits only the given rects; we always refresh the whole surface
void ui_window_present_rects(UiWindow* w, const int* quads, int n) {
    (void)quads; (void)n;                                    // whole-surface refresh
    if (!w || !w->ns_layer || !w->pixels) return;            // nothing to present
    ui_metrics_present_begin();                                       // present stopwatch

    // coreanimation compares the identity of the contents object
    if (!w->cg_space) w->cg_space = CGColorSpaceCreateDeviceRGB();
    if (!w->cg_space) { ui_metrics_present_end(); return; }   // colorspace alloc failed

    CGDataProviderRef provider = CGDataProviderCreateWithData(
        NULL, w->pixels, (size_t)w->buf_w * (size_t)w->buf_h * 4, NULL);  // wrap the full buffer
    if (!provider) { ui_metrics_present_end(); return; }      // provider alloc failed

    // our pixels are aarrggbb stored as bytes b, g, r, a on little-endian machines
    CGBitmapInfo info = kCGImageAlphaFirst | kCGBitmapByteOrder32Little;

    CGImageRef img = CGImageCreate(
        w->w, w->h, 8, 32, (size_t)w->buf_w * 4,          // bytes-per-row follows the buffer pitch
        w->cg_space, info, provider, NULL, false, kCGRenderingIntentDefault);
    CGDataProviderRelease(provider);                     // the image holds its own reference
    if (!img) { ui_metrics_present_end(); return; }        // image creation failed

    MSG_void1(w->ns_layer, OBJC_SEL("setContents:"), (id)img);  // publish to the layer
    CGImageRelease(img);                                 // layer keeps its own reference
    ui_metrics_present_end();                                          // present stopwatch
}

// blits the current framebuffer to the window
void ui_window_present(UiWindow* w) {
    if (!w) return;                                          // null guard
    int q[4] = { 0, 0, w->w, w->h };                         // whole-window rect
    ui_window_present_rects(w, q, 1);
}

// true while the window has not been closed
bool ui_window_is_open(UiWindow* w) { return w && w->open; }

// marks the window as closed and hides it
void ui_window_close(UiWindow* w) {
    if (!w) return;                                          // null guard
    w->open = false;
    if (w->ns_window) MSG_void1(w->ns_window, OBJC_SEL("orderOut:"), (id)nil);  // hide the window
}

// true when the window manager reports us as maximized
bool ui_window_is_maximized(UiWindow* w) {
    if (!w || !w->ns_window) return false;                   // null guard
    return MSG_bool0(w->ns_window, OBJC_SEL("isZoomed")) ? true : false;  // nswindow zoomed state
}

// asks appkit to iconify the window
void ui_window_minimize(UiWindow* w) {
    if (!w || !w->ns_window) return;                         // null guard
    MSG_void1(w->ns_window, OBJC_SEL("miniaturize:"), (id)nil);  // ask appkit to minimize
}

// toggles between zoomed and normal via nswindow zoom
void ui_window_toggle_maximize(UiWindow* w) {
    if (!w || !w->ns_window) return;                         // null guard
    MSG_void1(w->ns_window, OBJC_SEL("zoom:"), (id)nil);     // toggle zoom state
}

// clamps the window to a minimum client size via content-size hints
void ui_window_set_min_size(UiWindow* w, int min_w, int min_h) {
    if (!w || min_w <= 0 || min_h <= 0) return;              // ignore degenerate requests
    w->min_w = min_w;
    w->min_h = min_h;
    if (w->ns_window) {
        double s = w->ui_scale > 0.0 ? w->ui_scale : 1.0;    // device pixels per point
        SinterNSRect sz = { 0, 0, (double)min_w / s, (double)min_h / s };  // floor in points
        MSG_set_size(w->ns_window, OBJC_SEL("setMinSize:"), sz);
    }
}

// delegates an interactive move to appkit
void ui_window_begin_drag(UiWindow* w) {
    if (!w || !w->ns_window) return;                         // null guard
    id app = MSG_id0(OBJC_CLS("NSApplication"), OBJC_SEL("sharedApplication"));
    id cur = MSG_id0(app, OBJC_SEL("currentEvent"));         // the mouse-down event
    if (!cur) return;                                        // nothing to anchor the drag

    // presses that land on the system traffic lights belong to the buttons;
    // starting a window drag here would swallow their click
    if (!w->traffic_valid) macos_traffic_cache(w);
    if (w->traffic_valid) {
        SinterNSPoint loc = ((SinterNSPoint (*)(id, SEL))objc_msgSend)(
            cur, OBJC_SEL("locationInWindow"));              // window coords, points
        for (int i = 0; i < 3; i++) {
            SinterNSRect r = w->traffic[i];
            if (loc.x >= r.x && loc.x < r.x + r.w &&
                loc.y >= r.y && loc.y < r.y + r.h)
                return;                                      // over a traffic-light button
        }
    }

    MSG_void1(w->ns_window, OBJC_SEL("performWindowDragWithEvent:"), cur);
}

// decorated windows have system resize handles; borderless resize comes from the event loop
void ui_window_begin_resize(UiWindow* w, const char* edge) {
    (void)w; (void)edge;                                     // no-op on this backend
}

// the system cursor is set by appkit for decorated windows
void ui_window_set_resize_cursor(UiWindow* w, const char* edge) {
    if (!w) return;
    w->cursor_edge = edge;

    id cursor = nil;
    if (!edge) {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("arrowCursor"));
    } else if (!strcmp(edge, "left") || !strcmp(edge, "right") || !strcmp(edge, "split-h")) {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("resizeLeftRightCursor"));
    } else if (!strcmp(edge, "top") || !strcmp(edge, "bottom") || !strcmp(edge, "split-v")) {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("resizeUpDownCursor"));
    } else if (!strcmp(edge, "top-left") || !strcmp(edge, "bottom-right")) {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("_windowResizeNorthWestSouthEastCursor"));
    } else if (!strcmp(edge, "top-right") || !strcmp(edge, "bottom-left")) {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("_windowResizeNorthEastSouthWestCursor"));
    } else {
        cursor = ((id (*)(id, SEL))objc_msgSend)(OBJC_CLS("NSCursor"), OBJC_SEL("arrowCursor"));
    }

    if (cursor) {
        ((void (*)(id, SEL))objc_msgSend)(cursor, OBJC_SEL("set"));
    }
}

// creates a frameless, floating popup window used for notifications
UiWindow* ui_window_create_popup(int x, int y, int w, int h, const char* title) {
    macos_setup_classes();                                   // build the runtime classes
    if (macos_init_app() < 0) return NULL;                   // need nsapplication running

    UiWindow* win = (UiWindow*)calloc(1, sizeof(UiWindow));  // zeroed window struct
    if (!win) return NULL;

    // device pixel density from the main screen; the caller passes ui pixels
    double scale = 1.0;
    id screen = MSG_id0(OBJC_CLS("NSScreen"), OBJC_SEL("mainScreen"));
    if (screen) {
        double f = MSG_double0(screen, OBJC_SEL("backingScaleFactor"));
        if (f > 0.0) scale = f;
    }

    win->decorated     = false;                              // no chrome
    win->is_popup      = true;                               // frameless notification
    win->open          = true;
    win->ui_scale      = scale;
    win->backing_scale = scale;
    win->point_w       = (int)((double)w / scale + 0.5);     // requested size in points
    win->point_h       = (int)((double)h / scale + 0.5);
    win->w             = w;                                  // buffer in device pixels
    win->h             = h;

    if (!alloc_pixels(win, w, h)) { free(win); return NULL; }  // allocate the bgra buffer

    SinterNSRect rect = { (double)x / scale, (double)y / scale,
                          (double)w / scale, (double)h / scale };  // requested placement, points
    id alloc = MSG_id0((id)g_win_cls, OBJC_SEL("alloc"));
    win->ns_window = MSG_init_window(alloc,
        OBJC_SEL("initWithContentRect:styleMask:backing:defer:"),
        rect, 0, NS_BACKING_BUFFERED, NO);                   // borderless popup
    if (!win->ns_window) { free_pixels(win); free(win); return NULL; }

    id ns_title = macos_nsstring_from_utf8(title ? title : "");  // may be empty
    MSG_void1(win->ns_window, OBJC_SEL("setTitle:"), ns_title);
    MSG_void0(ns_title, OBJC_SEL("release"));

    MSG_void_b(win->ns_window, OBJC_SEL("setOpaque:"), NO);  // transparent shell
    id clear = MSG_id0(OBJC_CLS("NSColor"), OBJC_SEL("clearColor"));
    MSG_void1(win->ns_window, OBJC_SEL("setBackgroundColor:"), clear);

    MSG_void_i(win->ns_window, OBJC_SEL("setLevel:"), NS_WINDOW_LEVEL_FLOATING);  // float above normal
    MSG_void_b(win->ns_window, OBJC_SEL("setHasShadow:"), NO);   // no drop shadow on notifications

    id valloc = MSG_id0((id)g_view_cls, OBJC_SEL("alloc"));
    win->ns_view = MSG_init_view(valloc, OBJC_SEL("initWithFrame:"), rect);  // content view
    MSG_void_b(win->ns_view, OBJC_SEL("setWantsLayer:"), YES);   // layer-backed
    MSG_void1(win->ns_window, OBJC_SEL("setContentView:"), win->ns_view);

    id dalloc = MSG_id0((id)g_delegate_cls, OBJC_SEL("alloc"));
    win->ns_delegate = MSG_id0(dalloc, OBJC_SEL("init"));    // window delegate
    objc_setAssociatedObject(win->ns_delegate, &kUiWindowKey, (id)win,
                             OBJC_ASSOCIATION_ASSIGN);       // weak back-pointer to the window
    MSG_void1(win->ns_window, OBJC_SEL("setDelegate:"), win->ns_delegate);
    MSG_void_b(win->ns_window, OBJC_SEL("setAcceptsMouseMovedEvents:"), YES);  // hover events

    win->ns_layer = MSG_id0(win->ns_view, OBJC_SEL("layer"));  // the backing calayer
    if (win->ns_layer) {
        id gravity = macos_nsstring_from_utf8("resize");     // stretch to fill
        MSG_void1(win->ns_layer, OBJC_SEL("setContentsGravity:"), gravity);
        MSG_void0(gravity, OBJC_SEL("release"));
        MSG_void_d(win->ns_layer, OBJC_SEL("setContentsScale:"), scale);  // 1:1 with device pixels
        MSG_void_b(win->ns_layer, OBJC_SEL("setOpaque:"), NO);   // layer keeps alpha

        CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();  // transparent layer background
        if (cs) {
            CGFloat comps[4] = { 0, 0, 0, 0 };               // rgba(0,0,0,0)
            CGColorRef cc = CGColorCreate(cs, comps);
            if (cc) {
                MSG_void1(win->ns_layer, OBJC_SEL("setBackgroundColor:"), (id)cc);
                CGColorRelease(cc);
            }
            CGColorSpaceRelease(cs);
        }
    }

    MSG_void1(win->ns_window, OBJC_SEL("orderFront:"), (id)nil);  // show without activating

    return win;
}

// moves a window to an absolute screen position
void ui_window_move(UiWindow* w, int x, int y) {
    if (!w || !w->ns_window) return;                         // null guard
    double s = w->ui_scale > 0.0 ? w->ui_scale : 1.0;        // device pixels per point
    SinterNSRect pt = { (double)x / s, (double)y / s, 0, 0 };  // top-left point in screen coords
    MSG_set_point(w->ns_window, OBJC_SEL("setFrameTopLeftPoint:"), pt);
}

// returns the monitor work area the window sits on
void ui_window_work_area(UiWindow* w, int* ox, int* oy, int* ow, int* oh) {
    // the answer is reported in ui pixels: cocoa points scaled by the density
    // the caller works in, so notification geometry stays consistent
    double s = (w && w->ui_scale > 0.0) ? w->ui_scale : 1.0;
    id screen = MSG_id0(OBJC_CLS("NSScreen"), OBJC_SEL("mainScreen"));  // primary screen
    if (screen) {
        SinterNSRect f;                                        // visible frame
        SinterNSRect full;                                     // full frame, for the height
#if defined(__x86_64__) && !defined(__arm64__)
        // x86_64 sysv returns structs larger than 16 bytes via a hidden pointer
        typedef void (*StretFn)(SinterNSRect*, id, SEL);       // (ret, self, sel)
        StretFn visible = (StretFn)objc_msgSend_stret;
        StretFn frame   = (StretFn)objc_msgSend_stret;
        visible(&f,    screen, OBJC_SEL("visibleFrame"));
        frame  (&full, screen, OBJC_SEL("frame"));
#else
        // arm64 uses a hidden x8 pointer
        f    = ((SinterNSRect (*)(id, SEL))objc_msgSend)(screen,
            OBJC_SEL("visibleFrame"));
        full = ((SinterNSRect (*)(id, SEL))objc_msgSend)(screen,
            OBJC_SEL("frame"));
#endif
        int screen_h = (int)(full.h * s + 0.5);              // nsscreen origin is bottom-left
        *ox = (int)(f.x * s + 0.5);                          // left edge of the work area
        *oy = screen_h - (int)((f.y + f.h) * s + 0.5);       // flip to top-left origin
        *ow = (int)(f.w * s + 0.5);                          // work area width
        *oh = (int)(f.h * s + 0.5);                          // work area height
        return;
    }
    // fallback: use the raw display bounds (already device pixels)
    CGRect b = CGDisplayBounds(CGMainDisplayID());           // main display rect
    *ox = (int)b.origin.x;
    *oy = (int)b.origin.y;
    *ow = (int)b.size.width;
    *oh = (int)b.size.height;
}

// forces an immediate repaint of the window
void ui_window_invalidate(UiWindow* w) {
    if (!w || !w->ns_view) return;                           // null guard
    MSG_void_b(w->ns_view, OBJC_SEL("setNeedsDisplay:"), YES);  // mark the view dirty
    if (w->paint_cb) w->paint_cb(w->paint_user, w->w, w->h); // and let the host redraw
}

// no-op on macos; resize sync is x11-only
void ui_window_sync_ack(UiWindow* w) { (void)w; }

// toggles the window between fullscreen and windowed
void ui_window_toggle_fullscreen(UiWindow* w) {
    if (!w || !w->ns_window) return;                     // null guard
    // appkit animates the transition itself and runs the standard fullscreen machinery
    MSG_void1(w->ns_window, OBJC_SEL("toggleFullScreen:"), (id)nil);
    // fullscreen is updated from NSWindow.styleMask in the resize delegate;
    // do not flip it optimistically before AppKit completes the transition.
}

// true when the window is currently fullscreen
bool ui_window_is_fullscreen(UiWindow* w) {
    return w && w->fullscreen;
}

// no-op on macos: hardware keyboards provide the text input
void ui_window_ime_show(UiWindow* w, bool show) {
    (void)w; (void)show;
}

// no-op on macos: hardware keyboards provide the text input
void ui_window_ime_sync(UiWindow* w, const char* text, int text_len,
                        int cursor_byte, int sel_byte, bool multiline) {
    (void)w; (void)text; (void)text_len;
    (void)cursor_byte; (void)sel_byte; (void)multiline;
}

#endif