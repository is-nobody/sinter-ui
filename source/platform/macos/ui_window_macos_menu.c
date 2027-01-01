// source/platform/macos/ui_window_macos_menu.c
// System menu bar bridge for the Sinter UI library: mirrors the menubar
// descriptor into the real NSMenu hierarchy so the menus live in the system
// menu bar (top of the screen) instead of the in-window titlebar strip.
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifdef __APPLE__

#include "ui_window_macos.h"
#include "ui_internal.h"                      // uicontext, uimenuitem
#include "ui_menu.h"                          // menu_fire_item_event on activation
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// lookup a class by name
#define OBJC_CLS(n)  ((id)objc_getClass(n))

// intern a selector
#define OBJC_SEL(n)  sel_registerName(n)

// msgSend casts (kept local; the other macos files own their copies)

// msgSend cast for id f()
#define MSG_id0(r, s)             ((id      (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for id f(id)
#define MSG_id1(r, s, a)          ((id      (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(a))

// msgSend cast for void f()
#define MSG_void0(r, s)           ((void    (*)(id, SEL))objc_msgSend)((id)(r), (SEL)(s))

// msgSend cast for void f(id)
#define MSG_void1(r, s, a)        ((void    (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(a))

// msgSend cast for void f(bool)
#define MSG_void_b(r, s, a)       ((void    (*)(id, SEL, BOOL))objc_msgSend)((id)(r), (SEL)(s), (BOOL)(a))

// msgSend cast for id f(id, SEL, id) — initWithTitle:
#define MSG_id_title(r, s, t)     ((id      (*)(id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(t))

// msgSend cast for id f(id, SEL, id, SEL, id) — initWithTitle:action:keyEquivalent:
#define MSG_id_item(r, s, t, a, k) \
    ((id      (*)(id, SEL, id, SEL, id))objc_msgSend)((id)(r), (SEL)(s), (id)(t), (SEL)(a), (id)(k))

// msgSend cast for id f(id, SEL, const void*) — valueWithPointer:
#define MSG_id_ptr(r, s, p)       ((id      (*)(id, SEL, const void*))objc_msgSend)((id)(r), (SEL)(s), (const void*)(p))

// msgSend cast for void f(unsigned long) — setKeyEquivalentModifierMask:
#define MSG_void_ul(r, s, a)      ((void    (*)(id, SEL, unsigned long))objc_msgSend)((id)(r), (SEL)(s), (unsigned long)(a))

// nseventmodifierflag values for key equivalents
#define MENU_MOD_CMD    (1UL << 20)
#define MENU_MOD_SHIFT  (1UL << 17)
#define MENU_MOD_OPTION (1UL << 19)
#define MENU_MOD_CTRL   (1UL << 18)

// associated-object keys on nsmenuitem: firing context and target item
static const char kMenuItemCtx;          // uicontext the event fires into
static const char kMenuItemItem;         // uimenuitem the event belongs to

// one shared action target, alive for the whole process
static id g_menu_target  = NULL;         // sintermenutarget instance
static id g_main_menu    = NULL;         // the nsmenu installed as the main menu
static uint64_t g_menu_hash = 0;         // fingerprint of title + mirrored descriptor
static bool g_has_user_menus = false;    // whether the app also has Sinter menubar menus
static UiContext* g_menu_ctx = NULL;     // context item actions fire into

// a menu item was activated: fire the same event the in-window menu would
static void sinter_menu_action(id self, SEL _cmd, id sender) {
    (void)self; (void)_cmd;
    UiContext* ctx = (UiContext*)objc_getAssociatedObject(sender, &kMenuItemCtx);
    const UiMenuItem* it = (const UiMenuItem*)objc_getAssociatedObject(sender, &kMenuItemItem);
    if (ctx && it) menu_fire_item_event(ctx, (UiMenuItem*)it);
}

// quit item: run the normal close handshake instead of killing the process
static void sinter_menu_quit(id self, SEL _cmd, id sender) {
    (void)self; (void)_cmd; (void)sender;
    if (!g_menu_ctx || !g_menu_ctx->window) return;          // no window to close
    UiWindow* w = g_menu_ctx->window;
    w->pending_set  = true;                                  // queue a close event
    w->pending.kind = UW_EV_CLOSE;
    w->open         = false;
}

