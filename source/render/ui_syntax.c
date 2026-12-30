// source/render/ui_syntax.c
// Syntax highlighting lexers for Sinter UI text areas
// https://github.com/is-nobody/sinter-ui
// MIT license

#include "ui_syntax.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// syntax palette (ARGB), like the UI_C_* colors
uint32_t syn_kind_color(int kind) {
    switch (kind) {
        case SK_KW:     return 0xFFC586C0u;   // keywords, preprocessor
        case SK_CONST:  return 0xFF569CD6u;   // constants, macros
        case SK_LIB:    return 0xFF4EC9B0u;   // libraries, scoped types
        case SK_TY:     return 0xFF4EC9B0u;   // types
        case SK_FN:     return 0xFFDCDCAAu;   // function calls
        case SK_ID:     return 0xFF9CDCFEu;   // identifiers
        case SK_VAR:    return 0xFF9CDCFEu;   // shell variables
        case SK_NUM:    return 0xFFB5CEA8u;   // numbers
        case SK_STR:    return 0xFFCE9178u;   // strings
        case SK_ESC:    return 0xFFD7BA7Du;   // escapes, format specifiers
        case SK_INTERP: return 0xFF4EC9B0u;   // {interpolation}, $expansion
        case SK_COM:    return 0xFF6A9955u;   // comments
        case SK_PP:     return 0xFFC586C0u;   // preprocessor lines
        case SK_OPT:    return 0xFF4EC9B0u;   // command options
        case SK_BAD:    return 0xFFF44747u;   // unterminated strings
        case SK_B0:     return 0xFFFFD700u;   // bracket depth 0
        case SK_B1:     return 0xFFDA70D6u;   // bracket depth 1
        case SK_B2:     return 0xFF179FFFu;   // bracket depth 2
        case SK_BU:     return 0xFFFF1212u;   // unmatched bracket
        default:        return 0xFFD4D4D4u;   // plain text
    }
}

// names
static int ieq(const char* a, int alen, const char* b) {
    int blen = (int)strlen(b);
    if (alen != blen) return 0;
    for (int i = 0; i < alen; i++)
        if (tolower((unsigned char)a[i]) != b[i]) return 0;
    return 1;
}

int syn_lang_from_name(const char* name, int len) {
    if (!name || len <= 0) return SYN_NONE;
    if (ieq(name, len, "sinter")) return SYN_SINTER;
    if (ieq(name, len, "shell") || ieq(name, len, "bash") || ieq(name, len, "sh") ||
        ieq(name, len, "zsh")) return SYN_SHELL;
    if (ieq(name, len, "c") || ieq(name, len, "h")) return SYN_C;
    if (ieq(name, len, "js") || ieq(name, len, "javascript") || ieq(name, len, "mjs") ||
        ieq(name, len, "cjs") || ieq(name, len, "node")) return SYN_JS;
    if (ieq(name, len, "ts") || ieq(name, len, "typescript") || ieq(name, len, "mts") || ieq(name, len, "cts")) return SYN_TS;
    if (ieq(name, len, "r")) return SYN_R;
    if (ieq(name, len, "php")) return SYN_PHP;
    if (ieq(name, len, "pl") || ieq(name, len, "perl") || ieq(name, len, "pm")) return SYN_PERL;
    if (ieq(name, len, "ps1") || ieq(name, len, "psm1") || ieq(name, len, "powershell") || ieq(name, len, "pwsh")) return SYN_POWERSHELL;
    if (ieq(name, len, "bat") || ieq(name, len, "cmd")) return SYN_BATCH;
    if (ieq(name, len, "fs") || ieq(name, len, "fsx") || ieq(name, len, "fsi") || ieq(name, len, "fsharp")) return SYN_FSHARP;
    if (ieq(name, len, "dart")) return SYN_DART;
    if (ieq(name, len, "kt") || ieq(name, len, "kts") || ieq(name, len, "kotlin")) return SYN_KOTLIN;
    if (ieq(name, len, "swift")) return SYN_SWIFT;
    if (ieq(name, len, "m") || ieq(name, len, "objc") || ieq(name, len, "objective-c")) return SYN_OBJC;
    if (ieq(name, len, "mm") || ieq(name, len, "objcpp") || ieq(name, len, "objc++") || ieq(name, len, "objective-c++")) return SYN_OBJCPP;
    if (ieq(name, len, "make") || ieq(name, len, "makefile") || ieq(name, len, "mk") || ieq(name, len, "mak")) return SYN_MAKE;
    if (ieq(name, len, "cmake")) return SYN_CMAKE;
    if (ieq(name, len, "hlsl") || ieq(name, len, "hlsli") || ieq(name, len, "fx") || ieq(name, len, "fxh")) return SYN_HLSL;
    if (ieq(name, len, "glsl") || ieq(name, len, "vert") || ieq(name, len, "frag") || ieq(name, len, "geom") ||
        ieq(name, len, "comp") || ieq(name, len, "tesc") || ieq(name, len, "tese")) return SYN_GLSL;
    if (ieq(name, len, "json") || ieq(name, len, "jsonc")) return SYN_JSON;
    if (ieq(name, len, "css")) return SYN_CSS;
    if (ieq(name, len, "html") || ieq(name, len, "htm") || ieq(name, len, "xhtml")) return SYN_HTML;
    if (ieq(name, len, "xml") || ieq(name, len, "xsd") || ieq(name, len, "xsl") || ieq(name, len, "svg")) return SYN_XML;
    if (ieq(name, len, "yaml") || ieq(name, len, "yml")) return SYN_YAML;
    if (ieq(name, len, "toml")) return SYN_TOML;
    if (ieq(name, len, "dockerfile") || ieq(name, len, "docker") || ieq(name, len, "containerfile")) return SYN_DOCKERFILE;
    if (ieq(name, len, "markdown") || ieq(name, len, "md")) return SYN_MARKDOWN;
    if (ieq(name, len, "py") || ieq(name, len, "python") || ieq(name, len, "python3")) return SYN_PY;
    if (ieq(name, len, "lua")) return SYN_LUA;
    if (ieq(name, len, "java")) return SYN_JAVA;
    if (ieq(name, len, "cs") || ieq(name, len, "csharp") || ieq(name, len, "c#")) return SYN_CSHARP;
    if (ieq(name, len, "go") || ieq(name, len, "golang")) return SYN_GO;
    if (ieq(name, len, "rs") || ieq(name, len, "rust")) return SYN_RUST;
    if (ieq(name, len, "rb") || ieq(name, len, "ruby")) return SYN_RUBY;
    if (ieq(name, len, "cu") || ieq(name, len, "cuh") || ieq(name, len, "cuda")) return SYN_CUDA;
    if (ieq(name, len, "cpp") || ieq(name, len, "c++") || ieq(name, len, "cc") ||
        ieq(name, len, "cxx") || ieq(name, len, "hpp") || ieq(name, len, "hh") ||
        ieq(name, len, "hxx")) return SYN_CPP;
    return SYN_NONE;
}

// char classes
static int is_word(int c)  { return isalnum(c) || c == '_'; }
static int is_ident0(int c){ return isalpha(c) || c == '_'; }
static int is_space(int c) { return c == ' ' || c == '\t' || c == '\v' || c == '\f' || c == '\r' || c == '\n'; }
static int is_dig(int c)   { return c >= '0' && c <= '9'; }
static int is_hex(int c)   { return isxdigit(c) != 0; }
static int is_oct(int c)   { return c >= '0' && c <= '7'; }
static int in_set(int c, const char* set) { return c != 0 && strchr(set, c) != NULL; }

static int in_list(const char* w, int n, const char* const* list, int count) {
    for (int i = 0; i < count; i++) {
        int l = (int)strlen(list[i]);
        if (l == n && memcmp(w, list[i], (size_t)n) == 0) return 1;
    }
    return 0;
}
#define IN(w, n, arr) in_list(w, n, arr, (int)(sizeof(arr) / sizeof(arr[0])))

// output
static void push_run(SynRunList* o, int kind, int s, int e) {
    if (o->n > 0) {
        SynRun* last = &o->v[o->n - 1];
        if (last->kind == kind && last->start + last->len == s) {
            last->len += e - s;
            return;
        }
    }
    if (o->n == o->cap) {
        int nc = o->cap ? o->cap * 2 : 64;
        SynRun* nv = (SynRun*)realloc(o->v, (size_t)nc * sizeof(SynRun));
        if (!nv) return;                  // OOM: drop the span, keep lexing
        o->v = nv;
        o->cap = nc;
    }
    o->v[o->n].start = s;
    o->v[o->n].len = e - s;
    o->v[o->n].kind = (uint8_t)kind;
    o->n++;
}

// emits [s, e) as kind; any gap before s is plain text
static void emit(SynRunList* o, int kind, int s, int e) {
    if (e <= s) return;
    if (s > o->cursor) push_run(o, SK_PLAIN, o->cursor, s);
    push_run(o, kind, s, e);
    o->cursor = e;
}

void syn_state_reset(SynState* st) { memset(st, 0, sizeof(*st)); }

void syn_runs_free(SynRunList* out) {
    free(out->v);
    out->v = NULL;
    out->n = out->cap = out->cursor = 0;
}

// brackets
// bracket(): openers get a depth color, matching closers pop it
static void bracket(SynRunList* o, SynState* st, int ch, int braces, int strict, int i) {
    int is_open = ch == '(' || ch == '[' || (braces && ch == '{');
    if (is_open) {
        int lvl = st->depth % 3;
        if (st->depth < SYN_STACK_MAX) {
            st->stack[st->depth++] = (uint8_t)(ch == '(' ? ')' : ch == '[' ? ']' : '}');
        }
        emit(o, SK_B0 + lvl, i, i + 1);
        return;
    }
    if (st->depth && st->stack[st->depth - 1] == ch) {
        st->depth--;
        emit(o, SK_B0 + st->depth % 3, i, i + 1);
        return;
    }
    if (strict) emit(o, SK_BU, i, i + 1);   // unmatched: flagged; else plain
}

// sinter
static const char* const SINTER_KW[]    = { "if", "else", "for", "in", "break", "continue", "return",
                                            "import", "as", "match", "case", "await" };
static const char* const SINTER_CONST[] = { "function", "true", "false", "none", "constant", "and", "or", "async" };
static const char* const SINTER_LIB[]   = { "os", "sys", "math", "string", "table", "random", "json", "xml", "csv",
                                            "base", "regex", "crypto", "zip", "network", "datetime", "ui" };

// is there a call '(' after optional spaces, starting at e
static int is_call(const char* s, int len, int e) {
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j < len && s[j] == '(';
}

// SINTER_NUMBER: \b\d+(\.\d+)?([eE][+-]?\d+)?\b, backtracking like the regex
static int exp_end(const char* s, int len, int p) {
    if (p < len && (s[p] == 'e' || s[p] == 'E')) {
        int q = p + 1;
        if (q < len && (s[q] == '+' || s[q] == '-')) q++;
        if (q < len && is_dig((unsigned char)s[q])) {
            while (q < len && is_dig((unsigned char)s[q])) q++;
            return q;
        }
    }
    return -1;
}
static int boundary(const char* s, int len, int p) {
    return p >= len || !is_word((unsigned char)s[p]);
}
static int sinter_number(const char* s, int len, int i) {
    if (i > 0 && is_word((unsigned char)s[i - 1])) return -1;
    int j = i;
    while (j < len && is_dig((unsigned char)s[j])) j++;
    int frac_end = -1;
    if (j < len && s[j] == '.' && j + 1 < len && is_dig((unsigned char)s[j + 1])) {
        int m = j + 1;
        while (m < len && is_dig((unsigned char)s[m])) m++;
        frac_end = m;
    }
    int bases[2] = { frac_end, j };
    for (int b = 0; b < 2; b++) {
        int base = bases[b];
        if (base < 0) continue;
        int e = exp_end(s, len, base);
        if (e >= 0 && boundary(s, len, e)) return e;
        if (boundary(s, len, base)) return base;
    }
    return -1;
}

// SINTER_INTERPOLATION at a '{'; returns end or -1
static int sinter_interp(const char* s, int len, int i) {
    int j = i + 1;
    if (j >= len || !is_ident0((unsigned char)s[j])) return -1;
    j++;
    while (j < len) {
        int c = (unsigned char)s[j];
        if (is_word(c) || is_space(c) || c == '+' || c == '-' || c == '*' || c == '/') j++;
        else break;
    }
    return (j < len && s[j] == '}') ? j + 1 : -1;
}

// string rule: an unescaped closing quote must exist on the line
static int unterminated(const char* s, int len, int start, int quote) {
    int i = start + 1;
    for (;;) {
        if (i >= len) return 1;
        int c = (unsigned char)s[i];
        if (c == quote) return 0;
        if (c == '\\') {
            if (i + 1 < len) { i += 2; continue; }
            return 0;
        }
        i++;
    }
}

static int lex_sinter_string(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;                  // string text not yet emitted starts here
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            seg = i;
            continue;
        }
        if (quote == '"' && c == '{') {
            int e = sinter_interp(s, len, i);
            if (e > 0) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_INTERP, i, e);
                i = e;
                seg = i;
                continue;
            }
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

static void lex_sinter(SynRunList* o, const char* s, int len, SynState* st) {
    if (len >= 2 && s[0] == '#' && s[1] == '!') { emit(o, SK_COM, 0, len); return; }
    int i = 0;
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '"' || ch == '\'') { i = lex_sinter_string(o, s, len, i, ch); continue; }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']') {
            bracket(o, st, ch, 0, 1, i);
            i++;
            continue;
        }
        if (is_dig(ch)) {
            int e = sinter_number(s, len, i);
            if (e > i) { emit(o, SK_NUM, i, e); i = e; continue; }
        } else if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            int kind;
            if (IN(s + i, e - i, SINTER_KW)) kind = SK_KW;
            else if (IN(s + i, e - i, SINTER_CONST)) kind = SK_CONST;
            else if (IN(s + i, e - i, SINTER_LIB)) kind = SK_LIB;
            else kind = is_call(s, len, e) ? SK_FN : SK_ID;
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// C / C++
static const char* const C_CONTROL[] = { "break", "case", "continue", "default", "do", "else", "for", "goto",
                                         "if", "return", "switch", "while" };
static const char* const CPP_CONTROL[] = { "catch", "try", "throw", "co_await", "co_return", "co_yield" };
static const char* const C_KEYWORDS[] = {
    "auto", "const", "enum", "extern", "inline", "register", "restrict", "sizeof", "static", "struct",
    "typedef", "union", "volatile", "alignas", "alignof", "static_assert", "thread_local", "typeof",
    "_Alignas", "_Alignof", "_Atomic", "_Generic", "_Noreturn", "_Static_assert", "_Thread_local",
    "char", "double", "float", "int", "long", "short", "signed", "unsigned", "void", "_Bool", "_Complex", "bool",
    "true", "false", "NULL"
};
static const char* const CPP_KEYWORDS[] = {
    "class", "namespace", "template", "typename", "using", "public", "private", "protected", "virtual",
    "override", "final", "explicit", "friend", "operator", "new", "delete", "this", "mutable", "noexcept",
    "constexpr", "consteval", "constinit", "decltype", "dynamic_cast", "static_cast", "const_cast",
    "reinterpret_cast", "export", "import", "module", "concept", "requires", "asm", "nullptr",
    "wchar_t", "char8_t", "char16_t", "char32_t"
};
static const char* const CPP_STD_TYPES[] = {
    "string", "string_view", "vector", "map", "set", "unordered_map", "unordered_set", "array", "pair",
    "tuple", "unique_ptr", "shared_ptr", "weak_ptr", "optional", "variant", "function", "span", "list",
    "deque", "queue", "stack"
};

static int all_caps(const char* w, int n) {
    if (n < 3 || !(w[0] >= 'A' && w[0] <= 'Z')) return 0;
    for (int i = 1; i < n; i++) {
        int c = (unsigned char)w[i];
        if (!((c >= 'A' && c <= 'Z') || is_dig(c) || c == '_')) return 0;
    }
    return 1;
}

// C_POINTER_DECL: ^\s*[*&]+\s*[A-Za-z_]\w*\s*([=;,)\[{(]|$)
// and C_NAME_DECL:          ^\s+[A-Za-z_]\w*\s*([=;,)\[{(]|$)
static int ends_decl(const char* s, int n, int p) {
    while (p < n && is_space((unsigned char)s[p])) p++;
    if (p >= n) return 1;
    return s[p] == '=' || s[p] == ';' || s[p] == ',' || s[p] == ')' ||
           s[p] == '[' || s[p] == '{' || s[p] == '(';
}
static int ident_end(const char* s, int n, int p) {
    if (p >= n || !is_ident0((unsigned char)s[p])) return -1;
    while (p < n && is_word((unsigned char)s[p])) p++;
    return p;
}
static int pointer_decl(const char* s, int n) {
    int p = 0;
    while (p < n && is_space((unsigned char)s[p])) p++;
    int stars = p;
    while (p < n && (s[p] == '*' || s[p] == '&')) p++;
    if (p == stars) return 0;
    while (p < n && is_space((unsigned char)s[p])) p++;
    int e = ident_end(s, n, p);
    return e >= 0 && ends_decl(s, n, e);
}
static int name_decl(const char* s, int n) {
    int p = 0;
    while (p < n && is_space((unsigned char)s[p])) p++;
    if (p == 0) return 0;
    int e = ident_end(s, n, p);
    return e >= 0 && ends_decl(s, n, e);
}
static int looks_like_type(const char* w, int wn, const char* after, int an) {
    if (!(w[0] >= 'A' && w[0] <= 'Z') || all_caps(w, wn)) return 0;
    return pointer_decl(after, an) || name_decl(after, an);
}

// C_CHAR: '(\\(x[0-9a-fA-F]+|[0-7]{1,3}|.)|[^'\\\n])'
static int c_char_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return -1;
    int r;
    if (s[p] == '\\') {
        int q = p + 1;
        if (q >= len) return -1;
        if (s[q] == 'x' && q + 1 < len && is_hex((unsigned char)s[q + 1])) {
            r = q + 1;
            while (r < len && is_hex((unsigned char)s[r])) r++;
        } else if (is_oct((unsigned char)s[q])) {
            r = q;
            for (int k = 0; k < 3 && r < len && is_oct((unsigned char)s[r]); k++) r++;
        } else {
            r = q + 1;
        }
    } else if (s[p] == '\'' || s[p] == '\\') {
        return -1;
    } else {
        r = p + 1;
    }
    return (r < len && s[r] == '\'') ? r + 1 : -1;
}

// C_ESCAPE at a backslash (the regex needs one char after it)
static int c_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    int c = (unsigned char)s[p];
    if (c == 'x' && p + 1 < len && is_hex((unsigned char)s[p + 1])) {
        int e = p + 1;
        while (e < len && is_hex((unsigned char)s[e])) e++;
        return e;
    }
    if (c == 'u' && p + 4 < len) {
        int ok = 1;
        for (int k = 1; k <= 4; k++) if (!is_hex((unsigned char)s[p + k])) ok = 0;
        if (ok) return p + 5;
    }
    if (c == 'U' && p + 8 < len) {
        int ok = 1;
        for (int k = 1; k <= 8; k++) if (!is_hex((unsigned char)s[p + k])) ok = 0;
        if (ok) return p + 9;
    }
    if (is_oct(c)) {
        int e = p;
        for (int k = 0; k < 3 && e < len && is_oct((unsigned char)s[e]); k++) e++;
        return e;
    }
    return p + 1;
}

// C_FORMAT: %(%|[-+ #0]*(\d+|\*)?(\.(\d+|\*))?(hh|h|ll|l|L|z|j|t)?[diouxXfFeEgGaAcspn]); returns end or -1
static int c_format_end(const char* s, int len, int i) {
    if (i + 1 < len && s[i + 1] == '%') return i + 2;
    int p = i + 1;
    while (p < len && in_set((unsigned char)s[p], "-+ #0")) p++;
    if (p < len && s[p] == '*') p++;
    else while (p < len && is_dig((unsigned char)s[p])) p++;
    if (p < len && s[p] == '.') {
        int q = p + 1;
        if (q < len && s[q] == '*') p = q + 1;
        else if (q < len && is_dig((unsigned char)s[q])) {
            p = q;
            while (p < len && is_dig((unsigned char)s[p])) p++;
        }
    }
    if (p + 1 < len && ((s[p] == 'h' && s[p + 1] == 'h') || (s[p] == 'l' && s[p + 1] == 'l'))) p += 2;
    else if (p < len && in_set((unsigned char)s[p], "hlLztj")) p++;
    if (p < len && in_set((unsigned char)s[p], "diouxXfFeEgGaAcspn")) return p + 1;
    return -1;
}

// C_NUMBER: hex | binary | decimal with optional exponent, then suffix [uUlLfFzZ]*
static int c_number_end(const char* s, int len, int i) {
    int p = i;
    int done = 0;
    if (s[p] == '0' && p + 2 < len && (s[p + 1] == 'x' || s[p + 1] == 'X') &&
        (is_hex((unsigned char)s[p + 2]) || s[p + 2] == '\'')) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '\'')) p++;
        done = 1;
    } else if (s[p] == '0' && p + 2 < len && (s[p + 1] == 'b' || s[p + 1] == 'B') &&
               (s[p + 2] == '0' || s[p + 2] == '1' || s[p + 2] == '\'')) {
        p += 2;
        while (p < len && (s[p] == '0' || s[p] == '1' || s[p] == '\'')) p++;
        done = 1;
    }
    if (!done) {
        if (is_dig((unsigned char)s[p])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '\'')) p++;
            if (p < len && s[p] == '.') p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '\'')) p++;
        } else {                                   // '.' followed by a digit
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '\'')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && in_set((unsigned char)s[p], "uUlLfFzZ")) p++;
    return p;
}

static int find2(const char* s, int len, int from, char a, char b) {
    for (int i = from; i + 1 < len; i++)
        if (s[i] == a && s[i + 1] == b) return i;
    return -1;
}

