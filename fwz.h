#ifndef FWZ_H
#define FWZ_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <time.h>
#include <unistd.h>

// ─────────────────────────────────────────────
//  CONSTANTS
// ─────────────────────────────────────────────

#define FWZ_VERSION     "1.0"
#define FWZ_MAX_VARS    256
#define FWZ_MAX_FUNCS   128
#define FWZ_MAX_LINES   2048
#define FWZ_MAX_STR     4096
#define FWZ_VAR_NAME    64
#define FWZ_MOD_DIR     "%s/.fwz/modules"
#define FWZ_REGISTRY    "https://raw.githubusercontent.com/frozx/fwz-modules/main"

// ─────────────────────────────────────────────
//  ANSI COLOR MACROS
// ─────────────────────────────────────────────

#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define RGB(r,g,b)  "\033[38;2;" #r ";" #g ";" #b "m"

// Dynamic RGB (runtime)
static inline void print_rgb(int r, int g, int b) {
    printf("\033[38;2;%d;%d;%dm", r, g, b);
}
static inline void print_bg(int r, int g, int b) {
    printf("\033[48;2;%d;%d;%dm", r, g, b);
}

// ─────────────────────────────────────────────
//  VARIABLE STORE
// ─────────────────────────────────────────────

typedef struct {
    char name[FWZ_VAR_NAME];
    char value[FWZ_MAX_STR];
} FWZVar;

typedef struct {
    FWZVar vars[FWZ_MAX_VARS];
    int    count;
} FWZVars;

// ─────────────────────────────────────────────
//  FUNCTION STORE
// ─────────────────────────────────────────────

typedef struct {
    char  name[FWZ_VAR_NAME];
    char  lines[FWZ_MAX_LINES][FWZ_MAX_STR];
    int   line_count;
} FWZFunc;

typedef struct {
    FWZFunc funcs[FWZ_MAX_FUNCS];
    int     count;
} FWZFuncs;

// ─────────────────────────────────────────────
//  INTERPRETER STATE
// ─────────────────────────────────────────────

typedef struct {
    FWZVars  vars;
    FWZFuncs funcs;
    int      cur_r, cur_g, cur_b;   // current color
    int      color_set;
    char     home[512];
} FWZState;

// ─────────────────────────────────────────────
//  FUNCTION PROTOTYPES
// ─────────────────────────────────────────────

// vars
void        var_set(FWZVars *v, const char *name, const char *value);
const char *var_get(FWZVars *v, const char *name);
const char *var_resolve(FWZVars *v, const char *token);

// executor
void fwz_exec_line(FWZState *s, const char *line);
void fwz_run_file(FWZState *s, const char *path);
void fwz_repl(FWZState *s);

// modules
void fwz_mod_net(FWZState *s, const char *args);
void fwz_mod_file(FWZState *s, const char *args);
void fwz_mod_math(FWZState *s, const char *args);
void fwz_mod_crypto(FWZState *s, const char *args);
void fwz_mod_sys(FWZState *s, const char *args);
void fwz_mod_str(FWZState *s, const char *args);
void fwz_mod_ui(FWZState *s, const char *args);
void fwz_mod_install(FWZState *s, const char *modname);
void fwz_mod_external(FWZState *s, const char *modname, const char *args);

// visuals
void fwz_print_block(const char *text, int r, int g, int b, int size);
void fwz_animate(FWZState *s, const char *type, const char *args);
void fwz_color_cycle(char *out, int step);

// utils
void  trim(char *s);
void  str_upper(char *s);
void  str_lower(char *s);
int   starts_with_ci(const char *s, const char *prefix);
char *skip_word(char *s);
void  fwz_print_help(void);
void  fwz_print_banner(void);

#endif