// lazily build the action target class
static Class menu_target_class(void) {
    static Class cls = NULL;
    if (!cls) {
        cls = objc_allocateClassPair(objc_getClass("NSObject"), "SinterMenuTarget", 0);
        class_addMethod(cls, OBJC_SEL("sinterMenuAction:"),
                        (IMP)sinter_menu_action, "v@:@");    // item activation
        class_addMethod(cls, OBJC_SEL("sinterMenuQuit:"),
                        (IMP)sinter_menu_quit, "v@:@");      // app menu quit
        objc_registerClassPair(cls);
    }
    return cls;
}

// parse "ctrl+shift+alt+x"-style shortcut hints into a macos key equivalent.
// ctrl maps to command so shortcuts keep their windows/linux meaning
static bool menu_parse_shortcut(const char* s, id* out_equiv, unsigned long* out_mods) {
    *out_equiv = NULL;
    *out_mods  = 0;
    if (!s || !*s) return false;

    char buf[64];
    size_t n = strlen(s);
    if (n >= sizeof(buf)) return false;
    for (size_t i = 0; i < n; i++)                           // lowercase working copy
        buf[i] = (s[i] >= 'A' && s[i] <= 'Z') ? (char)(s[i] - 'A' + 'a') : s[i];
    buf[n] = 0;

    unsigned long mods = 0;
    char* save = NULL;
    char* tok = strtok_r(buf, "+", &save);                   // walk the modifiers
    char* key = NULL;
    while (tok) {
        if (!strcmp(tok, "ctrl") || !strcmp(tok, "control") || !strcmp(tok, "cmd") ||
            !strcmp(tok, "command") || !strcmp(tok, "mod") || !strcmp(tok, "meta"))
            mods |= MENU_MOD_CMD;                            // mac convention: cmd
        else if (!strcmp(tok, "shift")) mods |= MENU_MOD_SHIFT;
        else if (!strcmp(tok, "alt") || !strcmp(tok, "option")) mods |= MENU_MOD_OPTION;
        else if (!strcmp(tok, "super")) { /* no mac meaning: ignore */ }
        else key = tok;                                      // the key comes last
        tok = strtok_r(NULL, "+", &save);
    }
    if (!key || !key[0]) return false;                       // no key token
    if (key[1] != 0) {                                       // multi-char: only known names
        bool named =
            !strcmp(key, "enter") || !strcmp(key, "return") ||
            !strcmp(key, "tab")   || !strcmp(key, "esc")    ||
            !strcmp(key, "escape")|| !strcmp(key, "space");
        if (!named) return false;
    }
    if (!mods) return false;                                 // bare letters make no menu items

    char equiv[2] = { key[0], 0 };
    if (!strcmp(key, "enter") || !strcmp(key, "return")) equiv[0] = '\r';
    else if (!strcmp(key, "tab"))                        equiv[0] = '\t';
    else if (!strcmp(key, "esc") || !strcmp(key, "escape")) equiv[0] = 27;
    else if (!strcmp(key, "space"))                      equiv[0] = ' ';

    *out_equiv = macos_nsstring_from_utf8(equiv);            // caller releases
    *out_mods  = mods;
    return true;
}

// create an nsmenu with a title and manual item enabling
static id menu_with_title(const char* t) {
    id title = macos_nsstring_from_utf8(t ? t : "");
    id alloc = MSG_id0(OBJC_CLS("NSMenu"), OBJC_SEL("alloc"));
    id m = MSG_id_title(alloc, OBJC_SEL("initWithTitle:"), title);
    MSG_void0(title, OBJC_SEL("release"));
    MSG_void_b(m, OBJC_SEL("setAutoenablesItems:"), NO);     // always enabled
    return m;
}