static int lex_c_string(SynRunList* o, const char* s, int len, int start) {
    if (unterminated(s, len, start, '"')) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = c_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == '%') {
            int e = c_format_end(s, len, i);
            if (e > i) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_ESC, i, e);
                i = e;
                seg = e;
                continue;
            }
        }
        if (c == '"') {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

static const char* const C_DECLARERS[]   = { "struct", "union", "enum" };
static const char* const CPP_DECLARERS[] = { "class", "namespace", "typename" };
static const char* const PP_INCLUDE[] = { "include", "include_next", "import" };
static const char* const PP_MACRO[]   = { "define", "undef", "ifdef", "ifndef" };

// CUDA C++ (lex_c with cpp == 2): qualifiers, vector types and the per-thread builtin variables
static const char* const CUDA_QUAL[]    = { "__constant__", "__device__", "__forceinline__", "__global__", "__host__",
                                            "__launch_bounds__", "__managed__", "__noinline__", "__restrict__",
                                            "__shared__", "__align__" };
static const char* const CUDA_TYPES[]   = { "dim3", "double2", "float2", "float3", "float4", "int2", "int3", "int4",
                                            "uint2", "uint3", "uint4" };
static const char* const CUDA_BUILTIN[] = { "blockDim", "blockIdx", "gridDim", "threadIdx", "warpSize" };

// is a kernel launch chevron "<<<" next, after optional blanks: kernel<<<grid, block>>>(args)
static int launch_follows(const char* s, int len, int e) {
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j + 2 < len && s[j] == '<' && s[j + 1] == '<' && s[j + 2] == '<';
}

// Objective-C (lex_c mode 3): message syntax, @-directives and Foundation names
static const char* const OBJC_CONST[] = { "NO", "Nil", "YES", "nil", "nonnull", "nullable", "self", "super", "__autoreleasing",
                                          "__block", "__strong", "__unsafe_unretained", "__weak", "_Nonnull", "_Nullable" };
static const char* const OBJC_TYPES[] = { "BOOL", "Class", "IMP", "SEL", "id", "instancetype" };

// HLSL (lex_c with cpp == 5): C-style syntax with shader keywords, resource types, intrinsics and semantics
static const char* const HLSL_CONTROL[]   = { "break", "case", "continue", "default", "discard", "do", "else", "for",
                                              "if", "return", "switch", "while" };
static const char* const HLSL_KEYWORDS[]  = { "const", "static", "inline", "uniform", "in", "out", "inout", "extern",
                                              "volatile", "shared", "groupshared", "precise", "centroid", "linear",
                                              "nointerpolation", "noperspective", "sample", "row_major", "column_major",
                                              "register", "packoffset", "typedef", "void", "true", "false", "unorm", "snorm",
                                              "technique", "technique10", "pass", "interface", "globallycoherent", "struct", "cbuffer", "tbuffer" };
static const char* const HLSL_DECLARERS[] = { "struct", "cbuffer", "tbuffer", "interface" };
static const char* const HLSL_TYPES[]     = { "matrix", "sampler", "sampler1D", "sampler2D", "sampler3D",
                                              "samplerCUBE", "SamplerState", "SamplerComparisonState", "Texture", "Texture1D",
                                              "Texture1DArray", "Texture2D", "Texture2DArray", "Texture2DMS", "Texture2DMSArray",
                                              "Texture3D", "TextureCube", "TextureCubeArray", "RWTexture1D", "RWTexture1DArray",
                                              "RWTexture2D", "RWTexture2DArray", "RWTexture3D", "Buffer", "RWBuffer",
                                              "ByteAddressBuffer", "RWByteAddressBuffer", "StructuredBuffer",
                                              "RWStructuredBuffer", "AppendStructuredBuffer", "ConsumeStructuredBuffer",
                                              "RasterizerOrderedBuffer", "RasterizerOrderedByteAddressBuffer",
                                              "RasterizerOrderedStructuredBuffer", "RasterizerOrderedTexture2D",
                                              "RasterizerOrderedTexture3D", "ConstantBuffer", "TextureBuffer",
                                              "InputPatch", "OutputPatch", "PointStream", "LineStream", "TriangleStream" };
static const char* const HLSL_INTRINSIC[] = { "abs", "acos", "all", "any", "asdouble", "asfloat", "asint", "asuint", "asin",
                                              "atan", "atan2", "ceil", "clamp", "cos", "cosh", "cross", "ddx", "ddy", "degrees",
                                              "determinant", "distance", "dot", "exp", "exp2", "f16tof32", "f32tof16", "floor",
                                              "fmod", "frac", "frexp", "fwidth", "isinf", "isnan", "ldexp", "length", "lerp",
                                              "log", "log10", "log2", "mad", "max", "min", "modf", "mul", 
                                              "normalize", "pow", "radians", "rcp", "reflect", "refract", "round", "rsqrt",
                                              "saturate", "sign", "sin", "sincos", "sinh", "smoothstep", "sqrt", "step", "tan",
                                              "tanh", "transpose", "trunc", "countbits", "firstbithigh", "firstbitlow",
                                              "reversebits", "faceforward", "GetDimensions", "Load", "Sample",
                                              "SampleBias", "SampleCmp", "SampleCmpLevelZero", "SampleGrad", "SampleLevel",
                                              "Gather", "GatherRed", "GatherGreen", "GatherBlue", "GatherAlpha", "GatherCmp",
                                              "Append", "Consume", "IncrementCounter", "DecrementCounter", "RestartStrip",
                                              "EmitVertex", "EmitPrimitive", "InterlockedAdd", "InterlockedAnd",
                                              "InterlockedCompareExchange", "InterlockedCompareStore", "InterlockedExchange",
                                              "InterlockedMax", "InterlockedMin", "InterlockedOr", "InterlockedXor",
                                              "GroupMemoryBarrier", "GroupMemoryBarrierWithGroupSync", "DeviceMemoryBarrier",
                                              "DeviceMemoryBarrierWithGroupSync", "AllMemoryBarrier",
                                              "AllMemoryBarrierWithGroupSync", "clip" };
static const char* const HLSL_SEMANTIC[]  = { "POSITION", "NORMAL", "TANGENT", "BINORMAL", "COLOR", "TEXCOORD",
                                              "BLENDINDICES", "BLENDWEIGHT", "PSIZE", "FOG", "DEPTH" };

// scalar, vector and matrix types: float, half, uint4, float3x4, min16float2
static int hlsl_type(const char* w, int n) {
    static const char* const base[] = { "float", "half", "double", "int", "uint", "bool", "dword", "min16float",
                                        "min10float", "min16int", "min12int", "min16uint" };
    for (int b = 0; b < (int)(sizeof(base) / sizeof(base[0])); b++) {
        int bl = (int)strlen(base[b]);
        if (n < bl || memcmp(w, base[b], (size_t)bl) != 0) continue;
        int p = bl;
        if (p == n) return 1;
        if (p < n && w[p] >= '1' && w[p] <= '4') {
            p++;
            if (p == n) return 1;
            if (p + 2 == n && w[p] == 'x' && w[p + 1] >= '1' && w[p + 1] <= '4') return 1;
        }
        return 0;
    }
    return 0;
}

// system values (SV_Target) and vertex semantics (TEXCOORD0): they name a pipeline slot, so they get the builtin color
static int hlsl_semantic(const char* w, int n) {
    if (n >= 3 && memcmp(w, "SV_", 3) == 0) return 1;
    int d = n;
    while (d > 0 && is_dig((unsigned char)w[d - 1])) d--;
    return IN(w, d, HLSL_SEMANTIC);
}

// GLSL (lex_c with cpp == 6): C-style syntax with GLSL qualifiers, vector/matrix and sampler types, gl_ builtins
static const char* const GLSL_CONTROL[]   = { "break", "case", "continue", "default", "discard", "do", "else", "for",
                                              "if", "return", "switch", "while" };
static const char* const GLSL_KEYWORDS[]  = { "const", "uniform", "in", "out", "inout", "buffer", "shared", "flat", "smooth",
                                              "noperspective", "centroid", "sample", "patch", "precision", "highp", "mediump",
                                              "lowp", "invariant", "precise", "coherent", "volatile", "restrict", "readonly",
                                              "writeonly", "attribute", "varying", "subroutine", "layout", "true", "false",
                                              "struct" };
static const char* const GLSL_DECLARERS[] = { "struct" };
static const char* const GLSL_SCALAR[]    = { "void", "bool", "int", "uint", "float", "double" };
static const char* const GLSL_RESOURCE[]  = { "sampler1D", "sampler2D", "sampler3D", "samplerCube", "sampler1DArray",
                                              "sampler2DArray", "samplerCubeArray", "sampler2DRect", "sampler2DMS",
                                              "sampler2DMSArray", "samplerBuffer", "sampler1DShadow", "sampler2DShadow",
                                              "samplerCubeShadow", "sampler2DArrayShadow", "image1D", "image2D", "image3D",
                                              "imageCube", "image1DArray", "image2DArray", "imageBuffer", "atomic_uint" };
static const char* const GLSL_INTRINSIC[] = { "radians", "degrees", "sin", "cos", "tan", "asin", "acos", "atan", "sinh",
                                              "cosh", "tanh", "pow", "exp", "log", "exp2", "log2", "sqrt", "inversesqrt",
                                              "abs", "sign", "floor", "trunc", "round", "roundEven", "ceil", "fract", "mod",
                                              "modf", "min", "max", "clamp", "mix", "step", "smoothstep", "isnan", "isinf",
                                              "floatBitsToInt", "floatBitsToUint", "intBitsToFloat", "uintBitsToFloat",
                                              "fma", "frexp", "ldexp", "length", "distance", "dot", "cross", "normalize",
                                              "faceforward", "reflect", "refract", "matrixCompMult", "outerProduct",
                                              "transpose", "determinant", "inverse", "lessThan", "lessThanEqual",
                                              "greaterThan", "greaterThanEqual", "equal", "notEqual", "any", "all", "not",
                                              "texture", "textureLod", "textureGrad", "textureOffset", "texelFetch",
                                              "textureSize", "textureGather", "texture2D", "imageLoad", "imageStore",
                                              "imageSize", "atomicAdd", "atomicMin", "atomicMax", "atomicAnd", "atomicOr",
                                              "atomicXor", "atomicExchange", "atomicCompSwap", "barrier", "memoryBarrier",
                                              "groupMemoryBarrier", "memoryBarrierShared", "dFdx", "dFdy", "fwidth",
                                              "emitVertex", "endPrimitive" };

// vec2..vec4, ivec/uvec/bvec/dvec, mat2..mat4, mat2x3, dmat4 ...
static int glsl_vec_mat(const char* w, int n) {
    static const char* const pre[] = { "dmat", "mat", "dvec", "ivec", "uvec", "bvec", "vec" };
    for (int b = 0; b < (int)(sizeof(pre) / sizeof(pre[0])); b++) {
        int pl = (int)strlen(pre[b]);
        if (n <= pl || memcmp(w, pre[b], (size_t)pl) != 0) continue;
        int p = pl;
        if (!(w[p] >= '2' && w[p] <= '4')) return 0;
        p++;
        if (p == n) return 1;
        if (p + 2 == n && w[p] == 'x' && w[p + 1] >= '2' && w[p + 1] <= '4' && pre[b][pl - 1] == 't') return 1;
        return 0;
    }
    return 0;
}

// sampler and image types, plus the integer (isampler, uimage) variants
static int glsl_resource(const char* w, int n) {
    if (IN(w, n, GLSL_RESOURCE)) return 1;
    if (n > 1 && (w[0] == 'i' || w[0] == 'u')) return IN(w + 1, n - 1, GLSL_RESOURCE);
    return 0;
}

static void lex_c(SynRunList* o, const char* s, int len, SynState* st, int cpp) {
    int i = 0;
    int declarer = 0;
    int hlsl = cpp == 5;                                // HLSL: its own keyword sets instead of C's
    int glsl = cpp == 6;                                // GLSL: likewise
    int is_cxx = cpp == 1 || cpp == 2 || cpp == 4;     // C++ keywords and scopes (4: Objective-C++)
    int is_objc = cpp == 3 || cpp == 4;                 // message syntax and @-directives (4: Objective-C++)
    int objc_line = is_objc && len >= 2 && (s[0] == '-' || s[0] == '+') && s[1] == ' ';   // - (void)foo:(int)x
    int objc_decl = objc_line;                 // the method name follows the return type's ')'
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else {
        // ^(\s*)(#\s*)([A-Za-z_]\w*)?
        int p = 0;
        while (p < len && is_space((unsigned char)s[p])) p++;
        if (p < len && s[p] == '#') {
            int hs = p + 1;
            while (hs < len && is_space((unsigned char)s[hs])) hs++;
            int de = hs;
            if (de < len && is_ident0((unsigned char)s[de])) {
                while (de < len && is_word((unsigned char)s[de])) de++;
            }
            emit(o, SK_PP, p, de);
            i = de;
            int dn = de - hs;
            if (dn > 0 && IN(s + hs, dn, PP_INCLUDE)) {
                // ^(\s*)(<[^>\n]*>|"[^"\n]*") on the rest of the line
                int q = i;
                while (q < len && is_space((unsigned char)s[q])) q++;
                if (q < len && s[q] == '<') {
                    int close = -1;
                    for (int k = q + 1; k < len; k++) if (s[k] == '>') { close = k; break; }
                    if (close >= 0) { emit(o, SK_STR, q, close + 1); i = close + 1; }
                } else if (q < len && s[q] == '"') {
                    int close = -1;
                    for (int k = q + 1; k < len; k++) if (s[k] == '"') { close = k; break; }
                    if (close >= 0) { emit(o, SK_STR, q, close + 1); i = close + 1; }
                }
            } else if (dn > 0 && IN(s + hs, dn, PP_MACRO)) {
                // ^(\s+)([A-Za-z_]\w*) on the rest of the line
                int q = i;
                while (q < len && is_space((unsigned char)s[q])) q++;
                if (q > i && q < len && is_ident0((unsigned char)s[q])) {
                    int ne = q;
                    while (ne < len && is_word((unsigned char)s[ne])) ne++;
                    emit(o, SK_CONST, q, ne);
                    i = ne;
                }
            }
        }
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) {
                emit(o, SK_COM, i, len);
                st->block = 1;
                return;
            }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '"') { i = lex_c_string(o, s, len, i); continue; }
        if (ch == '\'') {
            int e = c_char_end(s, len, i);
            if (e > 0) { emit(o, SK_STR, i, e); i = e; }
            else i++;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            i++;
            declarer = 0;
            continue;
        }
        if (is_objc && i == 0 && objc_line) {                              // the - or + of a method
            emit(o, SK_CONST, 0, 1);
            i = 1;
            continue;
        }
        if (is_objc && ch == '@' && i + 1 < len) {
            if (s[i + 1] == '"') { emit(o, SK_STR, i, i + 1); i++; continue; }   // @"NSString"
            if (is_ident0((unsigned char)s[i + 1])) {                             // @interface, @selector, @try
                int e = i + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_KW, i, e);
                i = e;
                continue;
            }
        }
        if (cpp == 2 && i + 2 < len && ((ch == '<' && s[i + 1] == '<' && s[i + 2] == '<') ||
                                         (ch == '>' && s[i + 1] == '>' && s[i + 2] == '>'))) {
            emit(o, SK_PP, i, i + 3);            // kernel launch chevrons <<<grid, block>>>
            i += 3;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = c_number_end(s, len, i);
            if (hlsl && e < len && (s[e] == 'h' || s[e] == 'H')) e++;   // half-precision suffix: 1.0h
            if (e > i) { emit(o, SK_NUM, i, e); i = e; continue; }
        } else if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            int wn = e - i;
            const char* w = s + i;
            int scoped = i >= 2 && s[i - 1] == ':' && s[i - 2] == ':';
            int kind;
            if (glsl ? IN(w, wn, GLSL_CONTROL) : hlsl ? IN(w, wn, HLSL_CONTROL) : (IN(w, wn, C_CONTROL) || ((is_cxx) && IN(w, wn, CPP_CONTROL)))) kind = SK_KW;
            else if (glsl ? IN(w, wn, GLSL_KEYWORDS) : hlsl ? IN(w, wn, HLSL_KEYWORDS) : (IN(w, wn, C_KEYWORDS) || ((is_cxx) && IN(w, wn, CPP_KEYWORDS)))) kind = SK_CONST;
            else if (is_objc && IN(w, wn, OBJC_CONST)) kind = SK_CONST;
            else if (is_objc && IN(w, wn, OBJC_TYPES)) kind = SK_TY;
            else if (cpp == 2 && IN(w, wn, CUDA_QUAL)) kind = SK_CONST;
            else if (cpp == 2 && IN(w, wn, CUDA_TYPES)) kind = SK_TY;
            else if (cpp == 2 && IN(w, wn, CUDA_BUILTIN)) kind = SK_LIB;
            else if (hlsl && hlsl_type(w, wn)) kind = SK_TY;
            else if (hlsl && IN(w, wn, HLSL_TYPES)) kind = SK_TY;
            else if (hlsl && (hlsl_semantic(w, wn) || IN(w, wn, HLSL_INTRINSIC))) kind = SK_LIB;
            else if (glsl && (glsl_vec_mat(w, wn) || IN(w, wn, GLSL_SCALAR) || glsl_resource(w, wn))) kind = SK_TY;
            else if (glsl && ((wn >= 3 && memcmp(w, "gl_", 3) == 0) || IN(w, wn, GLSL_INTRINSIC))) kind = SK_LIB;
            else if ((wn >= 2 && w[wn - 2] == '_' && w[wn - 1] == 't') || declarer) kind = SK_TY;
            else {
                int scope = 0;
                if (is_cxx) {
                    int k = e;
                    while (k < len && is_space((unsigned char)s[k])) k++;
                    scope = k + 1 < len && s[k] == ':' && s[k + 1] == ':';
                }
                int objc_sel = 0;
                if (is_objc) {
                    int k = e;
                    int colon = k < len && s[k] == ':' && !(k + 1 < len && s[k + 1] == ':');
                    int pv = i - 1;
                    while (pv >= 0 && is_space((unsigned char)s[pv])) pv--;
                    int prev = pv >= 0 ? (unsigned char)s[pv] : 0;
                    int in_top = st->depth > 0 ? st->stack[st->depth - 1] : 0;
                    if (colon && (objc_line || in_top == ')' || in_top == ']')) objc_sel = 1;   // setX:  [obj setX:v]
                    else if (objc_decl && prev == ')') objc_sel = 1;                          // - (void)foo
                    else if (!colon && in_top == ']' && (is_word(prev) || prev == ']' || prev == ')')) objc_sel = 1;   // [s length]
                }
                if (objc_sel) kind = SK_FN;
                else if (scope) kind = SK_LIB;
                else if (is_call(s, len, e) || (cpp == 2 && launch_follows(s, len, e))) kind = SK_FN;
                else if (is_objc && wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes: NSObject, NSString
                else if (scoped && ((w[0] >= 'A' && w[0] <= 'Z') || IN(w, wn, CPP_STD_TYPES))) kind = SK_TY;
                else if (looks_like_type(w, wn, s + e, len - e)) kind = SK_TY;
                else if (all_caps(w, wn)) kind = SK_CONST;
                else kind = SK_ID;
            }
            if (is_objc && objc_decl) {
                int pv = i - 1;
                while (pv >= 0 && is_space((unsigned char)s[pv])) pv--;
                if (pv >= 0 && s[pv] == ')') objc_decl = 0;
            }
            declarer = glsl ? IN(w, wn, GLSL_DECLARERS) : hlsl ? IN(w, wn, HLSL_DECLARERS) : (IN(w, wn, C_DECLARERS) || ((is_cxx) && IN(w, wn, CPP_DECLARERS)));
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// shell
static const char* const SHELL_KW[] = { "if", "then", "elif", "else", "fi", "for", "while", "until", "do", "done",
                                       "case", "esac", "in", "select", "function", "time", "coproc" };
static const char* const SHELL_CTL[] = { "return", "break", "continue", "exit" };
static const char* const SHELL_CMD_AFTER[] = { "if", "then", "elif", "else", "while", "until", "do", "time" };

static int shell_word_char(int c) {
    return !(is_space(c) || in_set(c, "\"'`$;|&<>(){}[]#\\=")) && c != 0;
}

// SHELL_EXPAND at '$'; returns end or -1
static int shell_expand_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return -1;
    int c = (unsigned char)s[p];
    if (c == '{') {
        for (int k = p + 1; k < len; k++) {
            if (s[k] == '}') return k + 1;
            if (s[k] == '\n') break;
        }
        return -1;
    }
    if (is_ident0(c)) return ident_end(s, len, p);
    if (is_dig(c) || in_set(c, "@*#?!$-")) return p + 1;
    return -1;
}

// SHELL_FLAG: --(?=\s|$) | --?[A-Za-z][\w.+-]*(=[^\s"'`;|&()<>]*)? ; returns end or -1
static int shell_flag_end(const char* s, int len, int i) {
    if (i + 1 < len && s[i + 1] == '-' && (i + 2 >= len || is_space((unsigned char)s[i + 2]))) return i + 2;
    int p = i + 1;
    if (p < len && s[p] == '-') p++;
    if (!(p < len && isalpha((unsigned char)s[p]))) return -1;
    p++;
    while (p < len && (is_word((unsigned char)s[p]) || s[p] == '.' || s[p] == '+' || s[p] == '-')) p++;
    if (p < len && s[p] == '=') {
        p++;
        while (p < len && !is_space((unsigned char)s[p]) && !in_set((unsigned char)s[p], "\"'`;|&()<>")) p++;
    }
    return p;
}

// SHELL_HEREDOC: <<(-?)\s*(['"]?)([A-Za-z_]\w*)\2 at i; returns end or -1
static int shell_heredoc(const char* s, int len, int i, int* dash, const char** tag, int* tag_len, int* quoted) {
    int p = i + 2;
    *dash = 0;
    if (p < len && s[p] == '-') { *dash = 1; p++; }
    while (p < len && is_space((unsigned char)s[p])) p++;
    int qc = 0;
    if (p < len && (s[p] == '\'' || s[p] == '"')) { qc = s[p]; p++; }
    *quoted = qc != 0;
    if (!(p < len && is_ident0((unsigned char)s[p]))) return -1;
    int ts = p;
    int te = ident_end(s, len, p);
    p = te;
    if (qc) {
        if (!(p < len && s[p] == qc)) return -1;
        p++;
    }
    *tag = s + ts;
    *tag_len = te - ts;
    return p;
}

// $(( ... )) at i: numbers, variables and operators are colored inside it; returns the end (the rest of the line when unclosed)
static int shell_arith(SynRunList* o, const char* s, int len, int i, SynState* st) {
    bracket(o, st, '(', 1, 0, i + 1);
    bracket(o, st, '(', 1, 0, i + 2);
    int p = i + 3;
    int depth = 0;
    while (p < len) {
        int c = (unsigned char)s[p];
        if (is_space(c)) { p++; continue; }
        if (c == '(') { bracket(o, st, '(', 1, 0, p); depth++; p++; continue; }
        if (c == ')') {
            if (depth == 0 && p + 1 < len && s[p + 1] == ')') {
                bracket(o, st, ')', 1, 0, p);
                bracket(o, st, ')', 1, 0, p + 1);
                return p + 2;
            }
            if (depth > 0) depth--;
            bracket(o, st, ')', 1, 0, p);
            p++;
            continue;
        }
        if (c == '$') {
            int e = shell_expand_end(s, len, p);
            if (e > p) { emit(o, SK_VAR, p, e); p = e; continue; }
        }
        if (is_dig(c)) {
            int e = p;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_NUM, p, e);
            p = e;
            continue;
        }
        if (is_ident0(c)) {
            int e = p;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_VAR, p, e);
            p = e;
            continue;
        }
        p++;
    }
    return len;
}
// shell string rule; returns the end offset
static int lex_shell_string(SynRunList* o, const char* s, int len, int start, int quote, int inside, SynState* st) {
    int seg = start;
    int i = inside ? start : start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (quote == '"') {
            if (c == '\\' && i + 1 < len) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_ESC, i, i + 2);
                i += 2;
                seg = i;
                continue;
            }
            if (c == '$') {
                int e = shell_expand_end(s, len, i);
                if (e > i) {
                    emit(o, SK_STR, seg, i);
                    emit(o, SK_INTERP, i, e);
                    i = e;
                    seg = i;
                    continue;
                }
            }
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            st->quote = 0;
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = (uint8_t)quote;
    return len;
}

// an unquoted heredoc body: $name, ${...} expansions and the escapes \$ \` \\ are colored
static void shell_heredoc_body(SynRunList* o, const char* s, int len) {
    int seg = 0;
    int i = 0;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len && in_set((unsigned char)s[i + 1], "$`\\")) {
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            seg = i;
            continue;
        }
        if (c == '$') {
            int e = shell_expand_end(s, len, i);
            if (e > i) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_INTERP, i, e);
                i = e;
                seg = e;
                continue;
            }
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
}
static void lex_shell(SynRunList* o, const char* s, int len, SynState* st) {
    if (st->heredoc) {
        int ts = 0;
        if (st->heredoc_dash) while (ts < len && s[ts] == '\t') ts++;
        int tl = len - ts;
        if (tl == st->heredoc_len && memcmp(s + ts, st->heredoc_tag, (size_t)tl) == 0) {
            st->heredoc = 0;
            emit(o, SK_PP, 0, len);
        } else {
            if (st->sh_quoted) emit(o, SK_STR, 0, len);
            else shell_heredoc_body(o, s, len);
        }
        return;
    }

    int i = 0;
    int command = !st->cont && !st->quote;
    if (st->block == 1) command = 1;                 // inside `...` a command starts
    int name_next = 0;
    int after_case = 0;
    st->cont = 0;
    if (st->quote) i = lex_shell_string(o, s, len, 0, st->quote, 1, st);

    while (i < len) {
        int ch = (unsigned char)s[i];
        int word_start = i == 0 || is_space((unsigned char)s[i - 1]) || in_set((unsigned char)s[i - 1], ";|&(");

        if (ch == '#' && word_start) { emit(o, SK_COM, i, len); return; }
        if (ch == '"' || ch == '\'') {
            i = lex_shell_string(o, s, len, i, ch, 0, st);
            command = 0;
            continue;
        }
        if (ch == '$' && i + 2 < len && s[i + 1] == '(' && s[i + 2] == '(') {   // $((arithmetic))
            i = shell_arith(o, s, len, i, st);
            command = 0;
            continue;
        }
        if (ch == '`') {                                 // `command substitution`
            emit(o, SK_INTERP, i, i + 1);
            st->block = st->block ? 0 : 1;
            command = st->block;
            i++;
            continue;
        }
        if (ch == '$') {
            int e = shell_expand_end(s, len, i);
            if (e > i) { emit(o, SK_VAR, i, e); i = e; command = 0; continue; }
            i++;
            continue;
        }
        if (ch == '\\') {
            if (i + 1 >= len) { st->cont = 1; i++; continue; }
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            command = 0;
            continue;
        }
        if (ch == '<' && i + 1 < len && s[i + 1] == '<' &&
            (i + 2 >= len || (s[i + 2] != '<' && s[i + 2] != '('))) {
            int dash = 0;
            const char* tag = NULL;
            int tag_len = 0;
            int quoted = 0;
            int e = shell_heredoc(s, len, i, &dash, &tag, &tag_len, &quoted);
            if (e > 0) {
                st->heredoc = 1;
                st->sh_quoted = (uint8_t)quoted;
                st->heredoc_dash = (uint8_t)dash;
                st->heredoc_len = (uint8_t)(tag_len < SYN_HEREDOC_MAX ? tag_len : SYN_HEREDOC_MAX - 1);
                memcpy(st->heredoc_tag, tag, st->heredoc_len);
                i = e;
                continue;
            }
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            int case_pattern = ch == ')' && !(st->depth && st->stack[st->depth - 1] == ')');
            bracket(o, st, ch, 1, 0, i);
            if (ch == ')' && st->sh_case == 1) st->sh_case = 2;   // the pattern list ends, the arm body starts
            if (ch == '(' || case_pattern) command = 1;
            else if (ch == '{') command = i + 1 >= len || is_space((unsigned char)s[i + 1]);
            else command = 0;
            i++;
            continue;
        }
        if (ch == ';' && i + 1 < len && s[i + 1] == ';' && st->sh_case == 2) {   // ;; ends a case arm
            st->sh_case = 1;
            command = 0;
            i += 2;
            continue;
        }
        if (ch == ';' || ch == '|' || (ch == '&' && !(i > 0 && (s[i - 1] == '>' || s[i - 1] == '<')))) {
            command = st->sh_case == 1 ? 0 : 1;
            i++;
            continue;
        }
        if (ch == '-' && (i == 0 || is_space((unsigned char)s[i - 1]))) {
            int e = shell_flag_end(s, len, i);
            if (e > i) { emit(o, SK_OPT, i, e); i = e; command = 0; continue; }
        }
        if (!shell_word_char(ch)) { i++; continue; }

        int e = i;
        while (e < len && shell_word_char((unsigned char)s[e])) e++;
        const char* w = s + i;
        int wn = e - i;
        int kind = -1;
        if (st->sh_case == 1 && !(wn == 4 && memcmp(w, "esac", 4) == 0)) {   // a case pattern: foo | bar)
            kind = SK_ID;
            command = 0;
        } else if (name_next) {
            kind = SK_FN;
            name_next = 0;
            command = 0;
        } else if (IN(w, wn, SHELL_KW) && (command || (wn == 2 && w[0] == 'i' && w[1] == 'n'))) {
            kind = SK_KW;
            if (wn == 4 && memcmp(w, "case", 4) == 0) after_case = 1;
            else if (wn == 2 && w[0] == 'i' && w[1] == 'n' && after_case) { st->sh_case = 1; after_case = 0; }
            if (wn == 4 && memcmp(w, "esac", 4) == 0) st->sh_case = 0;
            command = IN(w, wn, SHELL_CMD_AFTER);
            name_next = wn == 8 && memcmp(w, "function", 8) == 0;
        } else if (command && wn == 1 && w[0] == '!') {
            // a leading '!' keeps command position and gets no color
        } else if (command && e < len && s[e] == ')') {
            command = 0;
        } else if (command) {
            kind = (e < len && s[e] == '=') ? SK_VAR : IN(w, wn, SHELL_CTL) ? SK_KW : SK_FN;
            command = 0;
        } else {
            int digits = 1;
            for (int k = 0; k < wn; k++) if (!is_dig((unsigned char)w[k])) digits = 0;
            if (digits) kind = SK_NUM;
            command = 0;
        }
        if (kind >= 0) emit(o, kind, i, e);
        i = e;
    }
}

// JavaScript
static const char* const JS_KW[]      = { "break", "case", "catch", "continue", "default", "do", "else", "export",
                                          "finally", "for", "if", "import", "return", "switch", "throw", "try",
                                          "while", "with", "yield", "await", "debugger" };
static const char* const JS_DECL[]    = { "class", "const", "let", "var", "function", "extends", "static", "async",
                                          "new", "this", "super", "typeof", "instanceof", "in", "delete", "void",
                                          "true", "false", "null", "undefined", "NaN", "Infinity" };
static const char* const JS_LIB[]     = { "Math", "JSON", "Reflect", "Intl", "Atomics", "console", "window",
                                          "document", "globalThis", "process", "module", "exports" };
// words after which a '/' starts a regex instead of a division
static const char* const JS_VALUE_KW[] = { "return", "typeof", "instanceof", "in", "new", "delete", "void", "throw",
                                           "case", "do", "else", "yield", "await" };

static int js_ident0(int c) { return is_ident0(c) || c == '$'; }
static int js_word(int c)   { return is_word(c) || c == '$'; }

// JS_ESCAPE at a backslash: \xHH, \uHHHH, \u{...}, or one character; returns end
static int js_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    int c = (unsigned char)s[p];
    if (c == 'x' && p + 2 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2]))
        return p + 3;
    if (c == 'u') {
        if (p + 1 < len && s[p + 1] == '{') {
            for (int k = p + 2; k < len; k++) if (s[k] == '}') return k + 1;
            return p + 1;
        }
        if (p + 4 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2]) &&
            is_hex((unsigned char)s[p + 3]) && is_hex((unsigned char)s[p + 4]))
            return p + 5;
    }
    return p + 1;
}

// JS_NUMBER: 0x / 0o / 0b literals, decimals with '_' separators, exponent, BigInt suffix n
static int js_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXoObB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && s[p] == 'n') p++;
    return p;
}

// single or double quoted string: no interpolation, an unclosed one is flagged on its line
static int lex_js_string(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = js_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

// template text from i up to the closing backtick or a "${". A template may span lines, so an
// open one is remembered in st->quote ('`') and a "${" pushes a '$' marker that the matching '}' pops.
static int lex_js_template(SynRunList* o, const char* s, int len, int i, SynState* st) {
    int seg = i;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = js_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == '$' && i + 1 < len && s[i + 1] == '{' && st->depth < SYN_STACK_MAX) {
            emit(o, SK_STR, seg, i);
            emit(o, SK_INTERP, i, i + 2);
            st->stack[st->depth++] = '$';
            st->quote = 0;
            st->js_value = 0;
            return i + 2;
        }
        if (c == '`') {
            emit(o, SK_STR, seg, i + 1);
            st->quote = 0;
            st->js_value = 1;
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = '`';
    return len;
}

// JS_REGEX at a '/': body and flags. Returns the end, or -1 when no closing slash is on the line
// (then the '/' is taken as an operator). A '/' inside [...] does not end the literal.
static int js_regex_close(const char* s, int len, int i) {
    int in_class = 0;
    int p = i + 1;
    while (p < len) {
        int c = (unsigned char)s[p];
        if (c == '\\') { p += 2; continue; }
        if (c == '[') in_class = 1;
        else if (c == ']') in_class = 0;
        else if (c == '/' && !in_class) break;
        p++;
    }
    return p < len ? p : -1;
}

static int lex_js_regex(SynRunList* o, const char* s, int len, int i) {
    int close = js_regex_close(s, len, i);
    if (close < 0) return -1;
    int seg = i;
    int p = i + 1;
    while (p < close) {
        if (s[p] == '\\') {
            emit(o, SK_STR, seg, p);
            emit(o, SK_ESC, p, p + 2);
            p += 2;
            seg = p;
            continue;
        }
        p++;
    }
    emit(o, SK_STR, seg, close + 1);
    int e = close + 1;
    while (e < len && is_word((unsigned char)s[e])) e++;   // flags: g, i, m, s, u, y, d, v
    emit(o, SK_OPT, close + 1, e);
    return e;
}

// TypeScript (lex_js with ts == 1): declarations, modifiers, and type names
static const char* const TS_DECL[]  = { "abstract", "as", "declare", "implements", "infer", "interface", "is", "keyof",
                                        "namespace", "override", "private", "protected", "public", "readonly",
                                        "satisfies", "enum", "module" };
static const char* const TS_TYPES[] = { "any", "bigint", "boolean", "never", "number", "object", "string", "symbol",
                                        "unknown", "void" };

// "type" starts a type alias only when a name follows it ("type Pair = ..."); otherwise it is a plain name
static int ident_follows(const char* s, int len, int e) {
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j < len && is_ident0((unsigned char)s[j]);
}

static void lex_js(SynRunList* o, const char* s, int len, SynState* st, int ts) {
    int i = 0;
    int declarer = 0;                 // previous name was "class": this name is a type
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else if (st->quote == '`') {
        i = lex_js_template(o, s, len, 0, st);
        if (st->quote) return;
    } else if (len >= 2 && s[0] == '#' && s[1] == '!') {
        emit(o, SK_COM, 0, len);          // node shebang
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) {
                emit(o, SK_COM, i, len);
                st->block = 1;
                return;
            }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            i = lex_js_string(o, s, len, i, ch);
            st->js_value = 1;
            continue;
        }
        if (ch == '`') {
            emit(o, SK_STR, i, i + 1);
            i = lex_js_template(o, s, len, i + 1, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '}' && st->depth && st->stack[st->depth - 1] == '$') {
            // closes a "${" inside a template: back to template text
            st->depth--;
            emit(o, SK_INTERP, i, i + 1);
            i = lex_js_template(o, s, len, i + 1, st);
            if (st->quote) return;
            continue;
        }
        if (ts && ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // decorator: @Component
            int e = i + 1;
            while (e < len && (is_word((unsigned char)s[e]) || s[e] == '.')) e++;
            emit(o, SK_PP, i, e);
            i = e;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            st->js_value = ch == ')' || ch == ']' || ch == '}';   // after a value, '/' divides
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = js_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            st->js_value = 1;
            i = e;
            continue;
        }
        if (ch == '/' && !st->js_value) {
            int e = lex_js_regex(o, s, len, i);
            if (e > 0) {
                st->js_value = 1;
                i = e;
                continue;
            }
        }
        if (js_ident0(ch)) {
            int e = i;
            while (e < len && js_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            // a name right after '.' is a property: keywords and globals do not apply
            int prop = i > 0 && s[i - 1] == '.' && !(i >= 3 && s[i - 2] == '.' && s[i - 3] == '.');
            int was_decl = declarer;
            int call = is_call(s, len, e);
            int kind;
            declarer = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (IN(w, wn, JS_KW)) kind = SK_KW;
            else if (IN(w, wn, JS_DECL)) kind = SK_CONST;
            else if (ts && IN(w, wn, TS_DECL)) kind = SK_CONST;
            else if (ts && wn == 4 && memcmp(w, "type", 4) == 0 && ident_follows(s, len, e)) kind = SK_CONST;   // type Pair = ...
            else if (ts && IN(w, wn, TS_TYPES)) kind = SK_TY;
            else if (IN(w, wn, JS_LIB)) kind = SK_LIB;
            else if (was_decl) kind = SK_TY;
            else if (w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes, constructors
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            declarer = !prop && wn == 5 && memcmp(w, "class", 5) == 0;
            if (ts && !prop && ((wn == 9 && memcmp(w, "interface", 9) == 0) || (wn == 4 && memcmp(w, "enum", 4) == 0) ||
                                (wn == 9 && memcmp(w, "namespace", 9) == 0) || (wn == 6 && memcmp(w, "module", 6) == 0) ||
                                (wn == 4 && memcmp(w, "type", 4) == 0 && ident_follows(s, len, e))))
                declarer = 1;
            st->js_value = !(!prop && IN(w, wn, JS_VALUE_KW));
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        if ((ch == '+' || ch == '-') && i + 1 < len && s[i + 1] == ch) {
            i += 2;                        // ++ / -- keep the value state: "a++ / 2" divides
            continue;
        }
        if (!is_space(ch)) st->js_value = 0;   // operators, separators, '.', '#', etc.
        i++;
    }
}

// Python
static const char* const PY_KW[]    = { "if", "elif", "else", "for", "while", "break", "continue", "return", "try",
                                        "except", "finally", "raise", "with", "yield", "await", "pass", "assert",
                                        "import", "from", "as" };
static const char* const PY_DECL[]  = { "def", "class", "lambda", "global", "nonlocal", "del", "async", "in", "is",
                                        "not", "and", "or", "True", "False", "None" };
static const char* const PY_LIB[]   = { "os", "sys", "math", "re", "json", "typing", "collections", "itertools",
                                        "functools", "asyncio", "pathlib", "datetime", "logging", "subprocess",
                                        "dataclasses" };
static const char* const PY_TYPES[] = { "int", "float", "str", "bool", "bytes", "bytearray", "list", "dict", "set",
                                        "frozenset", "tuple", "complex", "object", "type", "range" };

// PY_NUMBER: 0x / 0o / 0b literals, decimals with '_' separators, exponent, imaginary suffix j
static int py_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXoObB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && (s[p] == 'j' || s[p] == 'J')) p++;
    return p;
}

// string prefixes: any of r, b, f, u in one or two letters (rb, Rf, ...)
static int py_prefix(const char* w, int n) {
    for (int k = 0; k < n; k++)
        if (!in_set((unsigned char)w[k], "rRbBfFuU")) return 0;
    return 1;
}

// f-string "{expr}" at '{': returns the end after the matching '}' on this line, or -1
static int py_interp_end(const char* s, int len, int i) {
    int d = 0;
    for (int k = i; k < len; k++) {
        if (s[k] == '{') d++;
        else if (s[k] == '}' && --d == 0) return k + 1;
    }
    return -1;
}

// body of a string, from i up to its closing quote(s). A triple-quoted string that is still open
// at the end of the line is remembered in st->quote and st->py_flags for the next line.
static int py_string_body(SynRunList* o, const char* s, int len, int i, int quote, int triple,
                          int raw, int fstr, SynState* st) {
    int seg = i;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            if (raw) { i += 2; continue; }        // raw: the backslash is text, but still shields a quote
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            seg = i;
            continue;
        }
        if (fstr && c == '{') {
            if (i + 1 < len && s[i + 1] == '{') { i += 2; continue; }   // "{{" is a literal brace
            int e = py_interp_end(s, len, i);
            if (e > 0) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_INTERP, i, e);
                i = e;
                seg = e;
                continue;
            }
        }
        if (c == quote) {
            if (!triple) {
                emit(o, SK_STR, seg, i + 1);
                st->quote = 0;
                return i + 1;
            }
            if (i + 2 < len && s[i + 1] == quote && s[i + 2] == quote) {
                emit(o, SK_STR, seg, i + 3);
                st->quote = 0;
                return i + 3;
            }
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    if (triple) {
        st->quote = (uint8_t)quote;
        st->py_flags = (uint8_t)((raw ? 1 : 0) | (fstr ? 2 : 0));
    }
    return len;
}

