// source/render/ui_syntax.h
// Syntax highlighting rules for Sinter UI text areas
// https://github.com/is-nobody/sinter-ui
// MIT license

#ifndef UI_SYNTAX_H
#define UI_SYNTAX_H

#include <stdint.h>

// languages a text area can highlight; SYN_NONE draws plain text
enum { SYN_NONE = 0, SYN_SINTER, SYN_C, SYN_CPP, SYN_SHELL, SYN_JS, SYN_PY, SYN_LUA, SYN_JAVA, SYN_CSHARP, SYN_GO, SYN_RUST, SYN_RUBY, SYN_CUDA, SYN_TS, SYN_R, SYN_PHP, SYN_PERL, SYN_POWERSHELL, SYN_BATCH, SYN_FSHARP, SYN_DART, SYN_KOTLIN, SYN_SWIFT, SYN_OBJC, SYN_OBJCPP, SYN_MAKE, SYN_CMAKE, SYN_HLSL, SYN_GLSL, SYN_JSON, SYN_CSS, SYN_HTML, SYN_XML, SYN_YAML, SYN_TOML, SYN_DOCKERFILE, SYN_MARKDOWN };

// token kinds; SK_B0..SK_B2 must stay consecutive (bracket depth colors)
enum {
    SK_PLAIN = 0, SK_KW, SK_CONST, SK_LIB, SK_TY, SK_FN, SK_ID, SK_VAR,
    SK_NUM, SK_STR, SK_ESC, SK_INTERP, SK_COM, SK_PP, SK_OPT, SK_BAD,
    SK_B0, SK_B1, SK_B2, SK_BU
};

#define SYN_STACK_MAX    32   // open brackets tracked per line chain
#define SYN_HEREDOC_MAX  64   // longest shell heredoc tag remembered

// lexer state carried from one line to the next
typedef struct {
    uint8_t stack[SYN_STACK_MAX];   // expected closing brackets, innermost last
    uint8_t depth;                  // number of entries in stack
    uint8_t block;                  // C/C++: inside a block comment
    uint8_t quote;                  // shell: open string quote, 0 when none
    uint8_t cont;                   // shell: line ends with a backslash
    uint8_t heredoc;                // shell: inside a heredoc body
    uint8_t heredoc_dash;           // shell: <<- heredoc, leading tabs ignored
    uint8_t heredoc_len;            // bytes used in heredoc_tag
    uint8_t js_value;               // JavaScript: last token ends a value, so '/' is division
    uint8_t py_flags;               // Python: raw (1) / f-string (2) flags of an open triple-quoted string
    uint8_t lua_long;               // Lua: inside a long comment (1) or long string (2)
    uint8_t lua_level;              // Lua: '=' count of the open long bracket
    uint8_t cs_str;                 // C#: open multi-line string: 1 verbatim, 2 raw
    uint8_t cs_interp;              // C#: the open multi-line string is interpolated
    uint8_t cs_level;               // C#: quote count that closes a raw string
    uint8_t rs_depth;               // Rust: open nested block comments
    uint8_t rs_level;               // Rust: '#' count of an open raw string
    uint8_t r_close;                // R: closer of an open raw string r"(...)" (0 for a plain string)
    uint8_t r_level;                // R: dash count of an open raw string
    uint8_t php_html;               // PHP: outside <?php ... ?> (HTML text)
    uint8_t php_now;                // PHP: the open heredoc is a nowdoc (no interpolation)
    uint8_t pl_open;                // Perl: opener of an open quoted literal
    uint8_t pl_close;               // Perl: closer of an open quoted literal
    uint8_t pl_interp;              // Perl: the open literal interpolates
    uint8_t pl_depth;               // Perl: bracket nesting inside the open literal
    uint8_t pl_now;                 // Perl: the open heredoc does not interpolate
    uint8_t fs_depth;               // F#: open nested (* *) comments
    uint8_t fs_interp;              // F#: the open string interpolates
    uint8_t da_flags;               // Dart: open triple-quoted string: bit 0 set, bit 1 raw
    uint8_t kt_triple;              // Kotlin: an open """...""" raw string
    uint8_t mk_cont;                // Makefile: this line continues: 1 a recipe line, 2 other text
    uint8_t sw_triple;              // Swift: an open multi-line """...""" string
    uint32_t css_decl;              // CSS: bit d set when the open block at depth d holds declarations (not an @-rule)
    uint8_t css_prelude;            // CSS: the current statement has begun
    uint8_t css_at;                 // CSS: the current statement starts with '@'
    uint8_t html_tag;               // HTML: inside an open <tag ...> that continues on the next line
    uint8_t yaml_indent;            // YAML: indent of the key or dash that opened the open block scalar
    uint8_t md_fence;               // Markdown: fence character (` or ~) of the open fenced code block, 0 when none
    uint8_t md_fence_len;           // Markdown: length of the opening fence
    uint8_t md_lang;                // Markdown: language of the open fence, SYN_NONE for plain text
    uint8_t sh_quoted;              // shell: the open heredoc's tag was quoted, so its body is not expanded
    uint8_t sh_case;                // shell: 1 in a case statement's pattern list, 2 in an arm body, 0 outside
    char    heredoc_tag[SYN_HEREDOC_MAX];
} SynState;

// one colored span of a line, byte offsets relative to the line start
typedef struct {
    int     start;
    int     len;
    uint8_t kind;
} SynRun;

typedef struct {
    SynRun* v;
    int     n;
    int     cap;
    int     cursor;     // end of the last emitted span while lexing
} SynRunList;

int      syn_lang_from_name(const char* name, int len);  // SYN_NONE when unknown
uint32_t syn_kind_color(int kind);                       // ARGB, like the UI_C_* colors
void     syn_state_reset(SynState* st);
// lexes one line (no trailing newline); fills out->v with runs covering the line
void     syn_lex_line(int lang, const char* line, int len, SynState* st, SynRunList* out);
void     syn_runs_free(SynRunList* out);

#endif