// append one item to a menu and hand the reference back (caller releases)
static id menu_add_item(id menu, const char* title, SEL action,
                        id equiv, unsigned long mods) {
    id t = macos_nsstring_from_utf8(title ? title : "");
    id e = equiv ? equiv : macos_nsstring_from_utf8("");
    id alloc = MSG_id0(OBJC_CLS("NSMenuItem"), OBJC_SEL("alloc"));
    id item = MSG_id_item(alloc, OBJC_SEL("initWithTitle:action:keyEquivalent:"),
                          t, action, e);
    MSG_void0(t, OBJC_SEL("release"));
    if (!equiv) MSG_void0(e, OBJC_SEL("release"));
    if (mods) MSG_void_ul(item, OBJC_SEL("setKeyEquivalentModifierMask:"), mods);
    if (action) MSG_void1(item, OBJC_SEL("setTarget:"), g_menu_target);
    MSG_void1(menu, OBJC_SEL("addItem:"), item);             // menu retains it
    return item;                                             // caller owns one ref
}

// attach the firing context and item pointer to a menu item
static void menu_bind_item(id item, UiContext* ctx, const UiMenuItem* it) {
    id wrap = MSG_id_ptr(OBJC_CLS("NSValue"), OBJC_SEL("valueWithPointer:"), (const void*)it);
    objc_setAssociatedObject(item, &kMenuItemItem, wrap, OBJC_ASSOCIATION_RETAIN);
    objc_setAssociatedObject(item, &kMenuItemCtx, (id)ctx, OBJC_ASSOCIATION_ASSIGN);
}

// recursively mirror one level of the descriptor into an nsmenu
static void menu_mirror_items(UiContext* ctx, id menu,
                              const UiMenuItem* items, int count) {
    for (int i = 0; i < count; i++) {
        const UiMenuItem* it = &items[i];
        if (it->kind == MI_SEPARATOR) {
            id sep = MSG_id0(OBJC_CLS("NSMenuItem"), OBJC_SEL("separatorItem"));  // autoreleased
            MSG_void1(menu, OBJC_SEL("addItem:"), sep);
            continue;
        }
        if (!it->label || !it->label[0]) continue;           // unlabeled rows are invisible

        id equiv = NULL;
        unsigned long mods = 0;
        menu_parse_shortcut(it->shortcut, &equiv, &mods);    // optional

        id item = menu_add_item(menu, it->label, OBJC_SEL("sinterMenuAction:"),
                                equiv, mods);
        if (equiv) MSG_void0(equiv, OBJC_SEL("release"));
        menu_bind_item(item, ctx, it);

        if (it->submenu_count > 0 && it->submenu) {          // recurse into the submenu
            id sub = menu_with_title(it->label);
            menu_mirror_items(ctx, sub, it->submenu, it->submenu_count);
            MSG_void1(item, OBJC_SEL("setSubmenu:"), sub);   // item retains the submenu
            MSG_void0(sub, OBJC_SEL("release"));
        }
        MSG_void0(item, OBJC_SEL("release"));
    }
}

// fingerprint of the descriptor; cheap change detection so the system menu
// bar is not rebuilt when the app re-pushes an identical menubar every frame
static uint64_t menu_hash_items(const UiMenuItem* items, int count, uint64_t h) {
    for (int i = 0; i < count; i++) {
        const UiMenuItem* it = &items[i];
        h = h * 1099511628211ULL;                            // fnv-1a style mixing
        h ^= (uint64_t)it->kind + 1;
        if (it->kind == MI_SEPARATOR) continue;
        if (it->label) for (const char* c = it->label; *c; c++) { h ^= (uint8_t)*c; h *= 1099511628211ULL; }
        h ^= 0xFF;
        if (it->shortcut) for (const char* c = it->shortcut; *c; c++) { h ^= (uint8_t)*c; h *= 1099511628211ULL; }
        h ^= 0xFF;
        h ^= (uint64_t)it->submenu_count;
        if (it->submenu_count > 0 && it->submenu)
            h = menu_hash_items(it->submenu, it->submenu_count, h);
    }
    return h;
}