// a string starting at start (its prefix, if any); q0 is the first quote character
static int lex_py_string(SynRunList* o, const char* s, int len, int start, int q0, int raw, int fstr,
                         SynState* st) {
    int quote = (unsigned char)s[q0];
    int triple = q0 + 2 < len && s[q0 + 1] == quote && s[q0 + 2] == quote;
    int body = triple ? q0 + 3 : q0 + 1;
    if (!triple && unterminated(s, len, q0, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    emit(o, SK_STR, start, body);
    return py_string_body(o, s, len, body, quote, triple, raw, fstr, st);
}

static void lex_py(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;      // 1: the next name is a def, 2: it is a class
    int bol = 1;       // still before the first code character of the line (for decorators)
    if (st->quote) {   // a triple-quoted string from the line above
        i = py_string_body(o, s, len, 0, st->quote, 1, st->py_flags & 1, st->py_flags & 2, st);
        if (st->quote) return;
        bol = 0;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        if (ch == '"' || ch == '\'') {
            i = lex_py_string(o, s, len, i, i, 0, 0, st);
            if (st->quote) return;
            bol = 0;
            continue;
        }
        if (ch == '@' && bol) {           // decorator: @name or @pkg.name
            int e = i + 1;
            while (e < len && (is_word((unsigned char)s[e]) || s[e] == '.')) e++;
            emit(o, SK_PP, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            bol = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = py_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            if (wn <= 2 && e < len && (s[e] == '"' || s[e] == '\'') && py_prefix(w, wn)) {
                int raw = 0, fstr = 0;
                for (int k = 0; k < wn; k++) {
                    if (w[k] == 'r' || w[k] == 'R') raw = 1;
                    if (w[k] == 'f' || w[k] == 'F') fstr = 1;
                }
                i = lex_py_string(o, s, len, i, e, raw, fstr, st);
                if (st->quote) return;
                bol = 0;
                continue;
            }
            int prop = i > 0 && s[i - 1] == '.';       // obj.name: keywords and globals do not apply
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1) kind = SK_FN;           // def name
            else if (was == 2) kind = SK_TY;           // class name
            else if (IN(w, wn, PY_KW)) kind = SK_KW;
            else if (IN(w, wn, PY_DECL)) kind = SK_CONST;
            else if (IN(w, wn, PY_LIB)) kind = SK_LIB;
            else if (IN(w, wn, PY_TYPES)) kind = SK_TY;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes, exceptions
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop && wn == 3 && memcmp(w, "def", 3) == 0) decl = 1;
            else if (!prop && wn == 5 && memcmp(w, "class", 5) == 0) decl = 2;
            emit(o, kind, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (!is_space(ch)) bol = 0;
        i++;
    }
}

// Lua 5.1
static const char* const LUA_KW[]    = { "break", "do", "else", "elseif", "end", "for", "if", "repeat", "return",
                                         "then", "until", "while" };
static const char* const LUA_DECL[]  = { "and", "or", "not", "in", "function", "local", "nil", "true", "false" };
// 5.1 standard library tables (goto is not a 5.1 keyword, so it stays a plain name)
static const char* const LUA_LIB[]   = { "string", "table", "math", "io", "os", "coroutine", "debug", "package" };

// LUA_NUMBER: hex 0x..., or decimal with optional fraction and exponent (no suffixes in 5.1)
static int lua_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X')) {
        p += 2;
        while (p < len && is_hex((unsigned char)s[p])) p++;
        return p;
    }
    while (p < len && is_dig((unsigned char)s[p])) p++;
    if (p < len && s[p] == '.') {
        p++;
        while (p < len && is_dig((unsigned char)s[p])) p++;
    }
    int e = exp_end(s, len, p);
    if (e >= 0) p = e;
    return p;
}

// long bracket at s[p] == '[': returns its level (number of '='), or -1 when it is not one
static int lua_long_level(const char* s, int len, int p) {
    int q = p + 1, n = 0;
    while (q < len && s[q] == '=') { q++; n++; }
    return (q < len && s[q] == '[') ? n : -1;
}

// closing ]=]-style bracket of the given level, searched from 'from': returns the index after it, or -1
static int lua_long_close(const char* s, int len, int from, int level) {
    for (int k = from; k < len; k++) {
        if (s[k] != ']') continue;
        int q = k + 1, n = 0;
        while (q < len && s[q] == '=' && n < level) { q++; n++; }
        if (n == level && q < len && s[q] == ']') return q + 1;
    }
    return -1;
}

// short string: escapes \n, \\, \65 (up to 3 decimal digits), ...; an unclosed one is flagged on its line
static int lex_lua_string(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = i + 2;
            if (is_dig((unsigned char)s[i + 1])) {
                e = i + 1;
                for (int k = 0; k < 3 && e < len && is_dig((unsigned char)s[e]); k++) e++;
            }
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

static void lex_lua(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                       // 1: the next name is a function name
    if (st->lua_long) {                 // a long comment or string from the line above
        int end = lua_long_close(s, len, 0, st->lua_level);
        int kind = st->lua_long == 1 ? SK_COM : SK_STR;
        if (end < 0) { emit(o, kind, 0, len); return; }
        emit(o, kind, 0, end);
        st->lua_long = 0;
        i = end;
    } else if (len >= 2 && s[0] == '#' && s[1] == '!') {
        emit(o, SK_COM, 0, len);        // shebang line, skipped by the 5.1 interpreter
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '-' && i + 1 < len && s[i + 1] == '-') {
            if (i + 2 < len && s[i + 2] == '[') {
                int lvl = lua_long_level(s, len, i + 2);
                if (lvl >= 0) {
                    int end = lua_long_close(s, len, i + 4 + lvl, lvl);
                    if (end < 0) {
                        emit(o, SK_COM, i, len);
                        st->lua_long = 1;
                        st->lua_level = (uint8_t)lvl;
                        return;
                    }
                    emit(o, SK_COM, i, end);
                    i = end;
                    continue;
                }
            }
            emit(o, SK_COM, i, len);
            return;
        }
        if (ch == '"' || ch == '\'') {
            i = lex_lua_string(o, s, len, i, ch);
            continue;
        }
        if (ch == '[') {
            int lvl = lua_long_level(s, len, i);
            if (lvl >= 0) {
                int end = lua_long_close(s, len, i + 2 + lvl, lvl);
                if (end < 0) {
                    emit(o, SK_STR, i, len);
                    st->lua_long = 2;
                    st->lua_level = (uint8_t)lvl;
                    return;
                }
                emit(o, SK_STR, i, end);
                i = end;
                continue;
            }
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;                   // "function (" is anonymous: no name follows
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = lua_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            // after '.' or ':' a name is a field or method; ".." is concatenation, not a field
            int prop = (i > 0 && (s[i - 1] == '.' || s[i - 1] == ':')) && !(i >= 2 && s[i - 2] == '.');
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was) kind = SK_FN;
            else if (IN(w, wn, LUA_KW)) kind = SK_KW;
            else if (IN(w, wn, LUA_DECL)) kind = SK_CONST;
            else if (IN(w, wn, LUA_LIB)) kind = SK_LIB;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else if (call) kind = SK_FN;
            else kind = SK_ID;
            if (!prop && wn == 8 && memcmp(w, "function", 8) == 0) decl = 1;
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Java
static const char* const JAVA_KW[]    = { "assert", "break", "case", "catch", "continue", "default", "do", "else",
                                          "finally", "for", "goto", "if", "return", "switch", "throw", "try",
                                          "while", "import", "package" };
static const char* const JAVA_DECL[]  = { "abstract", "class", "enum", "extends", "final", "implements", "instanceof",
                                          "interface", "native", "new", "private", "protected", "public", "static",
                                          "strictfp", "super", "synchronized", "this", "throws", "transient",
                                          "volatile", "null", "true", "false" };
static const char* const JAVA_TYPES[] = { "boolean", "byte", "char", "double", "float", "int", "long", "short", "void" };
static const char* const JAVA_LIB[]   = { "java", "javax" };

// JAVA_NUMBER: hex, binary, decimal with '_' separators, fraction, exponent, and an L/F/D suffix
static int java_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X' || s[p + 1] == 'b' || s[p + 1] == 'B')) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && in_set((unsigned char)s[p], "lLfFdD")) p++;
    return p;
}

// JAVA_ESCAPE at a backslash: \n, \", octal \101, or \uXXXX (any number of u's); returns end
static int java_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'u') {
        while (p < len && s[p] == 'u') p++;
        if (p + 4 <= len && is_hex((unsigned char)s[p]) && is_hex((unsigned char)s[p + 1]) &&
            is_hex((unsigned char)s[p + 2]) && is_hex((unsigned char)s[p + 3]))
            return p + 4;
        return p;
    }
    if (is_oct((unsigned char)s[p])) {
        int e = p;
        for (int k = 0; k < 3 && e < len && is_oct((unsigned char)s[e]); k++) e++;
        return e;
    }
    return p + 1;
}

// string or char literal; an unclosed one is flagged on its line
static int lex_java_string(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = java_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

// text block body from i up to its closing """. An open one is kept in st->quote ('"') for the next line.
static int java_text_block(SynRunList* o, const char* s, int len, int i, SynState* st) {
    int seg = i;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = java_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == '"' && i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {
            emit(o, SK_STR, seg, i + 3);
            st->quote = 0;
            return i + 3;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = '"';
    return len;
}

static void lex_java(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int declarer = 0;                  // previous word was class/interface/enum: this name is a type
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else if (st->quote == '"') {     // a text block from the line above
        i = java_text_block(o, s, len, 0, st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) {
                emit(o, SK_COM, i, len);
                st->block = 1;
                return;
            }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '"' && i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {
            emit(o, SK_STR, i, i + 3);
            i = java_text_block(o, s, len, i + 3, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            i = lex_java_string(o, s, len, i, ch);
            continue;
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // annotation: @Override, @a.B
            int e = i + 1;
            while (e < len && (is_word((unsigned char)s[e]) || s[e] == '.')) e++;
            emit(o, SK_PP, i, e);
            i = e;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = java_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';       // obj.name: keywords and types do not apply
            int was = declarer;
            int call = is_call(s, len, e);
            int kind;
            declarer = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was) kind = SK_TY;
            else if (IN(w, wn, JAVA_KW)) kind = SK_KW;
            else if (IN(w, wn, JAVA_DECL)) kind = SK_CONST;
            else if (IN(w, wn, JAVA_TYPES)) kind = SK_TY;
            else if (IN(w, wn, JAVA_LIB)) kind = SK_LIB;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop && ((wn == 5 && memcmp(w, "class", 5) == 0) || (wn == 9 && memcmp(w, "interface", 9) == 0) ||
                          (wn == 4 && memcmp(w, "enum", 4) == 0)))
                declarer = 1;
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// C#
static const char* const CS_KW[]    = { "break", "case", "catch", "checked", "continue", "default", "do", "else",
                                        "finally", "fixed", "for", "foreach", "goto", "if", "lock", "return",
                                        "switch", "throw", "try", "unchecked", "using", "while", "yield", "await" };
static const char* const CS_DECL[]  = { "abstract", "as", "async", "base", "class", "const", "delegate", "enum", "event",
                                        "explicit", "extern", "false", "implicit", "in", "interface", "internal", "is",
                                        "namespace", "new", "null", "operator", "out", "override", "params", "private",
                                        "protected", "public", "readonly", "ref", "sealed", "sizeof", "stackalloc",
                                        "static", "struct", "this", "true", "typeof", "unsafe", "virtual", "volatile" };
static const char* const CS_TYPES[] = { "bool", "byte", "char", "decimal", "double", "float", "int", "long", "object",
                                        "sbyte", "short", "string", "uint", "ulong", "ushort", "void" };

// CS_NUMBER: hex, binary, decimal with '_' separators, fraction, exponent, and suffixes (u, l, f, d, m)
static int cs_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X' || s[p + 1] == 'b' || s[p + 1] == 'B')) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.' && p + 1 < len && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && in_set((unsigned char)s[p], "uUlLfFdDmM")) p++;
    return p;
}

// CS_ESCAPE at a backslash: \n, \", \x41 (1 to 4 hex digits), \u0041, \U00000041; returns end
static int cs_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    int c = (unsigned char)s[p];
    int want = c == 'u' ? 4 : c == 'U' ? 8 : 0;
    if (want) {
        for (int k = 1; k <= want; k++)
            if (p + k >= len || !is_hex((unsigned char)s[p + k])) return p + 1;
        return p + 1 + want;
    }
    if (c == 'x') {
        int e = p + 1;
        for (int k = 0; k < 4 && e < len && is_hex((unsigned char)s[e]); k++) e++;
        return e;
    }
    return p + 1;
}

// regular "..." or '...' literal; an unclosed one is flagged on its line
static int lex_cs_quoted(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = cs_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

// body of a verbatim (mode 1), raw (mode 2, closed by a run of 'level' quotes) or interpolated
// ($"...", mode 0) string, from i. Multi-line ones stay open in the st->cs_* fields.
static int cs_string_body(SynRunList* o, const char* s, int len, int i, int mode, int interp, int level,
                          SynState* st) {
    int seg = i;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (mode == 0 && c == '\\' && i + 1 < len) {
            int e = cs_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (interp && c == '{') {
            if (i + 1 < len && s[i + 1] == '{') { i += 2; continue; }   // "{{" is a literal brace
            int e = py_interp_end(s, len, i);
            if (e > 0) {
                emit(o, SK_STR, seg, i);
                emit(o, SK_INTERP, i, e);
                i = e;
                seg = e;
                continue;
            }
        }
        if (c == '"') {
            if (mode == 1 && i + 1 < len && s[i + 1] == '"') { i += 2; continue; }   // "" is one quote
            if (mode == 2) {
                int n = 0;
                while (i + n < len && s[i + n] == '"') n++;
                if (n >= level) {
                    emit(o, SK_STR, seg, i + level);
                    st->cs_str = 0;
                    return i + level;
                }
                i += n;
                continue;
            }
            emit(o, SK_STR, seg, i + 1);
            st->cs_str = 0;
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    if (mode) {
        st->cs_str = (uint8_t)mode;
        st->cs_interp = (uint8_t)interp;
        st->cs_level = (uint8_t)level;
    }
    return len;
}

static void lex_cs(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;      // 1: the next name is a type, 2: a namespace
    int bol = 1;       // only blanks so far on this line (for #directives)
    int after_new = 0; // the previous name was "new": a call after it builds a type
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else if (st->cs_str) {           // a verbatim or raw string from the line above
        i = cs_string_body(o, s, len, 0, st->cs_str, st->cs_interp, st->cs_level, st);
        if (st->cs_str) return;
        bol = 0;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) {
                emit(o, SK_COM, i, len);
                st->block = 1;
                return;
            }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '#' && bol) {        // #region, #if, #pragma ...
            emit(o, SK_PP, i, len);      // the whole directive line, e.g. "#region Name"
            return;
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // @class: a plain name
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_ID, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (ch == '@' || ch == '$') {  // @"", $"", $@"" and @$"": verbatim and/or interpolated
            int p = i, verb = 0, interp = 0;
            while (p < len && p < i + 2 && (s[p] == '@' || s[p] == '$')) {
                if (s[p] == '@') verb = 1;
                else interp = 1;
                p++;
            }
            if (p > i && p < len && s[p] == '"') {
                emit(o, SK_STR, i, p + 1);
                i = cs_string_body(o, s, len, p + 1, verb ? 1 : 0, interp, 0, st);
                if (st->cs_str) return;
                bol = 0;
                continue;
            }
        }
        if (ch == '"' && i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {   // raw """ string
            int n = 0;
            while (i + n < len && s[i + n] == '"') n++;
            emit(o, SK_STR, i, i + n);
            i = cs_string_body(o, s, len, i + n, 2, 0, n, st);
            if (st->cs_str) return;
            bol = 0;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            i = lex_cs_quoted(o, s, len, i, ch);
            bol = 0;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            bol = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = cs_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';          // obj.name: keywords and types do not apply
            int was = decl;
            int was_new = after_new;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            after_new = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1) kind = SK_TY;              // class, struct, interface, enum names
            else if (was == 2) kind = SK_LIB;             // namespace names
            else if (IN(w, wn, CS_KW)) kind = SK_KW;
            else if (IN(w, wn, CS_DECL)) kind = SK_CONST;
            else if (IN(w, wn, CS_TYPES)) kind = SK_TY;
            else if (call) kind = was_new ? SK_TY : SK_FN;   // Run(...) is a method; new Foo(...) builds a type
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // types, Console
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 5 && memcmp(w, "class", 5) == 0) decl = 1;
                else if (wn == 6 && memcmp(w, "struct", 6) == 0) decl = 1;
                else if (wn == 9 && memcmp(w, "interface", 9) == 0) decl = 1;
                else if (wn == 4 && memcmp(w, "enum", 4) == 0) decl = 1;
                else if (wn == 9 && memcmp(w, "namespace", 9) == 0) decl = 2;
                else if (wn == 3 && memcmp(w, "new", 3) == 0) after_new = 1;
            }
            emit(o, kind, i, e);
            i = e;
            bol = 0;
            continue;
        }
        if (!is_space(ch)) bol = 0;
        i++;
    }
}

// Go
static const char* const GO_KW[]    = { "break", "case", "continue", "default", "defer", "else", "fallthrough", "for",
                                        "go", "goto", "if", "range", "return", "select", "switch" };
static const char* const GO_DECL[]  = { "chan", "const", "func", "import", "interface", "map", "package", "struct",
                                        "type", "var", "true", "false", "iota", "nil" };
static const char* const GO_TYPES[] = { "any", "bool", "byte", "complex64", "complex128", "error", "float32", "float64",
                                        "int", "int8", "int16", "int32", "int64", "rune", "string", "uint", "uint8",
                                        "uint16", "uint32", "uint64", "uintptr" };
// standard packages: "fmt.Println" colors fmt as a library
static const char* const GO_LIB[]   = { "bufio", "bytes", "context", "errors", "filepath", "fmt", "http", "io", "json",
                                        "log", "math", "net", "os", "path", "reflect", "regexp", "sort", "strconv",
                                        "strings", "sync", "testing", "time", "unicode" };

// GO_NUMBER: 0x hex (with hex floats 0x1p-2), 0b, 0o, decimal with fraction and exponent, '_' separators, i suffix
static int go_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X')) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        if (p < len && (s[p] == 'p' || s[p] == 'P')) {
            p++;
            if (p < len && (s[p] == '+' || s[p] == '-')) p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
    } else if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "bBoO")) {
        p += 2;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && s[p] == 'i') p++;
    return p;
}

// GO_ESCAPE at a backslash: \n, \x41, \u00e9, \U0001F600, octal \101; returns end
static int go_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    int c = (unsigned char)s[p];
    int hex = c == 'x' ? 2 : c == 'u' ? 4 : c == 'U' ? 8 : 0;
    if (hex) {
        for (int k = 1; k <= hex; k++)
            if (p + k >= len || !is_hex((unsigned char)s[p + k])) return p + 1;
        return p + 1 + hex;
    }
    if (is_oct(c)) {
        int e = p;
        for (int k = 0; k < 3 && e < len && is_oct((unsigned char)s[e]); k++) e++;
        return e;
    }
    return p + 1;
}

// interpreted "..." string or rune 'x' literal on one line; an unclosed one is flagged
static int lex_go_quoted(SynRunList* o, const char* s, int len, int start, int quote) {
    if (unterminated(s, len, start, quote)) {
        emit(o, SK_BAD, start, len);
        return len;
    }
    int seg = start;
    int i = start + 1;
    while (i < len) {
        int c = (unsigned char)s[i];
        if (c == '\\' && i + 1 < len) {
            int e = go_escape_end(s, len, i);
            emit(o, SK_STR, seg, i);
            emit(o, SK_ESC, i, e);
            i = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, i + 1);
            return i + 1;
        }
        i++;
    }
    emit(o, SK_STR, seg, len);
    return len;
}

// raw `...` string: no escapes, may span lines. Searched from 'from'; the span starts at 'seg'.
// An open one is kept in st->quote ('`') for the next line.
static int go_raw_body(SynRunList* o, const char* s, int len, int seg, int from, SynState* st) {
    for (int k = from; k < len; k++) {
        if (s[k] == '`') {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
    }
    emit(o, SK_STR, seg, len);
    st->quote = '`';
    return len;
}

static void lex_go(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                      // 1: the next name is a function, 2: a type
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else if (st->quote == '`') {     // a raw string from the line above
        i = go_raw_body(o, s, len, 0, 0, st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) {
                emit(o, SK_COM, i, len);
                st->block = 1;
                return;
            }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '`') {
            i = go_raw_body(o, s, len, i, i + 1, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            i = lex_go_quoted(o, s, len, i, ch);
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;                  // "func (" is a receiver, the name follows its ')'
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = go_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            // a name after '.' is a field, method or package member; "..." (variadic) is not a field
            int prop = i > 0 && s[i - 1] == '.' && !(i >= 3 && s[i - 2] == '.' && s[i - 3] == '.');
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (IN(w, wn, GO_KW)) kind = SK_KW;
            else if (IN(w, wn, GO_DECL)) kind = SK_CONST;
            else if (IN(w, wn, GO_TYPES)) kind = SK_TY;
            else if (IN(w, wn, GO_LIB)) kind = SK_LIB;
            else if (call) kind = SK_FN;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // Thing{...}, exported types
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 4 && memcmp(w, "func", 4) == 0) decl = 1;
                else if (wn == 4 && memcmp(w, "type", 4) == 0) decl = 2;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Rust
static const char* const RS_KW[]    = { "async", "await", "break", "continue", "else", "for", "if", "in", "loop",
                                        "match", "return", "while" };
static const char* const RS_DECL[]  = { "as", "const", "crate", "dyn", "enum", "extern", "false", "fn", "impl", "let",
                                        "mod", "move", "mut", "pub", "ref", "self", "Self", "static", "struct", "super",
                                        "trait", "true", "type", "unsafe", "use", "where" };
static const char* const RS_TYPES[] = { "bool", "char", "str", "f32", "f64", "i8", "i16", "i32", "i64", "i128", "isize",
                                        "u8", "u16", "u32", "u64", "u128", "usize" };
// crate roots: "std::collections" colors std as a library
static const char* const RS_LIB[]   = { "alloc", "core", "std" };

// RS_NUMBER: 0x / 0o / 0b literals, decimal with '_', a fraction only when a digit follows the '.'
// (so 0..n is a range), exponent, then a type suffix such as u8, i64, f32, usize
static int rs_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXoObB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && is_word((unsigned char)s[p])) p++;
    return p;
}

// RS_ESCAPE at a backslash: \n, \x41, \u{1F600}; returns end
static int rs_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'x' && p + 2 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2]))
        return p + 3;
    if (s[p] == 'u' && p + 1 < len && s[p + 1] == '{') {
        for (int k = p + 2; k < len; k++) if (s[k] == '}') return k + 1;
        return p + 1;
    }
    return p + 1;
}

// char literal starting at the quote s[i]: returns its end, or -1 when it is not one (a lifetime, say)
static int rs_char_end(const char* s, int len, int i) {
    if (i + 1 >= len) return -1;
    if (s[i + 1] == '\\') {
        int e = rs_escape_end(s, len, i + 1);
        return (e < len && s[e] == '\'') ? e + 1 : -1;
    }
    if (s[i + 1] == '\'') return -1;
    int c = (unsigned char)s[i + 1];
    int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 1;   // UTF-8 length
    int q = i + 1 + n;
    return (q < len && s[q] == '\'') ? q + 1 : -1;
}

// "..." body from 'from'. Rust strings may contain line breaks, so an open one stays in st->quote ('"').
static int rs_str_body(SynRunList* o, const char* s, int len, int seg, int from, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len) {
            int e = rs_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (c == '"') {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = '"';
    return len;
}

// r#"..."# body: closed by a quote followed by 'level' hashes. An open one stays in st->quote ('r').
static int rs_raw_body(SynRunList* o, const char* s, int len, int seg, int from, int level, SynState* st) {
    for (int k = from; k < len; k++) {
        if (s[k] != '"') continue;
        int n = 0;
        while (n < level && k + 1 + n < len && s[k + 1 + n] == '#') n++;
        if (n == level) {
            emit(o, SK_STR, seg, k + 1 + level);
            st->quote = 0;
            return k + 1 + level;
        }
    }
    emit(o, SK_STR, seg, len);
    st->quote = 'r';
    st->rs_level = (uint8_t)level;
    return len;
}

// /* */ comments nest in Rust: 'depth' counts the open ones; an open comment stays in st->block/rs_depth
static int rs_comment_body(SynRunList* o, const char* s, int len, int seg, int from, int depth, SynState* st) {
    int k = from;
    while (k < len) {
        if (k + 1 < len && s[k] == '/' && s[k + 1] == '*') { depth++; k += 2; continue; }
        if (k + 1 < len && s[k] == '*' && s[k + 1] == '/') {
            depth--;
            k += 2;
            if (depth == 0) {
                emit(o, SK_COM, seg, k);
                st->block = 0;
                st->rs_depth = 0;
                return k;
            }
            continue;
        }
        k++;
    }
    emit(o, SK_COM, seg, len);
    st->block = 1;
    st->rs_depth = (uint8_t)depth;
    return len;
}

static void lex_rs(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                      // 1: fn name, 2: type name, 3: module name
    if (st->block) {
        i = rs_comment_body(o, s, len, 0, 0, st->rs_depth, st);
        if (st->block) return;
    } else if (st->quote == '"') {
        i = rs_str_body(o, s, len, 0, 0, st);
        if (st->quote) return;
    } else if (st->quote == 'r') {
        i = rs_raw_body(o, s, len, 0, 0, st->rs_level, st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            i = rs_comment_body(o, s, len, i, i + 2, 1, st);
            if (st->block) return;
            continue;
        }
        if (ch == '#' && i + 1 < len && (s[i + 1] == '[' || (s[i + 1] == '!' && i + 2 < len && s[i + 2] == '['))) {
            int e = i + (s[i + 1] == '!' ? 2 : 1);     // #[derive(...)] and #![allow(...)]
            emit(o, SK_PP, i, e);
            i = e;
            continue;
        }
        if (ch == '"') {
            i = rs_str_body(o, s, len, i, i + 1, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '\'') {
            int e = rs_char_end(s, len, i);
            if (e > 0) {
                emit(o, SK_STR, i, e);
                i = e;
            } else if (i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // lifetime: 'a, 'static
                int e2 = i + 1;
                while (e2 < len && is_word((unsigned char)s[e2])) e2++;
                emit(o, SK_TY, i, e2);
                i = e2;
            } else {
                i++;
            }
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = rs_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            // r#type: a raw identifier
            if (wn == 1 && w[0] == 'r' && e + 1 < len && s[e] == '#' && is_ident0((unsigned char)s[e + 1])) {
                int k = e + 1;
                while (k < len && is_word((unsigned char)s[k])) k++;
                emit(o, SK_ID, i, k);
                i = k;
                continue;
            }
            // r"..", r#".."#, br"..", cr"..": raw strings
            int raw_pfx = (wn == 1 && w[0] == 'r') || (wn == 2 && (w[0] == 'b' || w[0] == 'c') && w[1] == 'r');
            if (raw_pfx && e < len && (s[e] == '"' || s[e] == '#')) {
                int n = 0;
                while (e + n < len && s[e + n] == '#') n++;
                if (e + n < len && s[e + n] == '"') {
                    i = rs_raw_body(o, s, len, i, e + n + 1, n, st);
                    if (st->quote) return;
                    continue;
                }
            }
            // b"..", c"..": byte and C strings; b'x': byte literal
            if (wn == 1 && (w[0] == 'b' || w[0] == 'c') && e < len && s[e] == '"') {
                i = rs_str_body(o, s, len, i, e + 1, st);
                if (st->quote) return;
                continue;
            }
            if (wn == 1 && w[0] == 'b' && e < len && s[e] == '\'') {
                int ce = rs_char_end(s, len, e);
                if (ce > 0) {
                    emit(o, SK_STR, i, ce);
                    i = ce;
                    continue;
                }
            }
            int prop = i > 0 && s[i - 1] == '.' && !(i >= 2 && s[i - 2] == '.');   // a.b; "0..n" is a range
            // name! : a macro call (not "name != x")
            if (!prop && e < len && s[e] == '!' && !(e + 1 < len && s[e + 1] == '=')) {
                emit(o, SK_PP, i, e);
                i = e;
                continue;
            }
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, RS_KW)) kind = SK_KW;
            else if (IN(w, wn, RS_DECL)) kind = SK_CONST;
            else if (IN(w, wn, RS_TYPES)) kind = SK_TY;
            else if (IN(w, wn, RS_LIB)) kind = SK_LIB;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // Some(..), Vec, Foo
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 2 && memcmp(w, "fn", 2) == 0) decl = 1;
                else if ((wn == 6 && memcmp(w, "struct", 6) == 0) || (wn == 4 && memcmp(w, "enum", 4) == 0) ||
                         (wn == 5 && memcmp(w, "trait", 5) == 0) || (wn == 4 && memcmp(w, "type", 4) == 0))
                    decl = 2;
                else if (wn == 3 && memcmp(w, "mod", 3) == 0) decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        if (!is_space(ch)) { /* operators and punctuation: plain */ }
        i++;
    }
}

// Ruby
static const char* const RB_KW[]    = { "begin", "break", "case", "do", "else", "elsif", "end", "ensure", "for", "if",
                                        "in", "next", "redo", "rescue", "retry", "return", "then", "unless", "until",
                                        "when", "while", "yield" };
// words that end a value (so a following '/' divides), among the constants above
static const char* const RB_VALUE[] = { "self", "nil", "true", "false", "__FILE__", "__LINE__", "__dir__" };
static const char* const RB_CONST[] = { "alias", "and", "class", "def", "defined?", "false", "module", "nil", "not",
                                        "or", "self", "super", "true", "undef", "__method__", "__FILE__", "__LINE__",
                                        "__dir__" };

// identifier with an optional ? or ! suffix (foo?, save!), but not "x != y"
static int rb_ident_end(const char* s, int len, int i) {
    int e = i;
    while (e < len && is_word((unsigned char)s[e])) e++;
    if (e < len && (s[e] == '?' || s[e] == '!') && !(e + 1 < len && s[e + 1] == '=')) e++;
    return e;
}

// RB_NUMBER: 0x / 0b / 0o, decimal with '_', a fraction only before a digit, exponent, r/i suffix
static int rb_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXbBoO")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && (s[p] == 'r' || s[p] == 'i') && !(p + 1 < len && is_word((unsigned char)s[p + 1]))) p++;
    return p;
}

// "..." (interpolating), '...' and `...` bodies from 'from'. A string that is still open at the end
// of the line stays in st->quote, so the next line continues it. Interpolation "#{...}" is colored
// when it closes on the same line.
static int rb_str_body(SynRunList* o, const char* s, int len, int seg, int from, int quote, SynState* st) {
    int interp = quote != '\'';
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len && (interp || s[k + 1] == '\\' || s[k + 1] == '\'')) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (interp && c == '#' && k + 1 < len && s[k + 1] == '{') {
            int e = py_interp_end(s, len, k);
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (c == quote) {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = (uint8_t)quote;
    return len;
}

// %w[...], %i(...), %q{...}, %r|...| bodies: no escapes or interpolation are colored. 'close' ends it.
static int rb_pct_body(SynRunList* o, const char* s, int len, int seg, int from, int close, SynState* st) {
    int k = from;
    while (k < len) {
        if (s[k] == '\\' && k + 1 < len) { k += 2; continue; }
        if (s[k] == close) {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = (uint8_t)close;
    return len;
}

// the closing delimiter of a %-literal opener
static int rb_closer(int open) {
    switch (open) {
        case '(': return ')';
        case '[': return ']';
        case '{': return '}';
        case '<': return '>';
        default:  return open;
    }
}

// /.../ regex body on this line: index of the closing '/', or -1 (then '/' is an operator)
static int rb_regex_close(const char* s, int len, int i) {
    for (int k = i + 1; k < len; k++) {
        if (s[k] == '\\' && k + 1 < len) { k++; continue; }
        if (s[k] == '/') return k;
    }
    return -1;
}

// a heredoc body line, or its terminator (leading blanks are allowed for <<- and <<~)
static void rb_heredoc_line(SynRunList* o, const char* s, int len, SynState* st) {
    int ts = 0;
    if (st->heredoc_dash) while (ts < len && (s[ts] == ' ' || s[ts] == '\t')) ts++;
    int n = len - ts;
    if (n > 0 && s[len - 1] == '\r') n--;
    if (n == st->heredoc_len && memcmp(s + ts, st->heredoc_tag, (size_t)n) == 0) {
        emit(o, SK_PP, 0, len);
        st->heredoc = 0;
        return;
    }
    int seg = 0, k = 0;
    while (k < len) {
        if (s[k] == '#' && k + 1 < len && s[k + 1] == '{') {
            int e = py_interp_end(s, len, k);
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
}

static void lex_rb(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                       // 1: def name, 2: class name, 3: module name
    if (st->block) {                    // inside =begin ... =end
        emit(o, SK_COM, 0, len);
        if (len >= 4 && memcmp(s, "=end", 4) == 0) st->block = 0;
        return;
    }
    if (st->heredoc) {                  // a heredoc body line
        rb_heredoc_line(o, s, len, st);
        return;
    }
    if (st->quote) {                    // a multi-line string or %-literal from the line above
        int q = st->quote;
        st->quote = 0;
        if (q == ')' || q == ']' || q == '}' || q == '>' || q == '|' || q == '!' || q == '^' || q == '/' ||
            q == '~' || q == ';' || q == ',' || q == '.')
            i = rb_pct_body(o, s, len, 0, 0, q, st);
        else
            i = rb_str_body(o, s, len, 0, 0, q, st);
        if (st->quote) return;
        st->js_value = 1;
    } else if (len >= 6 && memcmp(s, "=begin", 6) == 0 && (len == 6 || is_space((unsigned char)s[6]))) {
        st->block = 1;
        emit(o, SK_COM, 0, len);
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        if (ch == '"' || ch == '`' || ch == '\'') {
            i = rb_str_body(o, s, len, i, i + 1, ch, st);
            if (st->quote) return;
            st->js_value = 1;
            continue;
        }
        if (ch == '<' && i + 2 < len && s[i + 1] == '<') {          // heredoc: <<~EOS, <<-EOS, <<EOS, <<~'EOS'
            int p = i + 2, dash = 0, q = 0;
            if (s[p] == '~' || s[p] == '-') { dash = 1; p++; }
            if (p < len && (s[p] == '\'' || s[p] == '"' || s[p] == '`')) { q = s[p]; p++; }
            if (p < len && is_ident0((unsigned char)s[p]) && (dash || q || (s[p] >= 'A' && s[p] <= 'Z'))) {
                int te = p;
                while (te < len && is_word((unsigned char)s[te])) te++;
                int end = te;
                if (q) end = (te < len && s[te] == q) ? te + 1 : -1;
                if (end > 0 && te - p < SYN_HEREDOC_MAX) {
                    st->heredoc = 1;
                    st->heredoc_dash = (uint8_t)dash;
                    st->heredoc_len = (uint8_t)(te - p);
                    memcpy(st->heredoc_tag, s + p, (size_t)(te - p));
                    emit(o, SK_STR, i, end);
                    i = end;
                    st->js_value = 1;
                    continue;
                }
            }
        }
        if (ch == '%' && i + 1 < len) {                             // %w[..] %i(..) %q{..} %(..)
            int d = -1;
            if (i + 2 < len && in_set((unsigned char)s[i + 1], "wWiIqQrs") && in_set((unsigned char)s[i + 2], "([{<|!/^~;,.\"'`"))
                d = i + 2;
            else if (in_set((unsigned char)s[i + 1], "([{<|!^"))
                d = i + 1;
            // a value before '%' means modulo, unless "foo %(x)" (a space before, none after)
            int literal = !st->js_value || (i > 0 && is_space((unsigned char)s[i - 1]) && !is_space((unsigned char)s[i + 1]));
            if (d > 0 && literal) {
                i = rb_pct_body(o, s, len, i, d + 1, rb_closer(s[d]), st);
                if (st->quote) return;
                st->js_value = 1;
                continue;
            }
        }
        if (ch == '/' && !st->js_value) {                           // /regex/flags
            int close = rb_regex_close(s, len, i);
            if (close > 0) {
                emit(o, SK_STR, i, close + 1);
                int e = close + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_OPT, close + 1, e);
                i = e;
                st->js_value = 1;
                continue;
            }
        }
        if (ch == '@' || ch == '$') {                               // @ivar, @@cvar, $gvar, $1
            int p = i + 1;
            if (ch == '@' && p < len && s[p] == '@') p++;
            if (p < len && is_ident0((unsigned char)s[p])) {
                int e = p;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_VAR, i, e);
                i = e;
                st->js_value = 1;
                continue;
            }
            if (ch == '$' && p < len && in_set((unsigned char)s[p], "!~@&0123456789")) {
                emit(o, SK_VAR, i, p + 1);
                i = p + 1;
                st->js_value = 1;
                continue;
            }
        }
        if (ch == ':' && i + 1 < len && is_ident0((unsigned char)s[i + 1]) &&
            !(i > 0 && (s[i - 1] == ':' || is_word((unsigned char)s[i - 1])))) {     // :symbol
            int e = rb_ident_end(s, len, i + 1);
            emit(o, SK_VAR, i, e);
            i = e;
            st->js_value = 1;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            st->js_value = ch == ')' || ch == ']' || ch == '}';
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = rb_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            st->js_value = 1;
            continue;
        }
        if (is_ident0(ch)) {
            int e = rb_ident_end(s, len, i);
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';                    // obj.name, obj&.name
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (!prop && e < len && s[e] == ':' && !(e + 1 < len && s[e + 1] == ':')) {   // keyword argument: name:
                emit(o, SK_VAR, i, e);
                i = e;
                st->js_value = 1;
                continue;
            }
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1 && wn == 4 && memcmp(w, "self", 4) == 0) { kind = SK_CONST; decl = 1; }   // def self.x
            else if (was == 2 && wn == 4 && memcmp(w, "self", 4) == 0) { kind = SK_CONST; decl = 2; }   // class << self
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, RB_KW)) kind = SK_KW;
            else if (IN(w, wn, RB_CONST)) kind = SK_CONST;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes, Integer(...)
            else if (all_caps(w, wn)) kind = SK_CONST;
            else if (call) kind = SK_FN;
            else kind = SK_ID;
            if (!prop && wn == 3 && memcmp(w, "def", 3) == 0) decl = 1;
            else if (!prop && wn == 5 && memcmp(w, "class", 5) == 0) decl = 2;
            else if (!prop && wn == 6 && memcmp(w, "module", 6) == 0) decl = 3;
            emit(o, kind, i, e);
            i = e;
            // after a value, '/' and '%' divide; after a keyword or operator, they start literals
            st->js_value = !(kind == SK_KW || (kind == SK_CONST && !IN(w, wn, RB_VALUE)));
            continue;
        }
        if (!is_space(ch)) st->js_value = 0;                        // operators and punctuation
        i++;
    }
}

// R
static const char* const RL_KW[]    = { "break", "else", "for", "if", "in", "next", "repeat", "while" };
static const char* const RL_CONST[] = { "FALSE", "Inf", "NA", "NA_character_", "NA_complex_", "NA_integer_", "NA_real_",
                                        "NaN", "NULL", "TRUE", "function" };

// identifiers may contain '.' and '_' and may start with '.' (but not '.' + digit)
static int rl_ident_char(int c) { return is_word(c) || c == '.'; }

// RL_NUMBER: hex, decimal with fraction and exponent, then an L (integer) or i (complex) suffix
static int rl_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X')) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && is_dig((unsigned char)s[p])) p++;
        if (p < len && s[p] == '.') {
            p++;
            while (p < len && is_dig((unsigned char)s[p])) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    if (p < len && (s[p] == 'L' || s[p] == 'i')) p++;
    return p;
}

// escape at a backslash: \n, \x41, \u00e9, \u{1F600} or one character; returns end
static int rl_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'u' && p + 1 < len && s[p + 1] == '{') {
        for (int k = p + 2; k < len; k++) if (s[k] == '}') return k + 1;
        return p + 1;
    }
    if (s[p] == 'x' && p + 1 < len && is_hex((unsigned char)s[p + 1])) return p + 2 < len && is_hex((unsigned char)s[p + 2]) ? p + 3 : p + 2;
    return p + 1;
}