// build the native application menu.  Even without a user menubar, installing
// the first top-level item ourselves lets the app name come from ui.init's
// title instead of the executable name used by an unbundled binary.
static void macos_menubar_build(UiContext* ctx, bool include_user_menus) {
    if (!ctx) return;
    id app = MSG_id0(OBJC_CLS("NSApplication"), OBJC_SEL("sharedApplication"));
    if (!app) return;                                        // no app object yet

    g_menu_ctx = ctx;                                        // remember for menu actions

    int n = include_user_menus ? ui_menubar_top_count(ctx) : 0;
    const char* app_name = (ctx->title[0]) ? ctx->title : "Sinter UI";

    // include the title in the fingerprint so ui.set_title rebuilds the
    // application menu even when the user menubar descriptor is unchanged.
    uint64_t h = 1469598103934665603ULL;
    for (const char* c = app_name; *c; c++) { h ^= (uint8_t)*c; h *= 1099511628211ULL; }
    h ^= (uint64_t)n + (include_user_menus ? 0xA5A5A5A5ULL : 0x5A5A5A5AULL);
    for (int i = 0; i < n; i++) {
        const char* lbl = ui_menubar_top_label(ctx, i);
        if (lbl) for (const char* c = lbl; *c; c++) { h ^= (uint8_t)*c; h *= 1099511628211ULL; }
        h ^= 0xFF;
        const UiMenuItem* items = ui_menubar_top_items(ctx, i);
        int cnt = ui_menubar_top_item_count(ctx, i);
        h ^= (uint64_t)cnt + 0x9E3779B9ULL;
        if (items && cnt > 0) h = menu_hash_items(items, cnt, h);
    }

    if (g_main_menu && h == g_menu_hash) return;             // nothing changed

    if (!g_menu_target) {                                    // one target for the process
        id alloc = MSG_id0((id)menu_target_class(), OBJC_SEL("alloc"));
        g_menu_target = MSG_id0(alloc, OBJC_SEL("init"));    // retained forever
    }

    id root = menu_with_title("");                           // the main menu

    // standard app menu: the first top-level item controls the app's visible
    // name in the system menu bar; NSWindow.setTitle: alone does not do this.
    id app_item = menu_add_item(root, app_name, NULL, NULL, 0);
    id app_menu = menu_with_title(app_name);
    char quit_label[256];
    snprintf(quit_label, sizeof(quit_label), "Quit %s", app_name);
    id quit = menu_add_item(app_menu, quit_label, OBJC_SEL("sinterMenuQuit:"),
                            NULL, 0);
    id qe = macos_nsstring_from_utf8("q");                   // cmd+q
    MSG_void1(quit, OBJC_SEL("setKeyEquivalent:"), qe);
    MSG_void_ul(quit, OBJC_SEL("setKeyEquivalentModifierMask:"), MENU_MOD_CMD);
    MSG_void0(qe, OBJC_SEL("release"));
    MSG_void1(app_item, OBJC_SEL("setSubmenu:"), app_menu);  // appkit retains it
    MSG_void0(app_menu, OBJC_SEL("release"));
    MSG_void0(app_item, OBJC_SEL("release"));

    // every top-level descriptor menu becomes a system menu
    for (int i = 0; i < n; i++) {
        const char* lbl = ui_menubar_top_label(ctx, i);
        if (!lbl || !lbl[0]) continue;
        const UiMenuItem* items = ui_menubar_top_items(ctx, i);
        int cnt = ui_menubar_top_item_count(ctx, i);

        id top_item = menu_add_item(root, lbl, NULL, NULL, 0);
        id sub = menu_with_title(lbl);
        if (items && cnt > 0) menu_mirror_items(ctx, sub, items, cnt);
        MSG_void1(top_item, OBJC_SEL("setSubmenu:"), sub);
        MSG_void0(sub, OBJC_SEL("release"));
        MSG_void0(top_item, OBJC_SEL("release"));
    }

    MSG_void1(app, OBJC_SEL("setMainMenu:"), root);         // appkit retains the new menu
    if (g_main_menu) MSG_void0(g_main_menu, OBJC_SEL("release"));
    g_main_menu = root;                                      // we keep this ref
    g_menu_hash = h;
    g_has_user_menus = (n > 0);
}

// rebuild the system menu bar from the context's menubar descriptor.
void macos_menubar_sync(UiContext* ctx) {
    macos_menubar_build(ctx, true);
}

// when the Sinter menubar is removed, keep the application menu and its
// ui.init/ui.set_title name instead of reverting to the process executable.
void macos_menubar_clear(UiContext* ctx) {
    macos_menubar_build(ctx, false);
}

// true while the system menu bar is installed (drives cmd-key routing)
bool macos_menubar_active(void) {
    return g_has_user_menus;
}

#endif  // __APPLE__