// "..." or '...' body from 'from'. Strings may span lines, so an open one stays in st->quote.
static int rl_str_body(SynRunList* o, const char* s, int len, int seg, int from, int quote, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len) {
            int e = rl_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (c == quote) {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = (uint8_t)quote;
    st->r_close = 0;
    return len;
}

// r"(...)", r"[...]", r"{...}" with optional dashes: the body ends at the closer, its dashes, then the quote.
// An open one stays in st->quote (the opening quote), st->r_close (closer) and st->r_level (dashes).
static int rl_raw_body(SynRunList* o, const char* s, int len, int seg, int from, SynState* st) {
    for (int k = from; k < len; k++) {
        if (s[k] != st->r_close) continue;
        int n = 0;
        while (n < st->r_level && k + 1 + n < len && s[k + 1 + n] == '-') n++;
        if (n == st->r_level && k + 1 + n < len && s[k + 1 + n] == st->quote) {
            emit(o, SK_STR, seg, k + 2 + n);
            st->quote = 0;
            st->r_close = 0;
            return k + 2 + n;
        }
    }
    emit(o, SK_STR, seg, len);
    return len;
}

// is the name ending at e followed (after blanks) by a single '=': an argument name in a call
static int rl_named_arg(const char* s, int len, int e) {
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j < len && s[j] == '=' && !(j + 1 < len && s[j + 1] == '=');
}

// is the name ending at e followed by "<-" or "=" and then the word "function" (a function definition)
static int rl_defines_fn(const char* s, int len, int e) {
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    if (j + 1 < len && s[j] == '<' && s[j + 1] == '-') j += 2;
    else if (j < len && s[j] == '=' && !(j + 1 < len && s[j + 1] == '=')) j += 1;
    else return 0;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j + 8 <= len && memcmp(s + j, "function", 8) == 0 && !(j + 8 < len && rl_ident_char((unsigned char)s[j + 8]));
}

static void lex_r(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    if (st->quote && st->r_close) {                 // a raw string from the line above
        i = rl_raw_body(o, s, len, 0, 0, st);
        if (st->quote) return;
    } else if (st->quote) {                         // a string from the line above
        int q = st->quote;
        st->quote = 0;
        i = rl_str_body(o, s, len, 0, 0, q, st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        if ((ch == 'r' || ch == 'R') && i + 1 < len && (s[i + 1] == '"' || s[i + 1] == '\'')) {
            // raw string: r"(...)" with optional dashes after the quote
            int q = s[i + 1], p = i + 2, n = 0;
            while (p < len && s[p] == '-') { p++; n++; }
            if (p < len && (s[p] == '(' || s[p] == '[' || s[p] == '{')) {
                st->r_close = (uint8_t)(s[p] == '(' ? ')' : s[p] == '[' ? ']' : '}');
                st->r_level = (uint8_t)n;
                st->quote = (uint8_t)q;
                i = rl_raw_body(o, s, len, i, p + 1, st);
                if (st->quote) return;
                continue;
            }
        }
        if (ch == '"' || ch == '\'') {
            i = rl_str_body(o, s, len, i, i + 1, ch, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '`') {                            // `quoted name`
            int k = i + 1;
            while (k < len && s[k] != '`') k++;
            if (k < len) { emit(o, SK_ID, i, k + 1); i = k + 1; }
            else { emit(o, SK_BAD, i, len); return; }
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = rl_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            i++;
            continue;
        }
        if (is_ident0(ch) || ch == '.') {
            int e = i;
            while (e < len && rl_ident_char((unsigned char)s[e])) e++;
            if (e == i) { i++; continue; }
            const char* w = s + i;
            int wn = e - i;
            int member = i > 0 && (s[i - 1] == '$' || s[i - 1] == '@');   // x$name, obj@slot
            int call = is_call(s, len, e);
            int kind;
            if (member) kind = call ? SK_FN : SK_ID;
            else if (e + 1 < len && s[e] == ':' && s[e + 1] == ':') kind = SK_LIB;          // stats::median
            else if (st->depth > 0 && rl_named_arg(s, len, e)) kind = SK_VAR;   // f(name = value)
            else if (rl_defines_fn(s, len, e)) kind = SK_FN;
            else if (IN(w, wn, RL_KW)) kind = SK_KW;
            else if (IN(w, wn, RL_CONST)) kind = SK_CONST;
            else if (call) kind = SK_FN;
            else kind = SK_ID;
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// PHP
static const char* const PHP_KW[]    = { "break", "case", "catch", "continue", "default", "do", "echo", "else", "elseif",
                                         "endfor", "endforeach", "endif", "endswitch", "endwhile", "finally", "for",
                                         "foreach", "goto", "if", "match", "print", "return", "switch", "throw", "try",
                                         "while", "yield", "die", "exit" };
static const char* const PHP_CONST[] = { "abstract", "and", "as", "class", "clone", "const", "enum", "eval", "extends",
                                         "final", "fn", "function", "global", "implements", "include", "include_once",
                                         "instanceof", "insteadof", "interface", "isset", "list", "namespace", "new",
                                         "or", "private", "protected", "public", "readonly", "require", "require_once",
                                         "static", "trait", "unset", "use", "var", "xor", "empty", "array", "self",
                                         "parent", "true", "false", "null", "TRUE", "FALSE", "NULL" };
static const char* const PHP_TYPES[] = { "bool", "callable", "float", "int", "iterable", "mixed", "never", "object",
                                         "string", "void" };

// PHP_NUMBER: 0x / 0b / 0o literals, decimal with '_', fraction and exponent
static int php_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXbBoO")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
        return p;
    }
    while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
        p++;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    }
    int e = exp_end(s, len, p);
    if (e >= 0) p = e;
    return p;
}

// a string body from 'from'. quote 0 is a heredoc line (no terminator). interp: "..." and heredocs
// interpolate $var and {$expr}; '...' does not. An open "..." or '...' stays in st->quote.
static int php_str_body(SynRunList* o, const char* s, int len, int seg, int from, int quote, int interp, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len && (interp || s[k + 1] == '\\' || (quote && s[k + 1] == quote))) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (interp && c == '$' && k + 1 < len && is_ident0((unsigned char)s[k + 1])) {   // $name
            int e = k + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_STR, seg, k);
            emit(o, SK_VAR, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (interp && ((c == '{' && k + 1 < len && s[k + 1] == '$') || (c == '$' && k + 1 < len && s[k + 1] == '{'))) {
            int e = py_interp_end(s, len, k);     // {$expr} and ${name}
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (quote && c == quote) {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (quote) st->quote = (uint8_t)quote;
    return len;
}

// one line of a heredoc or nowdoc body, or its closing identifier (which may be indented)
static int php_heredoc_line(SynRunList* o, const char* s, int len, SynState* st) {
    int ts = 0;
    while (ts < len && (s[ts] == ' ' || s[ts] == '\t')) ts++;
    int te = ts + st->heredoc_len;
    if (te <= len && memcmp(s + ts, st->heredoc_tag, st->heredoc_len) == 0 && !(te < len && is_word((unsigned char)s[te]))) {
        emit(o, SK_PP, 0, te);            // closing identifier; the rest of the line is PHP code
        st->heredoc = 0;
        return te;
    }
    if (st->php_now) { emit(o, SK_STR, 0, len); return len; }
    php_str_body(o, s, len, 0, 0, 0, 1, st);
    return len;
}

// HTML outside PHP: find the next "<?php", "<?=" or "<?" and enter PHP code after it
static int php_html_seek(SynRunList* o, const char* s, int len, int i, SynState* st) {
    for (int k = i; k + 1 < len; k++) {
        if (s[k] == '<' && s[k + 1] == '?') {
            int e = k + 2;
            if (e + 2 < len && memcmp(s + e, "php", 3) == 0) e += 3;
            else if (e < len && s[e] == '=') e++;
            emit(o, SK_PP, k, e);
            st->php_html = 0;
            return e;
        }
    }
    return len;
}

static void lex_php(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                    // 1: function name, 2: class-like name, 3: namespace name
    if (st->php_html) {              // HTML text: nothing to color until the next PHP opening tag
        i = php_html_seek(o, s, len, 0, st);
        if (st->php_html) return;
    }
    if (st->block) {
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    } else if (st->heredoc) {
        i = php_heredoc_line(o, s, len, st);
        if (st->heredoc) return;
    } else if (st->quote) {
        int q = st->quote;
        st->quote = 0;
        i = php_str_body(o, s, len, 0, 0, q, q == '"', st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '?' && i + 1 < len && s[i + 1] == '>') {          // ?> closes PHP: back to HTML
            emit(o, SK_PP, i, i + 2);
            st->php_html = 1;
            i = php_html_seek(o, s, len, i + 2, st);
            if (st->php_html) return;
            continue;
        }
        if (ch == '<' && i + 1 < len && s[i + 1] == '?') {          // <?php or <?= in the middle of a file
            i = php_html_seek(o, s, len, i, st);
            st->php_html = 0;
            continue;
        }
        if (ch == '#' && i + 1 < len && s[i + 1] == '[') {          // #[Attribute]: the '[' is a normal bracket
            emit(o, SK_PP, i, i + 1);
            i++;
            continue;
        }
        if (ch == '#' || (ch == '/' && i + 1 < len && s[i + 1] == '/')) {   // line comment, ends before ?>
            int cend = len;
            for (int k = i; k + 1 < len; k++) if (s[k] == '?' && s[k + 1] == '>') { cend = k; break; }
            emit(o, SK_COM, i, cend);
            i = cend;
            continue;
        }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '<' && i + 2 < len && s[i + 1] == '<' && s[i + 2] == '<') {   // heredoc <<<EOT, nowdoc <<<'EOT'
            int p = i + 3;
            while (p < len && (s[p] == ' ' || s[p] == '\t')) p++;
            int q = (p < len && (s[p] == '\'' || s[p] == '"')) ? s[p] : 0;
            if (q) p++;
            if (p < len && is_ident0((unsigned char)s[p])) {
                int te = p;
                while (te < len && is_word((unsigned char)s[te])) te++;
                int end = te;
                if (q) end = (te < len && s[te] == q) ? te + 1 : -1;
                if (end > 0 && te - p < SYN_HEREDOC_MAX) {
                    emit(o, SK_STR, i, end);
                    st->heredoc = 1;
                    st->heredoc_dash = 1;
                    st->heredoc_len = (uint8_t)(te - p);
                    memcpy(st->heredoc_tag, s + p, (size_t)(te - p));
                    st->php_now = q == '\'';
                    i = end;
                    continue;
                }
            }
        }
        if (ch == '"' || ch == '\'') {
            i = php_str_body(o, s, len, i, i + 1, ch, ch == '"', st);
            if (st->quote) return;
            continue;
        }
        if (ch == '$') {                                             // $var, $$var
            if (i + 1 < len && is_ident0((unsigned char)s[i + 1])) {
                int e = i + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_VAR, i, e);
                i = e;
            } else {
                emit(o, SK_VAR, i, i + 1);
                i++;
            }
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = php_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch) || (ch == '\\' && i + 1 < len && is_ident0((unsigned char)s[i + 1]))) {
            // a name, or a namespaced name such as \App\Models\User
            int e = i, ns = 0;
            if (s[e] == '\\') { e++; ns = 1; }
            while (e < len && is_word((unsigned char)s[e])) e++;
            while (e + 1 < len && s[e] == '\\' && is_ident0((unsigned char)s[e + 1])) {
                ns = 1;
                e++;
                while (e < len && is_word((unsigned char)s[e])) e++;
            }
            int b = (ch == '\\') ? i + 1 : i;                      // the last segment is the name
            int ls = b;
            for (int k = b; k < e; k++) if (s[k] == '\\') ls = k + 1;
            const char* w = s + ls;
            int wn = e - ls;
            int arrow = i >= 2 && s[i - 2] == '-' && s[i - 1] == '>';                 // $x->name
            int scope = i >= 2 && s[i - 2] == ':' && s[i - 1] == ':';                 // A::name
            int before_scope = e + 1 < len && s[e] == ':' && s[e + 1] == ':';        // name::
            int call = is_call(s, len, e);
            int was = decl;
            int kind;
            decl = 0;
            if (arrow) kind = call ? SK_FN : SK_ID;
            else if (scope) kind = call ? SK_FN : (all_caps(w, wn) ? SK_CONST : SK_ID);
            else if (before_scope) kind = (wn == 4 && memcmp(w, "self", 4) == 0) || (wn == 6 && memcmp(w, "static", 6) == 0) ||
                                          (wn == 6 && memcmp(w, "parent", 6) == 0) ? SK_CONST
                                          : (w[0] >= 'A' && w[0] <= 'Z' ? SK_TY : SK_LIB);
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (ns && !call) kind = SK_LIB;
            else if (IN(w, wn, PHP_KW)) kind = SK_KW;
            else if (IN(w, wn, PHP_CONST)) kind = SK_CONST;
            else if (IN(w, wn, PHP_TYPES)) kind = SK_TY;
            else if (call) kind = SK_FN;
            else if (st->depth > 0 && e < len && s[e] == ':' && !(e + 1 < len && s[e + 1] == ':')) kind = SK_VAR;   // f(name: $x)
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!arrow && !scope) {
                if (wn == 8 && memcmp(w, "function", 8) == 0) decl = 1;
                else if ((wn == 5 && memcmp(w, "class", 5) == 0) || (wn == 9 && memcmp(w, "interface", 9) == 0) ||
                         (wn == 5 && memcmp(w, "trait", 5) == 0) || (wn == 4 && memcmp(w, "enum", 4) == 0)) decl = 2;
                else if (wn == 9 && memcmp(w, "namespace", 9) == 0) decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Perl
static const char* const PL_KW[]    = { "elsif", "else", "unless", "while", "until", "for", "foreach", "do", "last",
                                        "next", "redo", "return", "goto", "if" };
static const char* const PL_CONST[] = { "and", "cmp", "eq", "ge", "gt", "le", "lt", "ne", "not", "or", "xor", "x",
                                        "my", "our", "local", "sub", "package", "use", "no", "require", "BEGIN", "END",
                                        "defined", "undef", "wantarray", "__PACKAGE__", "__FILE__", "__LINE__" };
// builtin functions, colored as library calls
static const char* const PL_LIB[]   = { "abs", "bless", "binmode", "chomp", "chop", "chr", "close", "cos", "delete", "die",
                                        "each", "eval", "exists", "exit", "exp", "grep", "hex", "index", "int", "join",
                                        "keys", "lc", "lcfirst", "length", "localtime", "log", "map", "oct", "open", "ord",
                                        "pop", "print", "printf", "push", "rand", "ref", "reverse", "rindex", "say",
                                        "scalar", "shift", "sin", "sleep", "sort", "splice", "split", "sprintf", "sqrt",
                                        "srand", "substr", "system", "time", "uc", "ucfirst", "unshift", "values", "warn",
                                        "STDIN", "STDOUT", "STDERR" };

// PL_NUMBER: 0x / 0b / 0o literals, decimal with '_', fraction, exponent
static int pl_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXbBoO")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
        return p;
    }
    while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
        p++;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    }
    int e = exp_end(s, len, p);
    if (e >= 0) p = e;
    return p;
}

// a variable or package name: word characters and "::" segments
static int pl_name_end(const char* s, int len, int i) {
    int e = i;
    for (;;) {
        while (e < len && is_word((unsigned char)s[e])) e++;
        if (e + 2 < len && s[e] == ':' && s[e + 1] == ':' && is_ident0((unsigned char)s[e + 2])) e += 2;
        else return e;
    }
}

// the body of a quoted literal from 'from'. Interpolating bodies color $name, @name, ${...}, @{...}.
// A literal still open at the end of the line stays in st->quote ('Q') with its closer and nesting depth.
static int pl_body(SynRunList* o, const char* s, int len, int seg, int from, int open, int close, int interp,
                   int depth, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (interp && (c == '$' || c == '@') && k + 1 < len) {
            if (s[k + 1] == '{') {
                int e = py_interp_end(s, len, k + 1);
                if (e > 0) {
                    emit(o, SK_STR, seg, k);
                    emit(o, SK_INTERP, k, e);
                    k = e;
                    seg = e;
                    continue;
                }
            } else if (is_ident0((unsigned char)s[k + 1]) || (c == '$' && s[k + 1] == ':' && k + 2 < len && s[k + 2] == ':')) {
                int e = pl_name_end(s, len, k + 1);
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (open != close && c == open) { depth++; k++; continue; }
        if (close && c == close) {
            if (depth > 0) { depth--; k++; continue; }
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (close) {
        st->quote = 'Q';
        st->pl_open = (uint8_t)open;
        st->pl_close = (uint8_t)close;
        st->pl_interp = (uint8_t)interp;
        st->pl_depth = (uint8_t)depth;
    }
    return len;
}

static void lex_pl(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                      // 1: sub name, 2: package name, 3: module (use/require)
    if (st->block) {                   // POD: =pod ... =cut
        emit(o, SK_COM, 0, len);
        if (len >= 4 && memcmp(s, "=cut", 4) == 0) st->block = 0;
        return;
    }
    if (st->quote == 'D') return;      // after __END__ or __DATA__: not Perl code
    if (st->heredoc) {
        int ts = 0;
        if (st->heredoc_dash) while (ts < len && (s[ts] == ' ' || s[ts] == '\t')) ts++;
        if (ts + st->heredoc_len <= len && memcmp(s + ts, st->heredoc_tag, st->heredoc_len) == 0 &&
            ts + st->heredoc_len == len) {
            emit(o, SK_PP, 0, len);
            st->heredoc = 0;
            return;
        }
        if (st->pl_now) emit(o, SK_STR, 0, len);
        else pl_body(o, s, len, 0, 0, 0, 0, 1, 0, st);
        return;
    }
    if (st->quote == 'Q') {            // a quoted literal from the line above
        i = pl_body(o, s, len, 0, 0, st->pl_open, st->pl_close, st->pl_interp, st->pl_depth, st);
        if (st->quote) return;
    } else if (len >= 2 && s[0] == '=' && isalpha((unsigned char)s[1])) {   // POD starts at column 0
        st->block = 1;
        emit(o, SK_COM, 0, len);
        return;
    } else {
        int dl = (len >= 8 && memcmp(s, "__DATA__", 8) == 0) ? 8 : (len >= 7 && memcmp(s, "__END__", 7) == 0) ? 7 : 0;
        if (dl) {                      // __END__ / __DATA__: the rest of the file is data
            emit(o, SK_PP, 0, dl);
            st->quote = 'D';
            return;
        }
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        if (ch == '"' || ch == '\'' || ch == '`') {
            int interp = ch != '\'';
            i = pl_body(o, s, len, i, i + 1, ch, ch, interp, 0, st);
            if (st->quote) return;
            st->js_value = 1;
            continue;
        }
        if (ch == '<' && i + 2 < len && s[i + 1] == '<' &&
            (s[i + 2] == '"' || s[i + 2] == '\'' || s[i + 2] == '~' || (s[i + 2] >= 'A' && s[i + 2] <= 'Z'))) {
            // heredoc: <<"EOT", <<'EOT', <<~EOT, <<EOT
            int p = i + 2, dash = 0, q = 0;
            if (s[p] == '~') { dash = 1; p++; }
            if (p < len && (s[p] == '"' || s[p] == '\'')) { q = s[p]; p++; }
            if (p < len && is_ident0((unsigned char)s[p])) {
                int te = p;
                while (te < len && is_word((unsigned char)s[te])) te++;
                int end = te;
                if (q) end = (te < len && s[te] == q) ? te + 1 : -1;
                if (end > 0 && te - p < SYN_HEREDOC_MAX) {
                    emit(o, SK_STR, i, end);
                    st->heredoc = 1;
                    st->heredoc_dash = (uint8_t)dash;
                    st->heredoc_len = (uint8_t)(te - p);
                    memcpy(st->heredoc_tag, s + p, (size_t)(te - p));
                    st->pl_now = q == '\'';
                    i = end;
                    st->js_value = 1;
                    continue;
                }
            }
        }
        if (ch == '/' && !st->js_value) {          // /regex/flags
            i = pl_body(o, s, len, i, i + 1, '/', '/', 1, 0, st);
            if (st->quote) return;
            int e = i;
            while (e < len && isalpha((unsigned char)s[e])) e++;
            emit(o, SK_OPT, i, e);
            i = e;
            st->js_value = 1;
            continue;
        }
        if (ch == '$' || ch == '@' || (ch == '%' && !st->js_value) || (ch == '&' && !st->js_value)) {
            int p = i + 1;
            if (ch == '$' && p < len && s[p] == '#' && p + 1 < len && is_ident0((unsigned char)s[p + 1])) {   // $#array
                int e = pl_name_end(s, len, p + 1);
                emit(o, SK_VAR, i, e);
                i = e;
                st->js_value = 1;
                continue;
            }
            if (ch == '$' && p < len && s[p] == '{' && p + 1 < len && is_ident0((unsigned char)s[p + 1])) {   // ${name}
                int e = pl_name_end(s, len, p + 1);
                if (e < len && s[e] == '}') {
                    emit(o, SK_VAR, i, e + 1);
                    i = e + 1;
                    st->js_value = 1;
                    continue;
                }
            }
            if (p < len && (is_ident0((unsigned char)s[p]) || (s[p] == ':' && p + 2 < len && s[p + 1] == ':'))) {
                int e = pl_name_end(s, len, p);
                if (ch == '&') { emit(o, SK_FN, i, e); }     // &name: a sub call or reference
                else emit(o, SK_VAR, i, e);
                i = e;
                st->js_value = 1;
                continue;
            }
            if (ch == '$' && p < len && is_dig((unsigned char)s[p])) {          // $0, $1, ...
                int e = p;
                while (e < len && is_dig((unsigned char)s[e])) e++;
                emit(o, SK_VAR, i, e);
                i = e;
                st->js_value = 1;
                continue;
            }
            if (ch == '$' && p < len && in_set((unsigned char)s[p], "&`'+!@/\\,;.<>0")) {   // $@ $! $/ ...
                emit(o, SK_VAR, i, p + 1);
                i = p + 1;
                st->js_value = 1;
                continue;
            }
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            st->js_value = ch == ')' || ch == ']' || ch == '}';
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = pl_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            st->js_value = 1;
            continue;
        }
        if (is_ident0(ch)) {
            int e = pl_name_end(s, len, i);
            const char* w = s + i;
            int wn = e - i;
            int has_pkg = 0;
            for (int k = 0; k < wn; k++) if (w[k] == ':') { has_pkg = 1; break; }
            int prop = i >= 2 && s[i - 2] == '-' && s[i - 1] == '>';          // ->method
            int fat = 0;                                                       // name => value
            {
                int j = e;
                while (j < len && is_space((unsigned char)s[j])) j++;
                fat = j + 1 < len && s[j] == '=' && s[j + 1] == '>';
            }
            // quote-like operators: q qq qw m qr s tr y, followed by a delimiter
            if (!prop && !fat && wn <= 2 && (wn == 1 || wn == 2) &&
                ((wn == 1 && strchr("qmsy", w[0])) || (wn == 2 && (memcmp(w, "qq", 2) == 0 || memcmp(w, "qw", 2) == 0 ||
                                                                   memcmp(w, "qr", 2) == 0 || memcmp(w, "tr", 2) == 0)))) {
                int j = e;
                while (j < len && is_space((unsigned char)s[j])) j++;
                if (j < len && in_set((unsigned char)s[j], "/|!#'\"~^%{[(<:,") && s[j] != ',' && s[j] != ':') {
                    int op = (unsigned char)s[j];
                    int cl = rb_closer(op);
                    int two = (wn == 1 && (w[0] == 's' || w[0] == 'y')) || (wn == 2 && memcmp(w, "tr", 2) == 0);
                    int interp = !(wn == 1 && (w[0] == 'q' || w[0] == 'y')) && !(wn == 2 && (memcmp(w, "qw", 2) == 0 || memcmp(w, "tr", 2) == 0));
                    emit(o, SK_KW, i, e);
                    i = pl_body(o, s, len, e, j + 1, op, cl, interp, 0, st);
                    if (st->quote) return;
                    int after = i;                              // end of the first part
                    if (two) {
                        int q2 = after, op2 = op, cl2 = cl;
                        if (op != cl) {                         // s{..}{..}: the second part has its own delimiters
                            while (q2 < len && is_space((unsigned char)s[q2])) q2++;
                            if (q2 < len) { op2 = (unsigned char)s[q2]; cl2 = rb_closer(op2); q2++; }
                        }
                        i = pl_body(o, s, len, after, q2, op2, cl2, interp, 0, st);
                        if (st->quote) return;
                    }
                    int e2 = i;                                 // regex flags
                    while (e2 < len && isalpha((unsigned char)s[e2])) e2++;
                    emit(o, SK_OPT, i, e2);
                    i = e2;
                    st->js_value = 1;
                    continue;
                }
            }
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop || fat) kind = call ? SK_FN : SK_ID;
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (has_pkg) kind = call ? SK_FN : SK_LIB;
            else if (IN(w, wn, PL_KW)) kind = SK_KW;
            else if (IN(w, wn, PL_CONST)) kind = SK_CONST;
            else if (IN(w, wn, PL_LIB)) kind = SK_LIB;
            else if (call) kind = SK_FN;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // class names
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop && !fat) {
                if (wn == 3 && memcmp(w, "sub", 3) == 0) decl = 1;
                else if (wn == 7 && memcmp(w, "package", 7) == 0) decl = 2;
                else if ((wn == 3 && memcmp(w, "use", 3) == 0) || (wn == 2 && memcmp(w, "no", 2) == 0) ||
                         (wn == 7 && memcmp(w, "require", 7) == 0)) decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            st->js_value = !(kind == SK_KW || (kind == SK_CONST && !(wn == 9 && memcmp(w, "wantarray", 9) == 0)));
            continue;
        }
        if (!is_space(ch)) st->js_value = 0;
        i++;
    }
}

// PowerShell (keywords and operators are case-insensitive)
static const char* const PS_KW[]    = { "begin", "break", "catch", "continue", "do", "else", "elseif", "end", "exit",
                                        "finally", "for", "foreach", "from", "if", "in", "process", "return", "switch",
                                        "throw", "trap", "try", "until", "while" };
static const char* const PS_CONST[] = { "class", "data", "define", "dynamicparam", "enum", "filter", "function", "hidden",
                                        "param", "static", "using", "var", "workflow", "true", "false", "null" };
// comparison, logical, bitwise and string operators written as -name
static const char* const PS_OPS[]   = { "and", "band", "bnot", "bor", "bxor", "as", "ceq", "cge", "cgt", "cle", "clt",
                                        "cne", "contains", "eq", "ge", "gt", "in", "is", "isnot", "join", "le", "like",
                                        "lt", "match", "ne", "not", "notcontains", "notin", "notlike", "notmatch",
                                        "or", "replace", "shl", "shr", "split", "xor" };

static int ps_in(const char* w, int n, const char* const* arr, int count) {
    for (int k = 0; k < count; k++) if (ieq(w, n, arr[k])) return 1;
    return 0;
}

// PS_NUMBER: hex, decimal with fraction and exponent, then a suffix: L, D, or KB, MB, GB, TB, PB
static int ps_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X')) {
        p += 2;
        while (p < len && is_hex((unsigned char)s[p])) p++;
    } else {
        while (p < len && is_dig((unsigned char)s[p])) p++;
        if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && is_dig((unsigned char)s[p])) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && isalpha((unsigned char)s[p])) p++;
    return p;
}

// end (after the closer) of a group that opens at s[i]; -1 when it is not closed on this line
static int ps_group_end(const char* s, int len, int i, int open, int close) {
    int d = 0;
    for (int k = i; k < len; k++) {
        if (s[k] == open) d++;
        else if (s[k] == close && --d == 0) return k + 1;
    }
    return -1;
}

// the body of a '...' (quote '\'', no interpolation) or "..." (quote '"', interpolating) string from 'from'.
// quote 0 is a here-string line (no closer). An open string stays in st->quote.
static int ps_body(SynRunList* o, const char* s, int len, int seg, int from, int quote, int interp, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (interp && c == '`' && k + 1 < len) {                    // `n, `t, `" ... escapes
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (quote && c == quote) {
            if (k + 1 < len && s[k + 1] == quote) {                 // '' or "" inside the string
                emit(o, SK_STR, seg, k);
                emit(o, SK_ESC, k, k + 2);
                k += 2;
                seg = k;
                continue;
            }
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        if (interp && c == '$' && k + 1 < len) {
            int e = -1;
            if (s[k + 1] == '(') e = ps_group_end(s, len, k + 1, '(', ')');        // $(expression)
            else if (s[k + 1] == '{') e = ps_group_end(s, len, k + 1, '{', '}');   // ${name}
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
            if (is_ident0((unsigned char)s[k + 1])) {                             // $name, $scope:name
                int e2 = k + 1;
                while (e2 < len && (is_word((unsigned char)s[e2]) ||
                                    (s[e2] == ':' && e2 + 1 < len && is_ident0((unsigned char)s[e2 + 1])))) e2++;
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, e2);
                k = e2;
                seg = e2;
                continue;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (quote) st->quote = (uint8_t)quote;
    return len;
}

static void lex_ps(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                       // 1: function name, 2: class or enum name
    int cmd = 1;                        // a command name may start here (start of a statement)
    if (st->block) {                    // <# ... #>
        int end = find2(s, len, 0, '#', '>');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        st->block = 0;
        i = end + 2;
    } else if (st->quote == 'H') {      // here-string body: closes at a line that starts with "@ or '@
        if (len >= 2 && s[0] == st->pl_close && s[1] == '@') {
            emit(o, SK_PP, 0, 2);
            st->quote = 0;
            i = 2;
        } else {
            ps_body(o, s, len, 0, 0, 0, st->pl_interp, st);
            return;
        }
    } else if (st->quote) {             // a "..." or '...' string from the line above
        int q = st->quote;
        st->quote = 0;
        i = ps_body(o, s, len, 0, 0, q, q == '"', st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        if (ch == '<' && i + 1 < len && s[i + 1] == '#') {          // <# block comment #>
            int end = find2(s, len, i + 2, '#', '>');
            if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '@' && i + 1 < len && (s[i + 1] == '"' || s[i + 1] == '\'')) {   // here-string @" or @'
            int p = i + 2;
            while (p < len && is_space((unsigned char)s[p])) p++;
            if (p == len) {
                emit(o, SK_STR, i, len);
                st->quote = 'H';
                st->pl_close = (uint8_t)s[i + 1];
                st->pl_interp = s[i + 1] == '"';
                return;
            }
        }
        if (ch == '"' || ch == '\'') {
            i = ps_body(o, s, len, i, i + 1, ch, ch == '"', st);
            if (st->quote) return;
            cmd = 0;
            continue;
        }
        if (ch == '$') {                                             // $name, $scope:name, ${name}, $?, $$
            if (i + 1 < len && s[i + 1] == '{') {
                int e = ps_group_end(s, len, i + 1, '{', '}');
                if (e > 0) { emit(o, SK_VAR, i, e); i = e; cmd = 0; continue; }
            }
            if (i + 1 < len && is_ident0((unsigned char)s[i + 1])) {
                int e = i + 1;
                while (e < len && (is_word((unsigned char)s[e]) ||
                                   (s[e] == ':' && e + 1 < len && is_ident0((unsigned char)s[e + 1])))) e++;
                emit(o, SK_VAR, i, e);
                i = e;
                cmd = 0;
                continue;
            }
            if (i + 1 < len && in_set((unsigned char)s[i + 1], "?$^")) {
                emit(o, SK_VAR, i, i + 2);
                i += 2;
                cmd = 0;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {       // @splat
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_VAR, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == '-' && i + 1 < len && is_ident0((unsigned char)s[i + 1]) && !(i > 0 && is_word((unsigned char)s[i - 1]))) {
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            if (ps_in(s + i + 1, e - i - 1, PS_OPS, (int)(sizeof(PS_OPS) / sizeof(PS_OPS[0])))) emit(o, SK_CONST, i, e);
            else emit(o, SK_VAR, i, e);                              // -Path, -Recurse: a parameter
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            cmd = ch == '{';
            i++;
            continue;
        }
        if (ch == ';' || ch == '|' || ch == '&') { cmd = 1; i++; continue; }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]) && !(i > 0 && s[i - 1] == '.'))) {
            int e = ps_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (is_ident0(ch)) {
            int in_type = st->depth > 0 && st->stack[st->depth - 1] == ']';
            int e = i;
            int has_dash = 0;
            while (e < len) {
                if (is_word((unsigned char)s[e])) e++;
                else if (s[e] == '-' && e + 1 < len && is_ident0((unsigned char)s[e + 1])) { has_dash = 1; e++; }
                else if (in_type && s[e] == '.' && e + 1 < len && is_ident0((unsigned char)s[e + 1])) e++;
                else break;
            }
            const char* w = s + i;
            int wn = e - i;
            int prop = (i > 0 && s[i - 1] == '.') || (i >= 2 && s[i - 2] == ':' && s[i - 1] == ':');
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (prop) kind = call ? SK_FN : (all_caps(w, wn) ? SK_CONST : SK_ID);
            else if (has_dash) kind = SK_FN;                       // Get-ChildItem
            else if (in_type) kind = SK_TY;                        // [System.IO.File]
            else if (ps_in(w, wn, PS_KW, (int)(sizeof(PS_KW) / sizeof(PS_KW[0])))) kind = SK_KW;
            else if (ps_in(w, wn, PS_CONST, (int)(sizeof(PS_CONST) / sizeof(PS_CONST[0])))) kind = SK_CONST;
            else if (cmd) kind = SK_FN;                            // a bare command name
            else kind = SK_ID;
            if (!prop) {
                if (wn == 8 && ieq(w, wn, "function")) decl = 1;
                else if ((wn == 5 && ieq(w, wn, "class")) || (wn == 4 && ieq(w, wn, "enum"))) decl = 2;
            }
            emit(o, kind, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (!is_space(ch)) cmd = 0;
        i++;
    }
}

static int ps_in_bat(const char* w, int n, const char* const* arr, size_t count) {
    for (size_t k = 0; k < count; k++) if (ieq(w, n, arr[k])) return 1;
    return 0;
}

// Batch (.bat, .cmd): commands are case-insensitive; a command starts at the beginning of a line and
// after @, &, |, (, and the other separators
static const char* const BAT_KW[]    = { "do", "else", "equ", "errorlevel", "exist", "for", "geq", "goto", "gtr", "if",
                                         "in", "leq", "lss", "neq", "not", "defined", "call", "exit" };
static const char* const BAT_CONST[] = { "setlocal", "endlocal", "enabledelayedexpansion", "disabledelayedexpansion",
                                         "nul" };
static const char* const BAT_LIB[]   = { "assoc", "attrib", "cd", "chdir", "choice", "cls", "cmd", "copy", "date", "del",
                                         "dir", "echo", "erase", "find", "findstr", "ftype", "label", "md", "mkdir",
                                         "mklink", "more", "move", "net", "path", "pause", "popd", "powershell", "prompt",
                                         "pushd", "rd", "reg", "ren", "rename", "rmdir", "robocopy", "sc", "set",
                                         "shift", "sort", "start", "tasklist", "taskkill", "time", "title", "tree", "type",
                                         "ver", "vol", "where", "xcopy" };

static int bat_word_char(int c) {
    return c && !is_space(c) && !strchr("&|<>()\"%!,;=^", c);
}

static void lex_bat(SynRunList* o, const char* s, int len, SynState* st) {
    (void)st;                                        // Batch has no multi-line state
    int i = 0;
    int cmd = 1;                                     // a command name may start here
    int after_in = 0;                                // the previous word was "in": "(" opens a file list
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '@' && cmd) { emit(o, SK_PP, i, i + 1); i++; continue; }      // @echo off
        if (ch == ':' && cmd && i + 1 < len && s[i + 1] == ':') { emit(o, SK_COM, i, len); return; }   // :: comment
        if (ch == ':' && (cmd || (i > 0 && is_space((unsigned char)s[i - 1]))) && i + 1 < len &&
            !is_space((unsigned char)s[i + 1])) {                          // :label, goto :eof
            int e = i + 1;
            while (e < len && bat_word_char((unsigned char)s[e])) e++;
            emit(o, SK_FN, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == '%') {
            if (i + 2 < len && s[i + 1] == '%' && isalpha((unsigned char)s[i + 2])) {   // %%i loop variable
                emit(o, SK_VAR, i, i + 3);
                i += 3;
                cmd = 0;
                continue;
            }
            if (i + 1 < len && (s[i + 1] == '*' || is_dig((unsigned char)s[i + 1]))) {  // %1, %*
                emit(o, SK_VAR, i, i + 2);
                i += 2;
                cmd = 0;
                continue;
            }
            if (i + 1 < len && s[i + 1] == '~') {                           // %~dp0, %~nx1
                int e = i + 2;
                while (e < len && isalpha((unsigned char)s[e])) e++;
                if (e < len && is_dig((unsigned char)s[e])) e++;
                emit(o, SK_VAR, i, e);
                i = e;
                cmd = 0;
                continue;
            }
            int e = i + 1;                                                  // %NAME%
            while (e < len && s[e] != '%' && bat_word_char((unsigned char)s[e])) e++;
            if (e > i + 1 && e < len && s[e] == '%') {
                emit(o, SK_VAR, i, e + 1);
                i = e + 1;
                cmd = 0;
                continue;
            }
            emit(o, SK_PP, i, i + 1);                                       // a lone %
            i++;
            cmd = 0;
            continue;
        }
        if (ch == '!') {                                                    // !NAME! delayed expansion
            int e = i + 1;
            while (e < len && s[e] != '!' && bat_word_char((unsigned char)s[e])) e++;
            if (e > i + 1 && e < len && s[e] == '!') {
                emit(o, SK_VAR, i, e + 1);
                i = e + 1;
                cmd = 0;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '"') {                                                    // "text": no escapes
            int e = i + 1;
            while (e < len && s[e] != '"') e++;
            e = e < len ? e + 1 : len;
            emit(o, SK_STR, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == '&' || ch == '|') {                                       // separators: & && | ||
            int e = i + 1;
            if (e < len && s[e] == ch) e++;
            emit(o, SK_PP, i, e);
            i = e;
            cmd = 1;
            continue;
        }
        if (ch == '>' || ch == '<') {                                       // redirection: > >> < >&
            int e = i + 1;
            if (e < len && (s[e] == ch || s[e] == '&')) e++;
            emit(o, SK_PP, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == '(' || ch == ')') {                                       // blocks and groups
            emit(o, SK_B0, i, i + 1);
            cmd = ch == '(' && !after_in;
            after_in = 0;
            i++;
            continue;
        }
        if (ch == '/' && i + 1 < len && (isalpha((unsigned char)s[i + 1]) || s[i + 1] == '?')) {   // /a, /s, /?
            int e = i + 2;
            while (e < len && bat_word_char((unsigned char)s[e])) e++;
            emit(o, SK_VAR, i, e);
            i = e;
            cmd = 0;
            continue;
        }
        if (ch == ',' || ch == ';' || ch == '=' || ch == '^') { i++; continue; }
        if (!bat_word_char(ch)) { i++; continue; }
        int e = i;
        while (e < len && bat_word_char((unsigned char)s[e])) e++;
        const char* w = s + i;
        int wn = e - i;
        if (wn == 3 && ieq(w, wn, "rem") && cmd && (e == len || is_space((unsigned char)s[e]))) {
            emit(o, SK_COM, i, len);                                        // REM comment
            return;
        }
        int all_digits = 1;
        for (int k = 0; k < wn; k++) if (!is_dig((unsigned char)w[k])) { all_digits = 0; break; }
        int kind;
        if (all_digits) kind = SK_NUM;
        else if (ps_in_bat(w, wn, BAT_KW, sizeof(BAT_KW) / sizeof(BAT_KW[0]))) kind = SK_KW;
        else if (cmd && ps_in_bat(w, wn, BAT_CONST, sizeof(BAT_CONST) / sizeof(BAT_CONST[0]))) kind = SK_CONST;
        else if (cmd && ps_in_bat(w, wn, BAT_LIB, sizeof(BAT_LIB) / sizeof(BAT_LIB[0]))) kind = SK_LIB;
        else if (cmd) kind = SK_FN;                                         // an external program
        else kind = SK_ID;
        emit(o, kind, i, e);
        after_in = ieq(w, wn, "in");
        if (cmd) cmd = 0;
        if (kind == SK_KW && (ieq(w, wn, "else") || ieq(w, wn, "do"))) cmd = 1;   // else echo x, do echo %%i
        i = e;
    }
}

// F#
static const char* const FS_KW[]    = { "do", "done", "downto", "elif", "else", "end", "finally", "for", "if", "in",
                                        "match", "return", "return!", "to", "try", "while", "with", "when", "yield",
                                        "yield!", "then", "begin" };
static const char* const FS_CONST[] = { "abstract", "and", "as", "assert", "base", "class", "const", "default", "delegate",
                                        "exception", "extern", "false", "function", "fun", "inherit", "inline", "interface",
                                        "internal", "lazy", "let", "member", "module", "mutable", "namespace", "new", "not",
                                        "null", "of", "open", "or", "override", "private", "public", "rec", "static",
                                        "struct", "true", "type", "upcast", "downcast", "use", "val", "void", "land",
                                        "lor", "lsl", "lsr", "lxor", "asr", "mod" };
// modifiers that may sit between "let" or "member" and the name
static const char* const FS_MODIFIERS[] = { "mutable", "rec", "inline", "private", "public", "internal", "static" };
// common library functions, colored as library calls
static const char* const FS_LIB[]   = { "async", "box", "bool", "byte", "char", "double", "eprintf", "eprintfn",
                                        "failwith", "float", "fst", "ignore", "int", "int64", "invalidArg", "not", "printf",
                                        "printfn", "ref", "seq", "snd", "sprintf", "string", "unbox" };

// FS_NUMBER: 0x / 0o / 0b literals, decimal with '_', fraction, exponent, then a type suffix (y, l, n, f, m, lf, ...)
static int fs_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXoObB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && isalpha((unsigned char)s[p])) p++;
    return p;
}

// escape at the backslash s[i]: \n, \t, \" ..., \xHH, \uHHHH, \UHHHHHHHH, trigraph \DDD; returns end
static int fs_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    int c = (unsigned char)s[p];
    int nh = c == 'u' ? 4 : c == 'U' ? 8 : c == 'x' ? 2 : 0;
    if (nh) {
        for (int k = 1; k <= nh; k++)
            if (p + k >= len || !is_hex((unsigned char)s[p + k])) return p + 1;
        return p + 1 + nh;
    }
    if (is_dig(c)) {
        int e = p;
        for (int k = 0; k < 3 && e < len && is_dig((unsigned char)s[e]); k++) e++;
        return e;
    }
    return p + 1;
}

// the body of a string from 'from'. mode '"' (escapes), 'T' (triple-quoted), 'V' (verbatim @"..."). interp:
// {expr} is colored and {{ }} are literal braces. An open string stays in st->quote with st->fs_interp.
static int fs_str_body(SynRunList* o, const char* s, int len, int seg, int from, int mode, int interp, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (mode == '"' && c == '\\' && k + 1 < len) {
            int e = fs_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (mode == 'V' && c == '"' && k + 1 < len && s[k + 1] == '"') {   // "" inside @"..."
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (interp && c == '{') {
            if (k + 1 < len && s[k + 1] == '{') { k += 2; continue; }
            int e = py_interp_end(s, len, k);
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (interp && c == '}' && k + 1 < len && s[k + 1] == '}') { k += 2; continue; }
        if (mode == '"' && c == '"') {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        if (mode == 'V' && c == '"') {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        if (mode == 'T' && c == '"' && k + 2 < len && s[k + 1] == '"' && s[k + 2] == '"') {
            emit(o, SK_STR, seg, k + 3);
            st->quote = 0;
            return k + 3;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (mode) {
        st->quote = (uint8_t)mode;
        st->fs_interp = (uint8_t)interp;
    }
    return len;
}

// (* ... *) comments nest: 'depth' counts the open ones
static int fs_comment_body(SynRunList* o, const char* s, int len, int seg, int from, int depth, SynState* st) {
    int k = from;
    while (k < len) {
        if (k + 1 < len && s[k] == '(' && s[k + 1] == '*') { depth++; k += 2; continue; }
        if (k + 1 < len && s[k] == '*' && s[k + 1] == ')') {
            depth--;
            k += 2;
            if (depth == 0) {
                emit(o, SK_COM, seg, k);
                st->block = 0;
                st->fs_depth = 0;
                return k;
            }
            continue;
        }
        k++;
    }
    emit(o, SK_COM, seg, len);
    st->block = 1;
    st->fs_depth = (uint8_t)depth;
    return len;
}

static void lex_fs(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                       // 1: value or function name, 2: type name, 3: module, namespace or open
    if (st->block) {
        i = fs_comment_body(o, s, len, 0, 0, st->fs_depth, st);
        if (st->block) return;
    } else if (st->quote) {
        int m = st->quote;
        st->quote = 0;
        i = fs_str_body(o, s, len, 0, 0, m, st->fs_interp, st);
        if (st->quote) return;
    }
    if (len > 0 && s[0] == '#' && i == 0) {          // #if DEBUG, #else, #endif
        emit(o, SK_PP, 0, len);
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '(' && i + 1 < len && s[i + 1] == '*' && !(i + 2 < len && s[i + 2] == ')')) {
            i = fs_comment_body(o, s, len, i, i + 2, 1, st);
            if (st->block) return;
            continue;
        }
        if (ch == '"' && i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {          // """ triple-quoted
            emit(o, SK_STR, i, i + 3);
            i = fs_str_body(o, s, len, i, i + 3, 'T', 0, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '"') {
            i = fs_str_body(o, s, len, i, i + 1, '"', 0, st);
            if (st->quote) return;
            continue;
        }
        if ((ch == '@' || ch == '$') && i + 1 < len &&
            (s[i + 1] == '"' || ((s[i + 1] == '@' || s[i + 1] == '$') && i + 2 < len && s[i + 2] == '"'))) {
            // @"verbatim", $"interpolated", $@"..." and @$"...": prefixes in either order
            int p = i, verb = 0, interp = 0;
            while (p < len && p < i + 2 && (s[p] == '@' || s[p] == '$')) {
                if (s[p] == '@') verb = 1;
                else interp = 1;
                p++;
            }
            if (p < len && s[p] == '"') {
                emit(o, SK_STR, i, p + 1);
                i = fs_str_body(o, s, len, i, p + 1, verb ? 'V' : '"', interp, st);
                if (st->quote) return;
                continue;
            }
        }
        if (ch == '\'') {
            if (i + 1 < len && s[i + 1] == '\\') {                       // '\n', '\u0041'
                int e = fs_escape_end(s, len, i + 1);
                if (e < len && s[e] == '\'') { emit(o, SK_STR, i, e + 1); i = e + 1; continue; }
            } else if (i + 2 < len && s[i + 2] == '\'') {                 // 'x'
                emit(o, SK_STR, i, i + 3);
                i += 3;
                continue;
            } else if (i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // 'T: a type variable
                int e = i + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_TY, i, e);
                i = e;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '`' && i + 1 < len) {                                  // ``quoted name``
            int k = i + 1;
            while (k < len && s[k] != '`') k++;
            if (k < len) { emit(o, SK_ID, i, k + 1); i = k + 1; continue; }
        }
        if (ch == '[' && i + 1 < len && s[i + 1] == '<') { emit(o, SK_PP, i, i + 2); i += 2; continue; }   // [<Attr>]
        if (ch == '>' && i + 1 < len && s[i + 1] == ']') { emit(o, SK_PP, i, i + 2); i += 2; continue; }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = fs_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';
            int call = is_call(s, len, e);
            int was = decl;
            int kind;
            // "let mutable f", "member private this.X": modifiers keep the declaration pending
            int modifier = IN(w, wn, FS_MODIFIERS) && !prop;
            if (modifier && was == 1) { emit(o, SK_CONST, i, e); i = e; continue; }
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (was == 1) {
                int j = e;
                while (j < len && is_space((unsigned char)s[j])) j++;
                kind = (j < len && (is_ident0((unsigned char)s[j]) || s[j] == '(')) ? SK_FN : SK_ID;
                if (j < len && s[j] == '.') decl = 1;                    // member this.Name: the name follows the dot
            }
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, FS_KW)) kind = SK_KW;
            else if (IN(w, wn, FS_CONST)) kind = SK_CONST;
            else if (IN(w, wn, FS_LIB)) kind = SK_LIB;
            else if (w[0] >= 'A' && w[0] <= 'Z') kind = all_caps(w, wn) && wn >= 3 ? SK_CONST : SK_TY;   // types, Some, None
            else if (call) kind = SK_FN;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 3 && memcmp(w, "let", 3) == 0) decl = 1;
                else if (wn == 6 && memcmp(w, "member", 6) == 0) decl = 1;
                else if (wn == 3 && memcmp(w, "and", 3) == 0) decl = 1;
                else if (wn == 4 && memcmp(w, "type", 4) == 0) decl = 2;
                else if ((wn == 6 && memcmp(w, "module", 6) == 0) || (wn == 9 && memcmp(w, "namespace", 9) == 0) ||
                         (wn == 4 && memcmp(w, "open", 4) == 0)) decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Dart
static const char* const DT_KW[]    = { "assert", "await", "break", "case", "catch", "continue", "default", "do", "else",
                                        "finally", "for", "if", "rethrow", "return", "switch", "throw", "try", "while",
                                        "yield" };
static const char* const DT_CONST[] = { "abstract", "as", "async", "class", "const", "enum", "export", "extends",
                                        "extension", "factory", "false", "final", "implements", "import", "in", "interface",
                                        "is", "late", "library", "mixin", "new", "null", "on", "operator", "part", "required",
                                        "static", "super", "this", "true", "typedef", "var", "with" };
static const char* const DT_TYPES[] = { "bool", "double", "dynamic", "int", "num", "void", "Never" };

// escape at the backslash s[i]: \n, \x41, \u0041, \u{1F600} or one character; returns end
static int dt_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'x' && p + 2 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2])) return p + 3;
    if (s[p] == 'u') {
        if (p + 1 < len && s[p + 1] == '{') {
            for (int k = p + 2; k < len; k++) if (s[k] == '}') return k + 1;
            return p + 1;
        }
        if (p + 4 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2]) &&
            is_hex((unsigned char)s[p + 3]) && is_hex((unsigned char)s[p + 4]))
            return p + 5;
    }
    return p + 1;
}

// body of a string from 'from', closed by q (triple: by three q). Raw strings have no escapes.
// $name and ${expr} interpolate. An open triple-quoted string stays in st->quote, st->da_flags.
static int dt_str_body(SynRunList* o, const char* s, int len, int seg, int from, int q, int triple, int raw,
                       SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (!raw && c == '\\' && k + 1 < len) {
            int e = dt_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (!raw && c == '$' && k + 1 < len) {
            if (s[k + 1] == '{') {
                int e = py_interp_end(s, len, k + 1);
                if (e > 0) {
                    emit(o, SK_STR, seg, k);
                    emit(o, SK_INTERP, k, e);
                    k = e;
                    seg = e;
                    continue;
                }
            } else if (is_ident0((unsigned char)s[k + 1])) {
                int e = k + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (c == q) {
            if (!triple) {
                emit(o, SK_STR, seg, k + 1);
                st->quote = 0;
                return k + 1;
            }
            if (k + 2 < len && s[k + 1] == q && s[k + 2] == q) {
                emit(o, SK_STR, seg, k + 3);
                st->quote = 0;
                return k + 3;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (triple) {
        st->quote = (uint8_t)q;
        st->da_flags = (uint8_t)(1 | (raw ? 2 : 0));
    }
    return len;
}

// DT_NUMBER: hex, decimal with fraction and exponent
static int dt_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && (s[p + 1] == 'x' || s[p + 1] == 'X')) {
        p += 2;
        while (p < len && is_hex((unsigned char)s[p])) p++;
        return p;
    }
    while (p < len && is_dig((unsigned char)s[p])) p++;
    if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
        p++;
        while (p < len && is_dig((unsigned char)s[p])) p++;
    }
    int e = exp_end(s, len, p);
    if (e >= 0) p = e;
    return p;
}

static void lex_dart(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                        // 1: name follows a modifier, 2: class-like name, 3: library name
    if (st->block) {                     // /* ... */ comments nest, as in Rust
        i = rs_comment_body(o, s, len, 0, 0, st->rs_depth, st);
        if (st->block) return;
    } else if (st->quote) {              // a triple-quoted string from the line above
        int q = st->quote;
        st->quote = 0;
        i = dt_str_body(o, s, len, 0, 0, q, 1, st->da_flags & 2, st);
        if (st->quote) return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            i = rs_comment_body(o, s, len, i, i + 2, 1, st);
            if (st->block) return;
            continue;
        }
        if (ch == '\'' || ch == '"') {
            int triple = i + 2 < len && s[i + 1] == ch && s[i + 2] == ch;
            if (triple) {
                emit(o, SK_STR, i, i + 3);
                i = dt_str_body(o, s, len, i + 3, i + 3, ch, 1, 0, st);
            } else {
                if (unterminated(s, len, i, ch)) {
                    emit(o, SK_BAD, i, len);
                    return;
                }
                i = dt_str_body(o, s, len, i, i + 1, ch, 0, 0, st);
            }
            if (st->quote) return;
            continue;
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // @override
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_PP, i, e);
            i = e;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]))) {
            int e = dt_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            // r'...' and r"...": raw strings (r'''...''' too)
            if (wn == 1 && w[0] == 'r' && e < len && (s[e] == '\'' || s[e] == '"')) {
                int q = s[e];
                int triple = e + 2 < len && s[e + 1] == q && s[e + 2] == q;
                if (triple) {
                    emit(o, SK_STR, i, e + 3);
                    i = dt_str_body(o, s, len, e + 3, e + 3, q, 1, 1, st);
                } else {
                    i = dt_str_body(o, s, len, i, e + 1, q, 0, 1, st);
                }
                if (st->quote) return;
                continue;
            }
            int prop = i > 0 && s[i - 1] == '.';
            int named = st->depth > 0 && st->stack[st->depth - 1] == ')' && e < len && s[e] == ':';   // f(name: value)
            int was = decl;
            int call = is_call(s, len, e);
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (named) kind = SK_VAR;
            else if (was == 1) kind = call ? SK_FN : SK_ID;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, DT_KW)) kind = SK_KW;
            else if (IN(w, wn, DT_CONST)) kind = SK_CONST;
            else if (IN(w, wn, DT_TYPES)) kind = SK_TY;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // classes, List, String
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop && !named) {
                if ((wn == 5 && memcmp(w, "class", 5) == 0) || (wn == 5 && memcmp(w, "mixin", 5) == 0) ||
                    (wn == 4 && memcmp(w, "enum", 4) == 0) || (wn == 9 && memcmp(w, "extension", 9) == 0) ||
                    (wn == 7 && memcmp(w, "typedef", 7) == 0))
                    decl = 2;
                else if ((wn == 6 && memcmp(w, "import", 6) == 0) || (wn == 4 && memcmp(w, "part", 4) == 0) ||
                         (wn == 7 && memcmp(w, "library", 7) == 0))
                    decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Kotlin
static const char* const KT_KW[]    = { "break", "catch", "continue", "do", "else", "finally", "for", "if", "return",
                                        "throw", "try", "when", "while" };
static const char* const KT_CONST[] = { "abstract", "actual", "annotation", "as", "class", "companion", "const", "crossinline",
                                        "data", "enum", "expect", "external", "false", "final", "fun", "import", "in", "infix",
                                        "inline", "inner", "interface", "internal", "is", "lateinit", "noinline", "null",
                                        "object", "open", "operator", "out", "override", "package", "private", "protected",
                                        "public", "reified", "sealed", "super", "suspend", "tailrec", "this", "throw", "true",
                                        "typealias", "val", "var", "vararg" };

// escape at the backslash s[i]: \n, \t, \$, \uXXXX or one character; returns end
static int kt_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'u' && p + 4 < len && is_hex((unsigned char)s[p + 1]) && is_hex((unsigned char)s[p + 2]) &&
        is_hex((unsigned char)s[p + 3]) && is_hex((unsigned char)s[p + 4]))
        return p + 5;
    return p + 1;
}

// body of a string from 'from'. Regular strings (triple 0) have escapes and end at '"' on this line;
// raw triple-quoted strings have no escapes and end at """. $name and ${expr} interpolate in both.
// An open raw string stays in st->quote with st->kt_triple set.
static int kt_str_body(SynRunList* o, const char* s, int len, int seg, int from, int triple, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (!triple && c == '\\' && k + 1 < len) {
            int e = kt_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (c == '$' && k + 1 < len) {
            if (s[k + 1] == '{') {
                int e = py_interp_end(s, len, k + 1);
                if (e > 0) {
                    emit(o, SK_STR, seg, k);
                    emit(o, SK_INTERP, k, e);
                    k = e;
                    seg = e;
                    continue;
                }
            } else if (is_ident0((unsigned char)s[k + 1])) {
                int e = k + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (c == '"') {
            if (!triple) {
                emit(o, SK_STR, seg, k + 1);
                st->quote = 0;
                return k + 1;
            }
            if (k + 2 < len && s[k + 1] == '"' && s[k + 2] == '"') {
                emit(o, SK_STR, seg, k + 3);
                st->quote = 0;
                return k + 3;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (triple) {
        st->quote = '"';
        st->kt_triple = 1;
    }
    return len;
}

// KT_NUMBER: hex and binary with '_', decimal with fraction and exponent, then an L, f or u suffix
static int kt_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXbB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
    } else {
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
            p++;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
        int e = exp_end(s, len, p);
        if (e >= 0) p = e;
    }
    while (p < len && in_set((unsigned char)s[p], "LlFfuU")) p++;
    return p;
}

// is the name ending at e followed (after blanks) by a single '=': a named argument such as f(name = value)
static int kt_named_arg(const char* s, int start, int len, int e) {
    int p = start - 1;
    while (p >= 0 && is_space((unsigned char)s[p])) p--;
    if (p < 0 || (s[p] != '(' && s[p] != ',')) return 0;          // the name must start an argument
    int j = e;
    while (j < len && is_space((unsigned char)s[j])) j++;
    return j < len && s[j] == '=' && !(j + 1 < len && s[j + 1] == '=');
}

static void lex_kt(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                         // 1: fun name, 2: class-like name, 3: package or import
    if (st->block) {                      // /* ... */ comments nest, as in Rust
        i = rs_comment_body(o, s, len, 0, 0, st->rs_depth, st);
        if (st->block) return;
    } else if (st->quote) {               // a raw string from the line above
        st->quote = 0;
        i = kt_str_body(o, s, len, 0, 0, 1, st);
        if (st->quote) return;
    } else if (len >= 2 && s[0] == '#' && s[1] == '!') {
        emit(o, SK_COM, 0, len);          // script shebang
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            i = rs_comment_body(o, s, len, i, i + 2, 1, st);
            if (st->block) return;
            continue;
        }
        if (ch == '"') {
            if (i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {          // """ raw string
                emit(o, SK_STR, i, i + 3);
                i = kt_str_body(o, s, len, i + 3, i + 3, 1, st);
            } else {
                if (unterminated(s, len, i, '"')) {
                    emit(o, SK_BAD, i, len);
                    return;
                }
                i = kt_str_body(o, s, len, i, i + 1, 0, st);
            }
            if (st->quote) return;
            continue;
        }
        if (ch == '\'') {                                                    // 'a', '\n', '\u0041'
            if (i + 1 < len && s[i + 1] == '\\') {
                int e = kt_escape_end(s, len, i + 1);
                if (e < len && s[e] == '\'') { emit(o, SK_STR, i, e + 1); i = e + 1; continue; }
            } else if (i + 2 < len && s[i + 2] == '\'') {
                emit(o, SK_STR, i, i + 3);
                i += 3;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            if (i > 0 && is_word((unsigned char)s[i - 1])) {                  // return@label: a label
                emit(o, SK_PP, i, i + 1);
                emit(o, SK_FN, i + 1, e);
            } else {
                emit(o, SK_PP, i, e);                                          // @Annotation
            }
            i = e;
            continue;
        }
        if (ch == '`') {                                                     // `quoted name`
            int k = i + 1;
            while (k < len && s[k] != '`') k++;
            if (k < len) { emit(o, SK_ID, i, k + 1); i = k + 1; continue; }
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]) && !(i > 0 && s[i - 1] == '.'))) {
            int e = kt_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';
            int label = e < len && s[e] == '@' && !IN(w, wn, KT_KW);          // loop@ for ...: a label, not return@
            int named = st->depth > 0 && st->stack[st->depth - 1] == ')' && !prop && kt_named_arg(s, i, len, e);
            int call = is_call(s, len, e);
            int was = decl;
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (label) kind = SK_FN;
            else if (named) kind = SK_VAR;
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, KT_KW)) kind = SK_KW;
            else if (IN(w, wn, KT_CONST)) kind = SK_CONST;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // Int, String, Foo()
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 3 && memcmp(w, "fun", 3) == 0) decl = 1;
                else if ((wn == 5 && memcmp(w, "class", 5) == 0) || (wn == 9 && memcmp(w, "interface", 9) == 0) ||
                         (wn == 6 && memcmp(w, "object", 6) == 0) || (wn == 9 && memcmp(w, "typealias", 9) == 0))
                    decl = 2;
                else if ((wn == 7 && memcmp(w, "package", 7) == 0) || (wn == 6 && memcmp(w, "import", 6) == 0))
                    decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Swift
static const char* const SW_KW[]    = { "break", "case", "catch", "continue", "default", "defer", "do", "else",
                                        "fallthrough", "for", "guard", "if", "in", "repeat", "return", "switch", "throw",
                                        "try", "where", "while", "await" };
static const char* const SW_CONST[] = { "as", "associatedtype", "actor", "any", "async", "class", "convenience",
                                        "deinit", "dynamic", "enum", "extension", "fileprivate", "final", "func", "import",
                                        "indirect", "init", "inout", "internal", "is", "isolated", "lazy", "let", "mutating",
                                        "nonmutating", "nonisolated", "open", "operator", "optional", "override",
                                        "precedencegroup", "private", "protocol", "public", "required", "rethrows", "some",
                                        "static", "struct", "subscript", "super", "throws", "typealias", "unowned", "var",
                                        "weak", "false", "nil", "self", "Self", "true" };

// escape at the backslash s[i] in a string: \n, \", \u{1F600} or one character; returns end
static int sw_escape_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p >= len) return len;
    if (s[p] == 'u' && p + 1 < len && s[p + 1] == '{') {
        for (int k = p + 2; k < len; k++) if (s[k] == '}') return k + 1;
        return p + 1;
    }
    return p + 1;
}

// body of a string from 'from'. triple: closed by """ (multi-line); otherwise by '"' on this line.
// \(expr) is an interpolation. An open triple-quoted string stays in st->quote with st->sw_triple set.
static int sw_str_body(SynRunList* o, const char* s, int len, int seg, int from, int triple, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len) {
            if (s[k + 1] == '(') {
                int e = ps_group_end(s, len, k + 1, '(', ')');
                if (e > 0) {
                    emit(o, SK_STR, seg, k);
                    emit(o, SK_INTERP, k, e);
                    k = e;
                    seg = e;
                    continue;
                }
            }
            int e = sw_escape_end(s, len, k);
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, e);
            k = e;
            seg = e;
            continue;
        }
        if (c == '"') {
            if (!triple) {
                emit(o, SK_STR, seg, k + 1);
                st->quote = 0;
                return k + 1;
            }
            if (k + 2 < len && s[k + 1] == '"' && s[k + 2] == '"') {
                emit(o, SK_STR, seg, k + 3);
                st->quote = 0;
                st->sw_triple = 0;
                return k + 3;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    if (triple) {
        st->quote = '"';
        st->sw_triple = 1;
    }
    return len;
}

// SW_NUMBER: hex, octal and binary with '_', decimal with fraction and exponent
static int sw_number_end(const char* s, int len, int i) {
    int p = i;
    if (s[p] == '0' && p + 1 < len && in_set((unsigned char)s[p + 1], "xXoObB")) {
        p += 2;
        while (p < len && (is_hex((unsigned char)s[p]) || s[p] == '_')) p++;
        return p;
    }
    while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
        p++;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    }
    int e = exp_end(s, len, p);
    if (e >= 0) p = e;
    return p;
}

// a label argument: name: value inside a call, where the name follows '(' or ','
static int sw_named_arg(const char* s, int start, int len, int e) {
    int p = start - 1;
    while (p >= 0 && is_space((unsigned char)s[p])) p--;
    if (p < 0 || (s[p] != '(' && s[p] != ',')) return 0;
    return e < len && s[e] == ':' && !(e + 1 < len && s[e + 1] == ':');
}

static void lex_swift(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int decl = 0;                         // 1: func name, 2: type name, 3: import
    if (st->block) {                      // /* ... */ comments nest, as in Rust
        i = rs_comment_body(o, s, len, 0, 0, st->rs_depth, st);
        if (st->block) return;
    } else if (st->quote) {               // a multi-line string from the line above
        st->quote = 0;
        i = sw_str_body(o, s, len, 0, 0, 1, st);
        if (st->quote) return;
    } else if (len >= 2 && s[0] == '#' && s[1] == '!') {
        emit(o, SK_COM, 0, len);          // script shebang
        return;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            i = rs_comment_body(o, s, len, i, i + 2, 1, st);
            if (st->block) return;
            continue;
        }
        if (ch == '"') {
            if (i + 2 < len && s[i + 1] == '"' && s[i + 2] == '"') {          // """ multi-line string
                emit(o, SK_STR, i, i + 3);
                i = sw_str_body(o, s, len, i + 3, i + 3, 1, st);
            } else {
                if (unterminated(s, len, i, '"')) {
                    emit(o, SK_BAD, i, len);
                    return;
                }
                i = sw_str_body(o, s, len, i, i + 1, 0, st);
            }
            if (st->quote) return;
            continue;
        }
        if (ch == '#') {
            int n = 0;                                                        // #"raw"#, ##"raw"##
            while (i + n < len && s[i + n] == '#') n++;
            if (i + n < len && s[i + n] == '"') {
                int q = i + n + 1;
                int k = q;
                while (k < len) {
                    if (s[k] == '"') {
                        int m = 0;
                        while (m < n && k + 1 + m < len && s[k + 1 + m] == '#') m++;
                        if (m == n) { k = k + 1 + n; break; }
                    }
                    k++;
                }
                if (k > len) k = len;
                emit(o, SK_STR, i, k);
                i = k;
                continue;
            }
            if (i + 1 < len && is_ident0((unsigned char)s[i + 1])) {         // #if, #selector, #available
                int e = i + 1;
                while (e < len && is_word((unsigned char)s[e])) e++;
                emit(o, SK_PP, i, e);
                i = e;
                continue;
            }
        }
        if (ch == '@' && i + 1 < len && is_ident0((unsigned char)s[i + 1])) {   // @escaping, @MainActor
            int e = i + 1;
            while (e < len && is_word((unsigned char)s[e])) e++;
            emit(o, SK_PP, i, e);
            i = e;
            continue;
        }
        if (ch == '$' && i + 1 < len && is_dig((unsigned char)s[i + 1])) {   // $0, $1: closure arguments
            int e = i + 1;
            while (e < len && is_dig((unsigned char)s[e])) e++;
            emit(o, SK_VAR, i, e);
            i = e;
            continue;
        }
        if (ch == '(' || ch == ')' || ch == '[' || ch == ']' || ch == '{' || ch == '}') {
            bracket(o, st, ch, 1, 1, i);
            decl = 0;
            i++;
            continue;
        }
        if (is_dig(ch) || (ch == '.' && i + 1 < len && is_dig((unsigned char)s[i + 1]) && !(i > 0 && s[i - 1] == '.'))) {
            int e = sw_number_end(s, len, i);
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (is_ident0(ch)) {
            int e = i;
            while (e < len && is_word((unsigned char)s[e])) e++;
            const char* w = s + i;
            int wn = e - i;
            int prop = i > 0 && s[i - 1] == '.';                              // obj.name, .implicitMember
            int named = st->depth > 0 && st->stack[st->depth - 1] == ')' && !prop && sw_named_arg(s, i, len, e);
            int call = is_call(s, len, e);
            int was = decl;
            int kind;
            decl = 0;
            if (prop) kind = call ? SK_FN : SK_ID;
            else if (named) kind = SK_VAR;
            else if (was == 1) kind = SK_FN;
            else if (was == 2) kind = SK_TY;
            else if (was == 3) kind = SK_LIB;
            else if (IN(w, wn, SW_KW)) kind = SK_KW;
            else if (IN(w, wn, SW_CONST)) kind = SK_CONST;
            else if (wn >= 2 && w[0] >= 'A' && w[0] <= 'Z' && !all_caps(w, wn)) kind = SK_TY;   // String, Counter(
            else if (call) kind = SK_FN;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            if (!prop) {
                if (wn == 4 && memcmp(w, "func", 4) == 0) decl = 1;
                else if ((wn == 5 && memcmp(w, "class", 5) == 0) || (wn == 6 && memcmp(w, "struct", 6) == 0) ||
                         (wn == 4 && memcmp(w, "enum", 4) == 0) || (wn == 8 && memcmp(w, "protocol", 8) == 0) ||
                         (wn == 9 && memcmp(w, "extension", 9) == 0) || (wn == 5 && memcmp(w, "actor", 5) == 0) ||
                         (wn == 9 && memcmp(w, "typealias", 9) == 0))
                    decl = 2;
                else if (wn == 6 && memcmp(w, "import", 6) == 0) decl = 3;
            }
            emit(o, kind, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Makefile
static const char* const MK_DIRECTIVE[] = { "define", "else", "endef", "endif", "export", "ifdef", "ifeq", "ifndef",
                                             "ifneq", "include", "-include", "sinclude", "override", "undefine",
                                             "unexport", "vpath" };
// GNU make functions, as in $(wildcard *.c)
static const char* const MK_FUNC[]      = { "abspath", "addprefix", "addsuffix", "and", "basename", "call", "dir", "error",
                                            "eval", "file", "filter", "filter-out", "findstring", "firstword", "flavor",
                                            "foreach", "if", "info", "join", "lastword", "notdir", "or", "origin", "patsubst",
                                            "realpath", "shell", "sort", "strip", "subst", "suffix", "value", "warning",
                                            "wildcard", "word", "wordlist", "words" };

// index just after the group opened at s[i] ('(' or '{'), or len when it is not closed on this line
static int mk_group_end(const char* s, int len, int i) {
    char open = s[i], close = open == '(' ? ')' : '}';
    int d = 0;
    for (int k = i; k < len; k++) {
        if (s[k] == open) d++;
        else if (s[k] == close && --d == 0) return k + 1;
    }
    return len;
}

// a $-expansion at s[i] == '$': $$ (escaped), $(name args), ${name}, or a one-character automatic variable
static int mk_expand(SynRunList* o, const char* s, int len, int i) {
    if (i + 1 >= len) { emit(o, SK_VAR, i, len); return len; }
    int c = (unsigned char)s[i + 1];
    if (c == '$') { emit(o, SK_ESC, i, i + 2); return i + 2; }
    if (c == '(' || c == '{') {
        int e = mk_group_end(s, len, i + 1);
        int n = i + 2;
        while (n < e && (is_word((unsigned char)s[n]) || s[n] == '-')) n++;
        if (n > i + 2 && n < e && is_space((unsigned char)s[n]) &&
            ps_in_bat(s + i + 2, n - i - 2, MK_FUNC, sizeof(MK_FUNC) / sizeof(MK_FUNC[0]))) {
            emit(o, SK_VAR, i, i + 2);                  // $(
            emit(o, SK_FN, i + 2, n);                   // the function name
            emit(o, SK_VAR, n, e);                      // its arguments and )
        } else {
            emit(o, SK_VAR, i, e);
        }
        return e;
    }
    emit(o, SK_VAR, i, i + 2);                          // $@ $< $^ $* $X
    return i + 2;
}

// first top-level occurrence of ch in s[from..len): not inside $(...) or ${...}, and before any comment
static int mk_find(const char* s, int len, int from, char ch) {
    int d = 0;
    for (int k = from; k < len; k++) {
        if (s[k] == '$' && k + 1 < len && (s[k + 1] == '(' || s[k + 1] == '{')) { k = mk_group_end(s, len, k + 1) - 1; continue; }
        if (s[k] == '#' && d == 0) return -1;
        if (s[k] == ch && d == 0) return k;
    }
    return -1;
}

// the rest of a line from i: $-expansions and the comment
static void mk_text(SynRunList* o, const char* s, int len, int i) {
    while (i < len) {
        if (s[i] == '$') { i = mk_expand(o, s, len, i); continue; }
        if (s[i] == '#') { emit(o, SK_COM, i, len); return; }
        i++;
    }
}

static void lex_mk(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    if (st->quote == 'D') {                         // inside define ... endef: a multi-line value
        int a = 0;
        while (a < len && is_space((unsigned char)s[a])) a++;
        if (len - a >= 5 && memcmp(s + a, "endef", 5) == 0) {
            emit(o, SK_KW, a, a + 5);
            st->quote = 0;
            return;
        }
        for (int k = 0; k < len; ) k = s[k] == '$' ? mk_expand(o, s, len, k) : k + 1;
        return;
    }
    int recipe = st->mk_cont == 1 || (st->mk_cont == 0 && len > 0 && s[0] == '\t');
    if (recipe && st->mk_cont == 0) i = 1;          // the tab that starts a recipe line
    if (recipe) {                                   // a shell command line
        int cmd = 1;
        while (i < len) {
            int ch = (unsigned char)s[i];
            if (is_space(ch)) { i++; continue; }
            if (i == 1 || (cmd && (ch == '@' || ch == '-' || ch == '+'))) {
                if (ch == '@' || ch == '-' || ch == '+') { emit(o, SK_PP, i, i + 1); i++; continue; }
            }
            if (ch == '\\' && i == len - 1) { i++; continue; }      // a line continuation, not a word
            if (ch == '$') { i = mk_expand(o, s, len, i); cmd = 0; continue; }
            if (ch == '"' || ch == '\'') {
                int e = i + 1;
                while (e < len && s[e] != ch) e++;
                e = e < len ? e + 1 : len;
                emit(o, SK_STR, i, e);
                i = e;
                cmd = 0;
                continue;
            }
            if (ch == '|' || ch == ';' || ch == '&' || ch == '>' || ch == '<') {
                int e = i + 1;
                if (e < len && (s[e] == (char)ch || s[e] == '&')) e++;
                emit(o, SK_PP, i, e);
                i = e;
                cmd = 1;
                continue;
            }
            int e = i;
            while (e < len && !is_space((unsigned char)s[e]) && !strchr("$\"'|;&<>", s[e])) e++;
            if (e == i) { i++; continue; }
            if (cmd) emit(o, SK_LIB, i, e);         // the command name
            i = e;
            cmd = 0;
        }
    } else {
        int a = 0;
        while (a < len && is_space((unsigned char)s[a])) a++;
        if (a < len && s[a] == '#') { emit(o, SK_COM, a, len); }
        else {
            int e = a;
            if (e < len && s[e] == '-') e++;
            while (e < len && is_word((unsigned char)s[e])) e++;
            if (e > a && IN(s + a, e - a, MK_DIRECTIVE)) {
                emit(o, SK_KW, a, e);
                if (e - a == 6 && memcmp(s + a, "define", 6) == 0) {      // define NAME: a multi-line value
                    int n = e;
                    while (n < len && is_space((unsigned char)s[n])) n++;
                    int ne = n;
                    while (ne < len && !is_space((unsigned char)s[ne])) ne++;
                    if (ne > n) emit(o, SK_VAR, n, ne);
                    st->quote = 'D';
                    st->mk_cont = 0;
                    return;
                }
                mk_text(o, s, len, e);
            } else {
                int op = -1, op_end = -1;                                  // NAME = value, NAME ?= value, ...
                for (int k = a; k < len; k++) {
                    if (s[k] == '$' && k + 1 < len && (s[k + 1] == '(' || s[k + 1] == '{')) { k = mk_group_end(s, len, k + 1) - 1; continue; }
                    if (s[k] == '#') break;
                    if (s[k] == '=') {
                        op = (k > a && strchr(":?+!", s[k - 1])) ? k - 1 : k;
                        op_end = k + 1;
                        break;
                    }
                    if (s[k] == ':' && k + 1 < len && s[k + 1] == '=') continue;
                }
                int colon = op < 0 ? mk_find(s, len, a, ':') : -1;
                if (op >= 0) {
                    int ne = op;
                    while (ne > a && is_space((unsigned char)s[ne - 1])) ne--;
                    emit(o, SK_VAR, a, ne);                                // the variable being set
                    emit(o, SK_CONST, op, op_end);                         // = := ?= += !=
                    mk_text(o, s, len, op_end);
                } else if (colon >= 0) {                                   // target: prerequisites
                    int te = colon;
                    while (te > a && is_space((unsigned char)s[te - 1])) te--;
                    int w = a;
                    while (w < te) {
                        while (w < te && is_space((unsigned char)s[w])) w++;
                        int we = w;
                        while (we < te && !is_space((unsigned char)s[we])) we++;
                        if (we > w) {
                            int special = s[w] == '.' && we - w > 1 && isupper((unsigned char)s[w + 1]);
                            emit(o, special ? SK_CONST : (memchr(s + w, '%', (size_t)(we - w)) ? SK_VAR : SK_FN), w, we);
                        }
                        w = we;
                    }
                    emit(o, SK_PP, colon, colon + 1);                      // the rule's colon
                    mk_text(o, s, len, colon + 1);
                } else {
                    mk_text(o, s, len, a);
                }
            }
        }
    }
    int cont = len > 0 && s[len - 1] == '\\';
    st->mk_cont = (uint8_t)(cont ? (recipe ? 1 : 2) : 0);
}

// a word made of digits and dots: 3.20, 17
static int all_digits_or_dots(const char* w, int n) {
    if (n == 0) return 0;
    for (int k = 0; k < n; k++) if (!is_dig((unsigned char)w[k]) && w[k] != '.') return 0;
    return 1;
}

// CMake (commands are case-insensitive)
static const char* const CM_KW[]  = { "break", "continue", "else", "elseif", "endforeach", "endfunction", "endif",
                                      "endmacro", "endwhile", "foreach", "function", "if", "macro", "return", "while",
                                      "endwhile" };
static const char* const CM_LIB[] = { "add_compile_definitions", "add_compile_options", "add_custom_command",
                                      "add_custom_target", "add_definitions", "add_executable", "add_library",
                                      "add_link_options", "add_subdirectory", "add_test", "cmake_minimum_required",
                                      "cmake_policy", "configure_file", "enable_testing", "execute_process", "export",
                                      "fetchcontent_declare", "fetchcontent_makeavailable", "file", "find_library",
                                      "find_package", "find_path", "find_program", "get_filename_component", "include",
                                      "include_directories", "include_guard", "install", "link_directories",
                                      "list", "mark_as_advanced", "message", "option", "project", "separate_arguments",
                                      "set", "set_property", "set_source_files_properties", "set_target_properties",
                                      "string", "target_compile_definitions", "target_compile_features",
                                      "target_compile_options", "target_include_directories", "target_link_directories",
                                      "target_link_libraries", "target_link_options", "target_sources", "try_compile",
                                      "unset", "install_targets" };
// bare argument words with a fixed meaning
static const char* const CM_CONST[] = { "and", "as", "false", "imported", "interface", "languages", "not", "off", "on",
                                        "or", "private", "public", "required", "static", "shared", "module", "true",
                                        "components", "in", "lists", "parent_scope", "version" };

// a quoted argument from 'from' (after the opening quote): \n escapes and ${VAR} are colored; open ones stay in st->quote
static int cm_quoted(SynRunList* o, const char* s, int len, int seg, int from, SynState* st) {
    int k = from;
    while (k < len) {
        int c = (unsigned char)s[k];
        if (c == '\\' && k + 1 < len) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (c == '$' && k + 1 < len && s[k + 1] == '{') {
            int e = ps_group_end(s, len, k + 1, '{', '}');
            if (e > 0) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (c == '$' && k + 1 < len) {
            int n = k + 1;
            while (n < len && is_word((unsigned char)s[n])) n++;
            int env = n - k - 1 == 3 && memcmp(s + k + 1, "ENV", 3) == 0;
            int cache = n - k - 1 == 5 && memcmp(s + k + 1, "CACHE", 5) == 0;
            if (n < len && s[n] == '{' && (env || cache)) {
                int e = ps_group_end(s, len, n, '{', '}');
                if (e > 0) {
                    emit(o, SK_STR, seg, k);
                    emit(o, SK_VAR, k, e);
                    k = e;
                    seg = e;
                    continue;
                }
            }
            if (s[k + 1] == '<') {
                int e = k + 2, d = 1;
                while (e < len && d > 0) {
                    if (s[e] == '<') d++;
                    else if (s[e] == '>') d--;
                    e++;
                }
                emit(o, SK_STR, seg, k);
                emit(o, SK_INTERP, k, e);
                k = e;
                seg = e;
                continue;
            }
        }
        if (c == '"') {
            emit(o, SK_STR, seg, k + 1);
            st->quote = 0;
            return k + 1;
        }
        k++;
    }
    emit(o, SK_STR, seg, len);
    st->quote = '"';
    return len;
}

static void lex_cmake(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    int first = 1;                      // nothing but blanks so far: a command name may start here
    int var_next = 0;                   // the next argument is a variable name (set, option, unset)
    int target_next = 0;                // the next argument is a target or function name
    if (st->lua_long == 1) {            // a #[[ ... ]] comment from the line above
        int end = lua_long_close(s, len, 0, st->lua_level);
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end);
        st->lua_long = 0;
        i = end;
        first = 0;
    } else if (st->lua_long == 2) {     // a [==[ ... ]==] argument from the line above
        int end = lua_long_close(s, len, 0, st->lua_level);
        if (end < 0) { emit(o, SK_STR, 0, len); return; }
        emit(o, SK_STR, 0, end);
        st->lua_long = 0;
        i = end;
        first = 0;
    } else if (st->quote == '"') {      // a quoted argument from the line above
        i = cm_quoted(o, s, len, 0, 0, st);
        if (st->quote) return;
        first = 0;
    }

    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '#') {
            if (i + 1 < len && s[i + 1] == '[') {                    // #[[ block comment ]]
                int lvl = lua_long_level(s, len, i + 1);
                if (lvl >= 0) {
                    int end = lua_long_close(s, len, i + 3 + lvl, lvl);
                    if (end < 0) {
                        emit(o, SK_COM, i, len);
                        st->lua_long = 1;
                        st->lua_level = (uint8_t)lvl;
                        return;
                    }
                    emit(o, SK_COM, i, end);
                    i = end;
                    continue;
                }
            }
            emit(o, SK_COM, i, len);
            return;
        }
        if (ch == '"') {
            i = cm_quoted(o, s, len, i, i + 1, st);
            if (st->quote) return;
            continue;
        }
        if (ch == '[') {                                               // [[ ... ]] bracket argument
            int lvl = lua_long_level(s, len, i);
            if (lvl >= 0) {
                int end = lua_long_close(s, len, i + 2 + lvl, lvl);
                if (end < 0) {
                    emit(o, SK_STR, i, len);
                    st->lua_long = 2;
                    st->lua_level = (uint8_t)lvl;
                    return;
                }
                emit(o, SK_STR, i, end);
                i = end;
                continue;
            }
        }
        if (ch == '$') {                                               // ${VAR}, $ENV{X}, $CACHE{X}, $<genex>
            int n = i + 1;
            while (n < len && is_word((unsigned char)s[n])) n++;
            if (n < len && s[n] == '{' && (n == i + 1 || (n - i - 1 >= 3 && (memcmp(s + i + 1, "ENV", 3) == 0 || memcmp(s + i + 1, "CACHE", 5) == 0)))) {
                int e = ps_group_end(s, len, n, '{', '}');
                if (e < 0) e = len;
                emit(o, SK_VAR, i, e);
                i = e;
                continue;
            }
            if (i + 1 < len && s[i + 1] == '<') {                     // $<CONFIG:Debug>
                int e = i + 2, d = 1;
                while (e < len && d > 0) {
                    if (s[e] == '<') d++;
                    else if (s[e] == '>') d--;
                    e++;
                }
                emit(o, SK_INTERP, i, e);
                i = e;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '\\' && i + 1 < len) {                               // \$ \" \\ escapes in arguments
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            continue;
        }
        if (ch == '(' || ch == ')') {
            bracket(o, st, ch, 0, 0, i);
            i++;
            first = 0;
            continue;
        }
        if (ch == ';') { i++; first = 0; continue; }
        // a word: a command name or an unquoted argument
        int e = i;
        while (e < len && !is_space((unsigned char)s[e]) && !strchr("()#;\"$\\[", s[e])) e++;
        if (e == i) { i++; continue; }
        const char* w = s + i;
        int wn = e - i;
        int j = e;
        while (j < len && is_space((unsigned char)s[j])) j++;
        if (first && j < len && s[j] == '(') {                         // command(args)
            int kind;
            if (ps_in_bat(w, wn, CM_KW, sizeof(CM_KW) / sizeof(CM_KW[0]))) kind = SK_KW;
            else if (ps_in_bat(w, wn, CM_LIB, sizeof(CM_LIB) / sizeof(CM_LIB[0]))) kind = SK_LIB;
            else kind = SK_FN;
            emit(o, kind, i, e);
            var_next = ieq(w, wn, "set") || ieq(w, wn, "option") || ieq(w, wn, "unset");
            target_next = ieq(w, wn, "project") || ieq(w, wn, "add_executable") || ieq(w, wn, "add_library") ||
                          ieq(w, wn, "add_custom_target") || ieq(w, wn, "add_test") || ieq(w, wn, "function") ||
                          ieq(w, wn, "macro");
        } else {
            int kind;
            if (var_next) kind = SK_VAR;
            else if (target_next) kind = SK_FN;
            else if (ps_in_bat(w, wn, CM_CONST, sizeof(CM_CONST) / sizeof(CM_CONST[0]))) kind = SK_CONST;
            else if (all_digits_or_dots(w, wn)) kind = SK_NUM;
            else if (all_caps(w, wn)) kind = SK_CONST;
            else kind = SK_ID;
            emit(o, kind, i, e);
            var_next = 0;
            target_next = 0;
        }
        first = 0;
        i = e;
    }
}

static const char* const JSON_LITERALS[] = { "true", "false", "null" };

// JSON (and JSONC: // and /* */ comments)
// the closing quote of the string opening at i, or -1 when it does not close on this line
static int json_string_end(const char* s, int len, int i) {
    for (int k = i + 1; k < len; k++) {
        if (s[k] == '\\') { k++; continue; }
        if (s[k] == '"') return k + 1;
    }
    return -1;
}

// a string [i, e) in kind, with escapes (\n, \uXXXX) colored apart
static void json_string(SynRunList* o, const char* s, int i, int e, int kind) {
    int seg = i;
    int k = i + 1;
    while (k < e - 1) {
        if (s[k] == '\\' && k + 1 < e - 1) {
            int stop = (s[k + 1] == 'u') ? k + 6 : k + 2;
            if (stop > e - 1) stop = e - 1;
            emit(o, kind, seg, k);
            emit(o, SK_ESC, k, stop);
            k = stop;
            seg = stop;
            continue;
        }
        k++;
    }
    emit(o, kind, seg, e);
}

static void lex_json(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    if (st->block) {                                   // a /* */ comment from the line above
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    }
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch) || ch == ':' || ch == ',') { i++; continue; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '/') { emit(o, SK_COM, i, len); return; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '{' || ch == '}' || ch == '[' || ch == ']') { bracket(o, st, ch, 1, 1, i); i++; continue; }
        if (ch == '"') {
            int e = json_string_end(s, len, i);
            if (e < 0) { emit(o, SK_BAD, i, len); return; }
            int j = e;
            while (j < len && is_space((unsigned char)s[j])) j++;
            int key = j < len && s[j] == ':';          // "name": value
            json_string(o, s, i, e, key ? SK_ID : SK_STR);
            i = e;
            continue;
        }
        if (ch == '-' || is_dig(ch)) {                 // -12.5e+3
            int e = i;
            if (s[e] == '-') e++;
            while (e < len && is_dig((unsigned char)s[e])) e++;
            if (e < len && s[e] == '.') { e++; while (e < len && is_dig((unsigned char)s[e])) e++; }
            int x = exp_end(s, len, e);
            if (x >= 0) e = x;
            if (e == i + (s[i] == '-' ? 1 : 0)) { emit(o, SK_BAD, i, i + 1); i++; continue; }
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (isalpha(ch)) {                             // true, false, null
            int e = i;
            while (e < len && isalpha((unsigned char)s[e])) e++;
            emit(o, (IN(s + i, e - i, JSON_LITERALS)) ? SK_CONST : SK_BAD, i, e);
            i = e;
            continue;
        }
        emit(o, SK_BAD, i, i + 1);
        i++;
    }
}

// CSS
// keywords that read as values (inherit, none, flex ...); other value words stay plain
static const char* const CSS_VALUE[] = { "inherit", "initial", "unset", "revert", "revert-layer", "none", "auto",
                                         "solid", "dashed", "dotted", "transparent", "currentcolor", "block", "inline",
                                         "inline-block", "flex", "grid", "absolute", "relative", "fixed", "sticky",
                                         "static", "center", "left", "right", "top", "bottom", "normal", "bold", "italic" };

static int css_ident_start(int c) { return isalpha(c) || c == '_' || c == '-' || c >= 0x80; }
static int css_ident_char(int c)  { return isalnum(c) || c == '_' || c == '-' || c >= 0x80; }

// the closing quote of the string opening at i, or -1 when it does not close on this line
static int css_string_end(const char* s, int len, int i) {
    for (int k = i + 1; k < len; k++) {
        if (s[k] == '\\') { k++; continue; }
        if (s[k] == s[i]) return k + 1;
    }
    return -1;
}

static void css_string(SynRunList* o, const char* s, int i, int e) {
    int seg = i;
    int k = i + 1;
    while (k < e - 1) {
        if (s[k] == '\\' && k + 1 < e - 1) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        k++;
    }
    emit(o, SK_STR, seg, e);
}

static void lex_css(SynRunList* o, const char* s, int len, SynState* st) {
    int i = 0;
    if (st->block) {                                   // a /* */ comment from the line above
        int end = find2(s, len, 0, '*', '/');
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 2);
        i = end + 2;
        st->block = 0;
    }
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '*') {
            int end = find2(s, len, i + 2, '*', '/');
            if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
            emit(o, SK_COM, i, end + 2);
            i = end + 2;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            int e = css_string_end(s, len, i);
            if (e < 0) { emit(o, SK_BAD, i, len); return; }
            css_string(o, s, i, e);
            i = e;
            continue;
        }
        if (ch == ';') { st->css_at = 0; st->css_prelude = 0; i++; continue; }
        if (ch == '@' && !st->css_prelude) st->css_at = 1;
        if (ch == '{' || ch == '}' || ch == '(' || ch == ')' || ch == '[' || ch == ']') {
            if (ch == '{' && st->depth < 32) {          // a rule's block holds declarations; an @-rule's block holds rules
                uint32_t bit = (uint32_t)(st->css_at == 0) << st->depth;
                st->css_decl = (st->css_decl & ~(1u << st->depth)) | bit;
            }
            bracket(o, st, ch, 1, 1, i);
            st->css_prelude = (ch == '{' || ch == '}') ? 0 : 1;
            if (ch == '{' || ch == '}') st->css_at = 0;
            i++;
            continue;
        }
        st->css_prelude = 1;
        // inside a declaration block (even within parentheses): values and properties; otherwise selectors
        int in_block = 0;
        for (int k = st->depth - 1; k >= 0; k--) {
            if (st->stack[k] == '}') { in_block = (k < 32) ? (int)((st->css_decl >> k) & 1u) : 0; break; }
        }
        if (ch == '@' && i + 1 < len && css_ident_start((unsigned char)s[i + 1])) {       // @media, @import
            int e = i + 1;
            while (e < len && css_ident_char((unsigned char)s[e])) e++;
            emit(o, SK_KW, i, e);
            i = e;
            continue;
        }
        if (ch == '#') {                                // #id in a selector, #fff in a value
            int e = i + 1;
            while (e < len && css_ident_char((unsigned char)s[e])) e++;
            if (e > i + 1) {
                int n = e - i - 1, hex = 1;
                for (int k = i + 1; k < e; k++) if (!is_hex((unsigned char)s[k])) hex = 0;
                if (!in_block) emit(o, SK_VAR, i, e);
                else if (hex && (n == 3 || n == 4 || n == 6 || n == 8)) emit(o, SK_NUM, i, e);
                i = e;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '.' && !in_block && i + 1 < len && css_ident_start((unsigned char)s[i + 1]) && !is_dig((unsigned char)s[i + 1])) {
            int e = i + 1;                              // .class in a selector
            while (e < len && css_ident_char((unsigned char)s[e])) e++;
            emit(o, SK_FN, i, e);
            i = e;
            continue;
        }
        if (ch == ':' && !in_block && i + 1 < len) {    // :hover, ::before
            int p = i + 1;
            if (s[p] == ':') p++;
            if (p < len && css_ident_start((unsigned char)s[p])) {
                int e = p;
                while (e < len && css_ident_char((unsigned char)s[e])) e++;
                emit(o, SK_KW, i, e);
                i = e;
                continue;
            }
        }
        if (ch == '!') {                                // !important
            int p = i + 1;
            while (p < len && is_space((unsigned char)s[p])) p++;
            if (p + 9 <= len && memcmp(s + p, "important", 9) == 0) {
                emit(o, SK_KW, i, p + 9);
                i = p + 9;
                continue;
            }
            i++;
            continue;
        }
        if (is_dig(ch) || ((ch == '-' || ch == '+' || ch == '.') && i + 1 < len &&
                           (is_dig((unsigned char)s[i + 1]) || (s[i + 1] == '.' && i + 2 < len && is_dig((unsigned char)s[i + 2]))))) {
            int e = i;                                  // -1.5em, 10%, .5s, 2e3px
            if (s[e] == '-' || s[e] == '+') e++;
            while (e < len && is_dig((unsigned char)s[e])) e++;
            if (e < len && s[e] == '.' && e + 1 < len && is_dig((unsigned char)s[e + 1])) {
                e++;
                while (e < len && is_dig((unsigned char)s[e])) e++;
            }
            int x = exp_end(s, len, e);
            if (x >= 0) e = x;
            if (e < len && s[e] == '%') e++;
            else while (e < len && isalpha((unsigned char)s[e])) e++;
            emit(o, SK_NUM, i, e);
            i = e;
            continue;
        }
        if (css_ident_start(ch)) {
            int e = i;
            while (e < len && css_ident_char((unsigned char)s[e])) e++;
            int n = e - i;
            const char* w = s + i;
            if (e < len && s[e] == '(') {               // rgb(, calc(, url(
                emit(o, SK_FN, i, e);
                if (n == 3 && memcmp(w, "url", 3) == 0) {
                    // unquoted url(...) contents are a string
                    bracket(o, st, '(', 1, 1, e);
                    int p = e + 1;
                    while (p < len && is_space((unsigned char)s[p])) p++;
                    if (p < len && s[p] != '"' && s[p] != '\'') {
                        int k = p;
                        while (k < len && s[k] != ')') k++;
                        emit(o, SK_STR, p, k);
                        i = k;
                        continue;
                    }
                    i = e + 1;
                    continue;
                }
                i = e;
                continue;
            }
            int j = e;
            while (j < len && is_space((unsigned char)s[j])) j++;
            if (in_block && j < len && s[j] == ':') {   // color: red;  (a property name)
                emit(o, SK_ID, i, e);
            } else if (!in_block) {                     // div, h1 (an element selector)
                emit(o, SK_TY, i, e);
            } else if (n > 2 && w[0] == '-' && w[1] == '-') {   // var(--accent)
                emit(o, SK_VAR, i, e);
            } else if (IN(w, n, CSS_VALUE)) {
                emit(o, SK_CONST, i, e);
            }
            i = e;
            continue;
        }
        i++;
    }
}

// HTML
// the index just past the name starting at i (letters, digits, - _ : .)
static int html_name_end(const char* s, int len, int i) {
    int e = i;
    while (e < len && (isalnum((unsigned char)s[e]) || s[e] == '-' || s[e] == '_' || s[e] == ':' || s[e] == '.')) e++;
    return e;
}

// &amp; &#169; &#x1F600; : the end of the entity at i, or -1
static int html_entity_end(const char* s, int len, int i) {
    int p = i + 1;
    if (p < len && s[p] == '#') {
        p++;
        if (p < len && (s[p] == 'x' || s[p] == 'X')) p++;
        int d = p;
        while (p < len && isxdigit((unsigned char)s[p])) p++;
        if (p == d) return -1;
    } else {
        int d = p;
        while (p < len && isalnum((unsigned char)s[p])) p++;
        if (p == d) return -1;
    }
    return (p < len && s[p] == ';') ? p + 1 : -1;
}

// tag interior: attributes, values, the closing > or />; returns where the scan stops (len when the tag runs on)
static int html_in_tag(SynRunList* o, const char* s, int len, SynState* st, int i) {
    if (st->quote) {                                  // a quoted value that started on an earlier line
        int k = i;
        while (k < len && s[k] != st->quote) k++;
        if (k >= len) { emit(o, SK_STR, i, len); return len; }
        emit(o, SK_STR, i, k + 1);
        st->quote = 0;
        i = k + 1;
    }
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch) || ch == '=') { i++; continue; }
        if (ch == '>') { emit(o, SK_LIB, i, i + 1); st->html_tag = 0; return i + 1; }
        if (ch == '/' && i + 1 < len && s[i + 1] == '>') { emit(o, SK_LIB, i, i + 2); st->html_tag = 0; return i + 2; }
        if (ch == '"' || ch == '\'') {
            int k = i + 1;
            while (k < len && s[k] != ch) k++;
            if (k >= len) { emit(o, SK_STR, i, len); st->quote = (uint8_t)ch; return len; }
            emit(o, SK_STR, i, k + 1);
            i = k + 1;
            continue;
        }
        if (isalnum(ch) || ch == '-' || ch == '_' || ch == ':' || ch == '@' || ch == '.') {
            int e = html_name_end(s, len, i);
            if (e == i) e = i + 1;
            // a word right after = is an unquoted value; any other word is an attribute name
            int k = i - 1;
            while (k >= 0 && is_space((unsigned char)s[k])) k--;
            int value = k >= 0 && s[k] == '=';
            emit(o, value ? SK_STR : SK_ID, i, e);
            i = e;
            continue;
        }
        i++;
    }
    return len;
}

static void lex_html(SynRunList* o, const char* s, int len, SynState* st, int xml) {
    int i = 0;
    if (st->block == 2) {                              // inside <![CDATA[ ... ]]> from an earlier line (XML)
        int end = -1;
        for (int k = 0; k + 2 < len; k++) if (s[k] == ']' && s[k + 1] == ']' && s[k + 2] == '>') { end = k; break; }
        if (end < 0) { emit(o, SK_STR, 0, len); return; }
        emit(o, SK_STR, 0, end + 3);
        i = end + 3;
        st->block = 0;
    } else if (st->block) {                            // inside <!-- ... --> from an earlier line
        int end = -1;
        for (int k = 0; k + 2 < len; k++) if (s[k] == '-' && s[k + 1] == '-' && s[k + 2] == '>') { end = k; break; }
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 3);
        i = end + 3;
        st->block = 0;
    }
    while (i < len) {
        if (st->html_tag || st->quote) {
            i = html_in_tag(o, s, len, st, i);
            continue;
        }
        int ch = (unsigned char)s[i];
        if (ch == '<') {
            if (xml && i + 9 <= len && memcmp(s + i, "<![CDATA[", 9) == 0) {              // <![CDATA[ raw text ]]>
                int end = -1;
                for (int k = i + 9; k + 2 < len; k++) if (s[k] == ']' && s[k + 1] == ']' && s[k + 2] == '>') { end = k; break; }
                if (end < 0) { emit(o, SK_STR, i, len); st->block = 2; return; }
                emit(o, SK_STR, i, end + 3);
                i = end + 3;
                continue;
            }
            if (xml && i + 1 < len && s[i + 1] == '?') {                                  // <?xml version="1.0"?>
                int e = i + 2;
                while (e + 1 < len && !(s[e] == '?' && s[e + 1] == '>')) e++;
                int stop = (e + 1 < len) ? e + 2 : len;
                emit(o, SK_PP, i, stop);
                i = stop;
                continue;
            }
            if (i + 3 < len && s[i + 1] == '!' && s[i + 2] == '-' && s[i + 3] == '-') {   // <!-- comment
                int end = -1;
                for (int k = i + 4; k + 2 < len; k++) if (s[k] == '-' && s[k + 1] == '-' && s[k + 2] == '>') { end = k; break; }
                if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
                emit(o, SK_COM, i, end + 3);
                i = end + 3;
                continue;
            }
            if (i + 1 < len && s[i + 1] == '!') {     // <!DOCTYPE html>
                int e = i + 2;
                while (e < len && s[e] != '>') e++;
                emit(o, SK_PP, i, e < len ? e + 1 : len);
                i = e < len ? e + 1 : len;
                continue;
            }
            int p = i + 1;
            if (p < len && s[p] == '/') p++;
            if (p < len && isalpha((unsigned char)s[p])) {   // <div, </div
                emit(o, SK_LIB, i, p);
                int e = html_name_end(s, len, p);
                emit(o, SK_KW, p, e);
                st->html_tag = 1;
                i = e;
                continue;
            }
            i++;
            continue;
        }
        if (ch == '&') {
            int e = html_entity_end(s, len, i);
            if (e > 0) { emit(o, SK_ESC, i, e); i = e; continue; }
        }
        i++;
    }
}

// YAML
static const char* const YAML_LITERAL[] = { "true", "false", "yes", "no", "on", "off", "null", "~" };

static int yaml_flow(int c) { return c == ',' || c == '[' || c == ']' || c == '{' || c == '}'; }

// a plain word of YAML numbers: 12, -1.5, 3e+2, .5, 0x1F, .inf, .nan
static int yaml_number_word(const char* w, int n) {
    int p = 0;
    if (p < n && (w[p] == '+' || w[p] == '-')) p++;
    if (ieq(w + p, n - p, ".inf") || ieq(w + p, n - p, ".nan")) return 1;
    if (n > 2 && w[0] == '0' && w[1] == 'x') {
        for (int k = 2; k < n; k++) if (!is_hex((unsigned char)w[k])) return 0;
        return 1;
    }
    int d = p;
    while (p < n && is_dig((unsigned char)w[p])) p++;
    int ints = p - d, frac = 0;
    if (p < n && w[p] == '.') {
        p++;
        int fd = p;
        while (p < n && is_dig((unsigned char)w[p])) p++;
        frac = p - fd;
    }
    if (ints == 0 && frac == 0) return 0;
    if (p < n && (w[p] == 'e' || w[p] == 'E')) {
        p++;
        if (p < n && (w[p] == '+' || w[p] == '-')) p++;
        int ed = p;
        while (p < n && is_dig((unsigned char)w[p])) p++;
        if (p == ed) return 0;
    }
    return p == n;
}

// a double-quoted YAML string [i, e): backslash escapes are colored apart
static void yaml_dq(SynRunList* o, const char* s, int i, int e) {
    int seg = i;
    int k = i + 1;
    while (k < e - 1) {
        if (s[k] == '\\' && k + 1 < e - 1) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        k++;
    }
    emit(o, SK_STR, seg, e);
}

static void lex_yaml(SynRunList* o, const char* s, int len, SynState* st) {
    if (st->block == 3) {                              // inside a | or > block scalar
        int p = 0;
        while (p < len && s[p] == ' ') p++;
        if (p == len) return;                          // blank lines stay in the block
        if (p > (int)st->yaml_indent) { emit(o, SK_STR, p, len); return; }
        st->block = 0;                                 // a line at or left of the parent ends it
    }
    int i = 0;
    if (st->quote) {                                   // a quoted string that began on an earlier line
        int k = 0;
        while (k < len && s[k] != st->quote) { if (st->quote == '"' && s[k] == '\\') k++; k++; }
        if (k >= len) { emit(o, SK_STR, 0, len); return; }
        emit(o, SK_STR, 0, k + 1);
        st->quote = 0;
        i = k + 1;
    }
    int ind = 0;
    while (ind < len && s[ind] == ' ') ind++;
    if (i < ind) i = ind;
    int parent = ind;                                  // column of the last key or dash on this line
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '#' && (i == 0 || is_space((unsigned char)s[i - 1]))) { emit(o, SK_COM, i, len); return; }
        if (i == 0 && len >= 3 && (memcmp(s, "---", 3) == 0 || memcmp(s, "...", 3) == 0) &&
            (len == 3 || is_space((unsigned char)s[3]))) { emit(o, SK_PP, 0, len); return; }
        if (ch == '-' && (i + 1 == len || is_space((unsigned char)s[i + 1]))) {   // list item
            emit(o, SK_LIB, i, i + 1);
            parent = i;
            i++;
            continue;
        }
        if (ch == '[' || ch == ']' || ch == '{' || ch == '}') { bracket(o, st, ch, 1, 1, i); i++; continue; }
        if (ch == ',') { i++; continue; }
        if (ch == '&' || ch == '*') {                  // &anchor, *alias
            int e = i + 1;
            while (e < len && !is_space((unsigned char)s[e]) && !yaml_flow((unsigned char)s[e])) e++;
            if (e > i + 1) { emit(o, SK_VAR, i, e); i = e; continue; }
            i++;
            continue;
        }
        if (ch == '!') {                               // !tag, !!str
            int e = i + 1;
            while (e < len && !is_space((unsigned char)s[e]) && !yaml_flow((unsigned char)s[e])) e++;
            emit(o, SK_KW, i, e);
            i = e;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            int k = i + 1, closed = -1;
            while (k < len) {
                if (ch == '"' && s[k] == '\\') { k += 2; continue; }
                if (s[k] == ch) { closed = k; break; }
                k++;
            }
            int e = closed >= 0 ? closed + 1 : len;
            int after = e;
            while (after < len && is_space((unsigned char)s[after])) after++;
            if (closed >= 0 && after < len && s[after] == ':' && (after + 1 == len || is_space((unsigned char)s[after + 1]))) {
                emit(o, SK_ID, i, e);                  // "quoted key": 
                parent = i;
            } else if (ch == '"') {
                yaml_dq(o, s, i, e);
            } else {
                emit(o, SK_STR, i, e);
            }
            if (closed < 0) { st->quote = (uint8_t)ch; return; }
            i = e;
            continue;
        }
        if (ch == '|' || ch == '>') {                  // block scalar header: | |- >+ 2
            int p = i + 1;
            while (p < len && (s[p] == '+' || s[p] == '-' || is_dig((unsigned char)s[p]))) p++;
            int q = p;
            while (q < len && is_space((unsigned char)s[q])) q++;
            if (q == len || s[q] == '#') {
                emit(o, SK_KW, i, p);
                st->block = 3;
                st->yaml_indent = (uint8_t)(parent > 255 ? 255 : parent);
                if (q < len) emit(o, SK_COM, q, len);
                return;
            }
        }
        // a plain scalar, or a key when a colon follows it
        int e = i;
        int flow = st->depth > 0;
        while (e < len) {
            int c = (unsigned char)s[e];
            if (c == ':' && (e + 1 == len || is_space((unsigned char)s[e + 1]) || (flow && yaml_flow((unsigned char)s[e + 1])))) break;
            if (c == '#' && e > i && is_space((unsigned char)s[e - 1])) break;
            if (flow && yaml_flow(c)) break;
            e++;
        }
        int te = e;
        while (te > i && is_space((unsigned char)s[te - 1])) te--;
        if (te == i) { i++; continue; }
        if (e < len && s[e] == ':') {                  // key: value
            emit(o, SK_ID, i, te);
            parent = i;
            i = e;
            continue;
        }
        if (yaml_number_word(s + i, te - i)) emit(o, SK_NUM, i, te);
        else if (IN(s + i, te - i, YAML_LITERAL)) emit(o, SK_CONST, i, te);
        i = e;
    }
}

// TOML
static const char* const TOML_CONST[] = { "true", "false", "inf", "nan" };

// the three quote characters q at k
static int toml_triple(const char* s, int len, int k, char q) {
    return k + 2 < len && s[k] == q && s[k + 1] == q && s[k + 2] == q;
}

// 1979-05-27, 1979-05-27T07:32:00.5-08:00, 07:32:00: the end of a date or time at i, or -1
static int toml_date_end(const char* s, int len, int i) {
    int p = i;
    if (p + 10 <= len && is_dig((unsigned char)s[p]) && is_dig((unsigned char)s[p + 1]) && is_dig((unsigned char)s[p + 2]) &&
        is_dig((unsigned char)s[p + 3]) && s[p + 4] == '-' && is_dig((unsigned char)s[p + 5]) && is_dig((unsigned char)s[p + 6]) &&
        s[p + 7] == '-' && is_dig((unsigned char)s[p + 8]) && is_dig((unsigned char)s[p + 9])) {
        p += 10;
        if (p + 1 < len && (s[p] == 'T' || s[p] == 't' || (s[p] == ' ' && is_dig((unsigned char)s[p + 1])))) p++;
        int t = p;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == ':' || s[p] == '.')) p++;
        if (p > t) {
            if (p < len && (s[p] == 'Z' || s[p] == 'z')) p++;
            else if (p < len && (s[p] == '+' || s[p] == '-')) {
                p++;
                while (p < len && (is_dig((unsigned char)s[p]) || s[p] == ':')) p++;
            }
        }
        return p;
    }
    if (p + 5 <= len && is_dig((unsigned char)s[p]) && is_dig((unsigned char)s[p + 1]) && s[p + 2] == ':' &&
        is_dig((unsigned char)s[p + 3]) && is_dig((unsigned char)s[p + 4])) {
        p += 5;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == ':' || s[p] == '.')) p++;
        return p;
    }
    return -1;
}

// 42, 1_000, -3.5e+2, 0x1F_FF, 0o17, 0b101: the end of a number at i, or -1
static int toml_number_end(const char* s, int len, int i) {
    int p = i;
    if (p < len && (s[p] == '+' || s[p] == '-')) p++;
    if (p + 2 < len && s[p] == '0' && (s[p + 1] == 'x' || s[p + 1] == 'o' || s[p + 1] == 'b')) {
        p += 2;
        while (p < len && (isxdigit((unsigned char)s[p]) || s[p] == '_')) p++;
        return p;
    }
    if (p >= len || !is_dig((unsigned char)s[p])) return -1;
    while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    if (p + 1 < len && s[p] == '.' && is_dig((unsigned char)s[p + 1])) {
        p++;
        while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
    }
    if (p < len && (s[p] == 'e' || s[p] == 'E')) {
        int q = p + 1;
        if (q < len && (s[q] == '+' || s[q] == '-')) q++;
        if (q < len && is_dig((unsigned char)s[q])) {
            p = q;
            while (p < len && (is_dig((unsigned char)s[p]) || s[p] == '_')) p++;
        }
    }
    return p;
}

// a (possibly dotted, possibly quoted) key at i: the end after its last segment, or -1
static int toml_key_end(const char* s, int len, int i) {
    int e = i;
    for (;;) {
        if (e < len && (s[e] == '"' || s[e] == '\'')) {
            int k = e + 1;
            while (k < len && s[k] != s[e]) k++;
            if (k >= len) return -1;
            e = k + 1;
        } else {
            int b = e;
            while (e < len && (isalnum((unsigned char)s[e]) || s[e] == '_' || s[e] == '-')) e++;
            if (e == b) return -1;
        }
        int p = e;
        while (p < len && is_space((unsigned char)s[p])) p++;
        if (p < len && s[p] == '.') {
            e = p + 1;
            while (e < len && is_space((unsigned char)s[e])) e++;
            continue;
        }
        return e;
    }
}

static void lex_toml(SynRunList* o, const char* s, int len, SynState* st) {
    int ind = 0;
    while (ind < len && is_space((unsigned char)s[ind])) ind++;
    int i = ind;
    if (st->block) {                                   // inside a """ (1) or ''' (2) string from an earlier line
        char q = st->block == 1 ? '"' : '\'';
        int k = 0;
        while (k < len) {
            if (q == '"' && s[k] == '\\') { k += 2; continue; }
            if (toml_triple(s, len, k, q)) break;
            k++;
        }
        if (k >= len) { emit(o, SK_STR, 0, len); return; }
        int end = k + 3;
        while (end < len && s[end] == q && end < k + 5) end++;   // up to two quotes may sit inside the closing run
        emit(o, SK_STR, 0, end);
        st->block = 0;
        i = end;
    }
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '#') { emit(o, SK_COM, i, len); return; }
        int key_ctx = (st->depth == 0 && i == ind) || (st->depth > 0 && st->stack[st->depth - 1] == '}');
        if (ch == '[' && st->depth == 0 && i == ind) {          // [table] or [[array of tables]]
            int dbl = i + 1 < len && s[i + 1] == '[';
            int p = i + (dbl ? 2 : 1);
            emit(o, SK_LIB, i, p);
            int k = p;
            while (k < len && s[k] != ']') k++;
            if (k >= len) { emit(o, SK_TY, p, len); return; }
            int te = k;
            while (te > p && is_space((unsigned char)s[te - 1])) te--;
            emit(o, SK_TY, p, te);
            int close = (dbl && k + 1 < len && s[k + 1] == ']') ? 2 : 1;
            emit(o, SK_LIB, k, k + close);
            i = k + close;
            continue;
        }
        if (key_ctx && (isalnum(ch) || ch == '_' || ch == '-' || ch == '"' || ch == '\'')) {
            int ke = toml_key_end(s, len, i);
            if (ke > 0) {
                int p = ke;
                while (p < len && is_space((unsigned char)s[p])) p++;
                if (p < len && s[p] == '=') { emit(o, SK_ID, i, ke); i = ke; continue; }
            }
        }
        if (ch == '"' || ch == '\'') {
            if (toml_triple(s, len, i, (char)ch)) {               // multi-line string
                int k = i + 3;
                while (k < len) {
                    if (ch == '"' && s[k] == '\\') { k += 2; continue; }
                    if (toml_triple(s, len, k, (char)ch)) break;
                    k++;
                }
                if (k >= len) {
                    emit(o, SK_STR, i, len);
                    st->block = (ch == '"') ? 1 : 2;
                    return;
                }
                int end = k + 3;
                while (end < len && s[end] == ch && end < k + 5) end++;
                emit(o, SK_STR, i, end);
                i = end;
                continue;
            }
            int k = i + 1;
            int closed = -1;
            while (k < len) {
                if (ch == '"' && s[k] == '\\') { k += 2; continue; }
                if (s[k] == ch) { closed = k; break; }
                k++;
            }
            if (closed < 0) { emit(o, SK_BAD, i, len); return; }    // basic and literal strings stay on one line
            if (ch == '"') {
                int seg = i;
                int j = i + 1;
                while (j < closed) {
                    if (s[j] == '\\' && j + 1 < closed) {
                        int stop = (s[j + 1] == 'u') ? j + 6 : (s[j + 1] == 'U') ? j + 10 : j + 2;
                        if (stop > closed) stop = closed;
                        emit(o, SK_STR, seg, j);
                        emit(o, SK_ESC, j, stop);
                        j = stop;
                        seg = stop;
                        continue;
                    }
                    j++;
                }
                emit(o, SK_STR, seg, closed + 1);
            } else {
                emit(o, SK_STR, i, closed + 1);
            }
            i = closed + 1;
            continue;
        }
        if (ch == '[' || ch == ']' || ch == '{' || ch == '}') { bracket(o, st, (char)ch, 1, 1, i); i++; continue; }
        if (ch == '+' || ch == '-' || is_dig(ch)) {
            int p = (ch == '+' || ch == '-') ? i + 1 : i;
            if (p + 3 <= len && (memcmp(s + p, "inf", 3) == 0 || memcmp(s + p, "nan", 3) == 0)) {
                emit(o, SK_CONST, i, p + 3);
                i = p + 3;
                continue;
            }
            int e = toml_date_end(s, len, i);
            if (e < 0) e = toml_number_end(s, len, i);
            if (e > i) { emit(o, SK_NUM, i, e); i = e; continue; }
            i++;
            continue;
        }
        if (isalpha(ch)) {
            int e = i;
            while (e < len && (isalnum((unsigned char)s[e]) || s[e] == '_' || s[e] == '-')) e++;
            if (IN(s + i, e - i, TOML_CONST)) emit(o, SK_CONST, i, e);
            i = e;
            continue;
        }
        i++;
    }
}

// Dockerfile
static const char* const DF_INSTR[] = { "from", "run", "cmd", "label", "maintainer", "expose", "env", "add", "copy",
                                        "entrypoint", "volume", "user", "workdir", "arg", "onbuild", "stopsignal",
                                        "healthcheck", "shell" };

static int df_is_instr(const char* w, int n) {
    for (int i = 0; i < (int)(sizeof(DF_INSTR) / sizeof(DF_INSTR[0])); i++) if (ieq(w, n, DF_INSTR[i])) return 1;
    return 0;
}

// $name or ${...} at i: the end, or -1
static int df_var_end(const char* s, int len, int i) {
    if (i + 1 >= len) return -1;
    if (s[i + 1] == '{') {
        int k = i + 2;
        while (k < len && s[k] != '}') k++;
        return k < len ? k + 1 : -1;
    }
    if (is_ident0((unsigned char)s[i + 1])) {
        int k = i + 1;
        while (k < len && is_word((unsigned char)s[k])) k++;
        return k;
    }
    return -1;
}

// a quoted argument [i, e): double quotes expand $variables and take backslash escapes
static void df_string(SynRunList* o, const char* s, int len, int i, int e, int dq) {
    int seg = i;
    int k = i + 1;
    while (k < e - 1) {
        if (dq && s[k] == '\\' && k + 1 < e - 1) {
            emit(o, SK_STR, seg, k);
            emit(o, SK_ESC, k, k + 2);
            k += 2;
            seg = k;
            continue;
        }
        if (dq && s[k] == '$') {
            int v = df_var_end(s, len, k);
            if (v > 0 && v <= e - 1) {
                emit(o, SK_STR, seg, k);
                emit(o, SK_VAR, k, v);
                k = v;
                seg = v;
                continue;
            }
        }
        k++;
    }
    emit(o, SK_STR, seg, e);
}

// the arguments of an instruction from i; a trailing backslash sets st->cont
static void df_args(SynRunList* o, const char* s, int len, SynState* st, int i) {
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (is_space(ch)) { i++; continue; }
        if (ch == '\\') {
            int p = i + 1;
            while (p < len && is_space((unsigned char)s[p])) p++;
            if (p == len) { emit(o, SK_ESC, i, len); st->cont = 1; return; }   // line continues below
            emit(o, SK_ESC, i, i + 2);
            i += 2;
            continue;
        }
        if (ch == '"' || ch == '\'') {
            int k = i + 1;
            while (k < len && s[k] != ch) {
                if (ch == '"' && s[k] == '\\') k++;
                k++;
            }
            int e = k < len ? k + 1 : len;
            df_string(o, s, len, i, e, ch == '"');
            i = e;
            continue;
        }
        if (ch == '$') {
            int v = df_var_end(s, len, i);
            if (v > 0) { emit(o, SK_VAR, i, v); i = v; continue; }
            i++;
            continue;
        }
        if (ch == '-' && i + 1 < len && s[i + 1] == '-' && (i == 0 || is_space((unsigned char)s[i - 1]))) {
            int e = i + 2;                             // --from=build
            while (e < len && !is_space((unsigned char)s[e]) && s[e] != '=') e++;
            emit(o, SK_OPT, i, e);
            i = e;
            continue;
        }
        if ((ch == '&' && i + 1 < len && s[i + 1] == '&') || (ch == '|' && i + 1 < len && s[i + 1] == '|')) {
            emit(o, SK_LIB, i, i + 2);                 // shell chaining in RUN
            i += 2;
            continue;
        }
        if (ch == '|' || ch == ';') { emit(o, SK_LIB, i, i + 1); i++; continue; }
        int e = i;
        while (e < len && !is_space((unsigned char)s[e]) && !strchr("\"'$\\&|;", s[e] ? s[e] : '\n')) e++;
        if (e == i) e = i + 1;
        if (e - i == 2 && ieq(s + i, 2, "as")) emit(o, SK_KW, i, e);   // FROM image AS stage
        i = e;
    }
}

static void lex_dockerfile(SynRunList* o, const char* s, int len, SynState* st) {
    int ind = 0;
    while (ind < len && is_space((unsigned char)s[ind])) ind++;
    if (st->cont) {                                    // the arguments continue from the line above
        if (ind < len && s[ind] == '#') { emit(o, SK_COM, ind, len); st->cont = 1; return; }
        st->cont = 0;
        if (ind == len) { st->cont = 1; return; }      // blank lines do not end a continuation
        df_args(o, s, len, st, ind);
        return;
    }
    st->cont = 0;
    if (ind == len) return;
    if (s[ind] == '#') {
        // parser directive: "# syntax=..." or "# escape=..."; anything else is a comment
        int q = ind + 1;
        while (q < len && is_space((unsigned char)s[q])) q++;
        int w = q;
        while (q < len && (isalpha((unsigned char)s[q]) || s[q] == '_')) q++;
        if (q > w && q < len && s[q] == '=') emit(o, SK_PP, ind, len);
        else emit(o, SK_COM, ind, len);
        return;
    }
    int e = ind;
    while (e < len && !is_space((unsigned char)s[e])) e++;
    emit(o, df_is_instr(s + ind, e - ind) ? SK_KW : SK_BAD, ind, e);
    df_args(o, s, len, st, e);
}

// Markdown
// a line of a fenced code block: the fence's language colors it (each line is lexed on its own)
static void md_code_line(SynRunList* o, const char* s, int len, int lang) {
    SynState fresh;
    syn_state_reset(&fresh);
    SynRunList sub = {0};
    syn_lex_line(lang, s, len, &fresh, &sub);
    for (int k = 0; k < sub.n; k++) emit(o, sub.v[k].kind, sub.v[k].start, sub.v[k].start + sub.v[k].len);
    syn_runs_free(&sub);
}

// may a run of * _ ~ (length n) open or close emphasis: it must touch a non-space character
static int md_flank(const char* s, int len, int i, int n, char c) {
    int prev_sp = i == 0 || is_space((unsigned char)s[i - 1]);
    int next_sp = i + n >= len || is_space((unsigned char)s[i + n]);
    if (c == '_' && i > 0 && i + n < len && is_word((unsigned char)s[i - 1]) && is_word((unsigned char)s[i + n])) return 0;
    return !(prev_sp && next_sp);
}

// inline text from i: escapes, code spans, links, emphasis markers, HTML tags and comments, entities, bare URLs
static void md_inline(SynRunList* o, const char* s, int len, SynState* st, int i) {
    while (i < len) {
        int ch = (unsigned char)s[i];
        if (ch == '\\' && i + 1 < len && ispunct((unsigned char)s[i + 1])) { emit(o, SK_ESC, i, i + 2); i += 2; continue; }
        if (ch == '`') {
            int n = 0;
            while (i + n < len && s[i + n] == '`') n++;
            int k = i + n, close = -1;
            while (k < len) {
                if (s[k] == '`') {
                    int m = 0;
                    while (k + m < len && s[k + m] == '`') m++;
                    if (m == n) { close = k; break; }
                    k += m;
                } else {
                    k++;
                }
            }
            if (close >= 0) { emit(o, SK_STR, i, close + n); i = close + n; }
            else i += n;                                // an unmatched run stays plain
            continue;
        }
        if (ch == '<') {
            if (i + 4 <= len && memcmp(s + i, "<!--", 4) == 0) {
                int end = -1;
                for (int k = i + 4; k + 2 < len; k++) if (s[k] == '-' && s[k + 1] == '-' && s[k + 2] == '>') { end = k; break; }
                if (end < 0) { emit(o, SK_COM, i, len); st->block = 1; return; }
                emit(o, SK_COM, i, end + 3);
                i = end + 3;
                continue;
            }
            if (i + 1 < len && (isalpha((unsigned char)s[i + 1]) || s[i + 1] == '/')) {
                int gt = -1;
                for (int k = i + 1; k < len; k++) if (s[k] == '>') { gt = k; break; }
                if (gt >= 0) { emit(o, SK_KW, i, gt + 1); i = gt + 1; continue; }
            }
        }
        if (ch == '&') {
            int e = html_entity_end(s, len, i);
            if (e > 0) { emit(o, SK_ESC, i, e); i = e; continue; }
        }
        if (ch == '[') {                                // [text](url)
            int close = -1;
            for (int k = i + 1; k < len && s[k] != '['; k++) if (s[k] == ']') { close = k; break; }
            if (close >= 0 && close + 1 < len && s[close + 1] == '(') {
                int e = -1;
                for (int k = close + 2; k < len; k++) if (s[k] == ')') { e = k; break; }
                if (e >= 0) {
                    emit(o, SK_KW, i, i + 1);
                    emit(o, SK_FN, i + 1, close);
                    emit(o, SK_KW, close, close + 1);
                    emit(o, SK_KW, close + 1, close + 2);
                    emit(o, SK_VAR, close + 2, e);
                    emit(o, SK_KW, e, e + 1);
                    i = e + 1;
                    continue;
                }
            }
            i++;
            continue;
        }
        if (ch == '!' && i + 1 < len && s[i + 1] == '[') { emit(o, SK_KW, i, i + 1); i++; continue; }
        if (ch == 'h' && (i == 0 || !isalnum((unsigned char)s[i - 1])) &&
            (memcmp(s + i, "http://", 7) == 0 || (i + 8 <= len && memcmp(s + i, "https://", 8) == 0))) {
            int e = i;
            while (e < len && !is_space((unsigned char)s[e])) e++;
            emit(o, SK_VAR, i, e);
            i = e;
            continue;
        }
        if (ch == '*' || ch == '_' || ch == '~') {      // emphasis, strong, strikethrough markers
            int n = 0;
            while (i + n < len && s[i + n] == ch) n++;
            int ok = ch == '~' ? n == 2 : n <= 3;
            if (ok && md_flank(s, len, i, n, (char)ch)) emit(o, SK_KW, i, i + n);
            i += n;
            continue;
        }
        if (ch == '|') { emit(o, SK_LIB, i, i + 1); i++; continue; }   // table cells
        i++;
    }
}

static void lex_markdown(SynRunList* o, const char* s, int len, SynState* st) {
    if (st->md_fence) {                                 // inside a fenced code block
        int ind = 0;
        while (ind < len && s[ind] == ' ') ind++;
        int n = 0;
        while (ind + n < len && s[ind + n] == st->md_fence) n++;
        int rest = ind + n;
        while (rest < len && is_space((unsigned char)s[rest])) rest++;
        if (n > 0 && n >= st->md_fence_len && rest == len) {       // the closing fence
            emit(o, SK_KW, ind, ind + n);
            st->md_fence = 0;
            st->md_fence_len = 0;
            st->md_lang = 0;
            return;
        }
        if (st->md_lang) md_code_line(o, s, len, st->md_lang);
        return;
    }
    if (st->block == 1) {                               // inside <!-- ... --> from an earlier line
        int end = -1;
        for (int k = 0; k + 2 < len; k++) if (s[k] == '-' && s[k + 1] == '-' && s[k + 2] == '>') { end = k; break; }
        if (end < 0) { emit(o, SK_COM, 0, len); return; }
        emit(o, SK_COM, 0, end + 3);
        st->block = 0;
        md_inline(o, s, len, st, end + 3);
        return;
    }
    int ind = 0;
    while (ind < len && s[ind] == ' ') ind++;
    if (ind < len && (s[ind] == '`' || s[ind] == '~')) {          // fenced code: ``` or ~~~ lang
        char fc = s[ind];
        int n = 0;
        while (ind + n < len && s[ind + n] == fc) n++;
        if (n >= 3) {
            int info = ind + n;
            while (info < len && is_space((unsigned char)s[info])) info++;
            int we = info;
            while (we < len && !is_space((unsigned char)s[we])) we++;
            emit(o, SK_KW, ind, ind + n);
            int lang = SYN_NONE;
            if (we > info) {
                emit(o, SK_TY, info, we);
                lang = syn_lang_from_name(s + info, we - info);
                if (lang == SYN_MARKDOWN) lang = SYN_NONE;   // no recursion into nested markdown
            }
            st->md_fence = (uint8_t)fc;
            st->md_fence_len = (uint8_t)(n > 255 ? 255 : n);
            st->md_lang = (uint8_t)lang;
            return;
        }
    }
    if (ind < len && s[ind] == '#') {                             // # heading
        int n = 0;
        while (ind + n < len && s[ind + n] == '#') n++;
        if (n <= 6 && (ind + n == len || is_space((unsigned char)s[ind + n]))) {
            emit(o, SK_KW, ind, ind + n);
            int t = ind + n;
            while (t < len && is_space((unsigned char)s[t])) t++;
            int te = len;
            while (te > t && is_space((unsigned char)s[te - 1])) te--;
            int c = te;                                  // a closing run of # needs a space before it
            while (c > t && s[c - 1] == '#') c--;
            if (c < te && (c == t || is_space((unsigned char)s[c - 1]))) {
                te = c;
                while (te > t && is_space((unsigned char)s[te - 1])) te--;
            }
            if (te > t) emit(o, SK_TY, t, te);
            return;
        }
    }
    {                                                            // thematic break: --- *** ___
        int cnt = 0, ok = 1;
        char hc = 0;
        for (int k = ind; k < len; k++) {
            char c = s[k];
            if (is_space((unsigned char)c)) continue;
            if (c == '-' || c == '*' || c == '_') {
                if (hc == 0) hc = c;
                else if (c != hc) ok = 0;
                cnt++;
            } else {
                ok = 0;
            }
        }
        if (ok && cnt >= 3) { emit(o, SK_KW, ind, len); return; }
    }
    int i = ind;
    while (i < len && s[i] == '>') {                             // > quote
        emit(o, SK_LIB, i, i + 1);
        i++;
        while (i < len && s[i] == ' ') i++;
    }
    int m = i;                                                    // - item, * item, 1. item
    if (m + 1 < len && (s[m] == '-' || s[m] == '*' || s[m] == '+') && s[m + 1] == ' ') {
        emit(o, SK_LIB, m, m + 1);
        i = m + 1;
    } else {
        int d = m;
        while (d < len && is_dig((unsigned char)s[d])) d++;
        if (d > m && d + 1 < len && (s[d] == '.' || s[d] == ')') && s[d + 1] == ' ') {
            emit(o, SK_LIB, m, d + 1);
            i = d + 1;
        }
    }
    while (i < len && s[i] == ' ') i++;
    if (i + 3 <= len && s[i] == '[' && (s[i + 1] == ' ' || s[i + 1] == 'x' || s[i + 1] == 'X') && s[i + 2] == ']' &&
        (i + 3 == len || is_space((unsigned char)s[i + 3]))) {      // - [x] task
        emit(o, SK_CONST, i, i + 3);
        i += 3;
    }
    md_inline(o, s, len, st, i);
}

// entry point
void syn_lex_line(int lang, const char* line, int len, SynState* st, SynRunList* out) {
    out->n = 0;
    out->cursor = 0;
    switch (lang) {
        case SYN_SINTER: lex_sinter(out, line, len, st); break;
        case SYN_C:      lex_c(out, line, len, st, 0);   break;
        case SYN_CPP:    lex_c(out, line, len, st, 1);   break;
        case SYN_CUDA:   lex_c(out, line, len, st, 2);   break;
        case SYN_SHELL:   lex_shell(out, line, len, st);   break;
        case SYN_JS:     lex_js(out, line, len, st, 0);  break;
        case SYN_TS:     lex_js(out, line, len, st, 1);  break;
        case SYN_R:      lex_r(out, line, len, st);      break;
        case SYN_PHP:    lex_php(out, line, len, st);    break;
        case SYN_PERL:   lex_pl(out, line, len, st);     break;
        case SYN_POWERSHELL: lex_ps(out, line, len, st); break;
        case SYN_BATCH:  lex_bat(out, line, len, st);    break;
        case SYN_FSHARP: lex_fs(out, line, len, st);     break;
        case SYN_DART:   lex_dart(out, line, len, st);   break;
        case SYN_KOTLIN: lex_kt(out, line, len, st);     break;
        case SYN_SWIFT:  lex_swift(out, line, len, st);  break;
        case SYN_OBJC:   lex_c(out, line, len, st, 3);   break;
        case SYN_OBJCPP: lex_c(out, line, len, st, 4);   break;
        case SYN_MAKE:   lex_mk(out, line, len, st);     break;
        case SYN_CMAKE:  lex_cmake(out, line, len, st);  break;
        case SYN_HLSL:   lex_c(out, line, len, st, 5);   break;
        case SYN_GLSL:   lex_c(out, line, len, st, 6);   break;
        case SYN_JSON:   lex_json(out, line, len, st);   break;
        case SYN_CSS:    lex_css(out, line, len, st);    break;
        case SYN_HTML:   lex_html(out, line, len, st, 0); break;
        case SYN_XML:    lex_html(out, line, len, st, 1); break;
        case SYN_YAML:   lex_yaml(out, line, len, st);   break;
        case SYN_TOML:   lex_toml(out, line, len, st);   break;
        case SYN_DOCKERFILE: lex_dockerfile(out, line, len, st); break;
        case SYN_MARKDOWN: lex_markdown(out, line, len, st); break;
        case SYN_PY:     lex_py(out, line, len, st);     break;
        case SYN_LUA:    lex_lua(out, line, len, st);    break;
        case SYN_JAVA:   lex_java(out, line, len, st);   break;
        case SYN_CSHARP: lex_cs(out, line, len, st);     break;
        case SYN_GO:     lex_go(out, line, len, st);     break;
        case SYN_RUST:   lex_rs(out, line, len, st);     break;
        case SYN_RUBY:   lex_rb(out, line, len, st);     break;
        default:         break;
    }
    // trailing plain text up to the end of the line
    if (out->cursor < len) push_run(out, SK_PLAIN, out->cursor, len);
    out->cursor = len;
}
