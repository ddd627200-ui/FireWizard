#include "fwz.h"

// ─────────────────────────────────────────────
//  BLOCK FONT (ASCII art letters)
// ─────────────────────────────────────────────

static const char *BLOCK[128][3] = {
    ['A'] = {"█▀█","█▀█","▀ ▀"},
    ['B'] = {"█▀▄","█▀▄","▀▀ "},
    ['C'] = {"█▀▀","█  ","▀▀▀"},
    ['D'] = {"█▀▄","█ █","▀▀ "},
    ['E'] = {"█▀▀","█▀ ","▀▀▀"},
    ['F'] = {"█▀▀","█▀ ","▀  "},
    ['G'] = {"█▀▀","█▀█","▀▀█"},
    ['H'] = {"█ █","█▀█","▀ ▀"},
    ['I'] = {"▀█▀"," █ ","▀█▀"},
    ['J'] = {" ▀█"," ██","▀▀█"},
    ['K'] = {"█ █","██ ","▀ ▀"},
    ['L'] = {"█  ","█  ","▀▀▀"},
    ['M'] = {"█▄█","█ █","▀ ▀"},
    ['N'] = {"█▄█","█ █","▀ ▀"},
    ['O'] = {"█▀█","█ █","▀▀▀"},
    ['P'] = {"█▀█","█▀▀","▀  "},
    ['Q'] = {"█▀█","█▄█","▀▀█"},
    ['R'] = {"█▀█","█▀▄","▀ ▀"},
    ['S'] = {"▀▀█","▀▀▄","▀▀▀"},
    ['T'] = {"▀█▀"," █ "," ▀ "},
    ['U'] = {"█ █","█ █","▀▀▀"},
    ['V'] = {"█ █","█ █"," ▀ "},
    ['W'] = {"█ █","█▄█","▀▀▀"},
    ['X'] = {"▀▄▀"," █ ","▀ ▀"},
    ['Y'] = {"█ █","▀█▀"," ▀ "},
    ['Z'] = {"▀▀█"," █ ","█▀▀"},
    ['0'] = {"█▀█","█ █","▀▀▀"},
    ['1'] = {" █ ","██ "," █ "},
    ['2'] = {"▀▀█","▀▀▄","▀▀▀"},
    ['3'] = {"▀▀█"," ▀▄","▀▀▀"},
    ['4'] = {"█ █","▀▀█","  ▀"},
    ['5'] = {"█▀▀","▀▀▄","▀▀▀"},
    ['6'] = {"█▀▀","█▀▄","▀▀▀"},
    ['7'] = {"▀▀█"," █ "," ▀ "},
    ['8'] = {"█▀█","▀▀▄","▀▀▀"},
    ['9'] = {"█▀█","▀▀█","  ▀"},
    [' '] = {"   ","   ","   "},
    ['!'] = {" █ "," █ "," ▀ "},
    ['?'] = {"▀▀█"," █ "," ▀ "},
    ['.'] = {"   ","   "," ▄ "},
    ['-'] = {"   ","▀▀▀","   "},
};

void fwz_print_block(const char *text, int r, int g, int b, int size) {
    char rows[3][FWZ_MAX_STR];
    memset(rows, 0, sizeof(rows));

    for (int i = 0; text[i]; i++) {
        unsigned char c = toupper((unsigned char)text[i]);
        const char **ch = (c < 128 && BLOCK[c][0]) ? BLOCK[c] : BLOCK[' '];
        for (int row = 0; row < 3; row++) {
            strncat(rows[row], ch[row], FWZ_MAX_STR - strlen(rows[row]) - 1);
            strncat(rows[row], "  ",    FWZ_MAX_STR - strlen(rows[row]) - 1);
        }
    }

    for (int row = 0; row < 3; row++) {
        for (int rep = 0; rep < size; rep++) {
            print_rgb(r, g, b);
            printf("%s" RESET "\n", rows[row]);
        }
    }
}

// ─────────────────────────────────────────────
//  RGB CYCLE (sine wave)
// ─────────────────────────────────────────────

void fwz_color_cycle(char *out, int step) {
    int r = (int)((sin(step * 0.1)       + 1.0) / 2.0 * 255);
    int g = (int)((sin(step * 0.1 + 2.1) + 1.0) / 2.0 * 255);
    int b = (int)((sin(step * 0.1 + 4.2) + 1.0) / 2.0 * 255);
    sprintf(out, "\033[38;2;%d;%d;%dm", r, g, b);
}

// ─────────────────────────────────────────────
//  ANIMATIONS
// ─────────────────────────────────────────────

static void ms_sleep(int ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

void fwz_anim_type(const char *text, int r, int g, int b) {
    print_rgb(r, g, b);
    for (; *text; text++) {
        putchar(*text);
        fflush(stdout);
        ms_sleep(50);
    }
    printf(RESET "\n");
}

void fwz_anim_glitch(const char *text, int r, int g, int b, int times) {
    const char *glitch_chars = "!@#$%^&*<>?/|\\~`";
    int len = strlen(text);
    char buf[FWZ_MAX_STR];
    srand(time(NULL));

    for (int t = 0; t < times; t++) {
        strncpy(buf, text, FWZ_MAX_STR-1);
        for (int i = 0; i < len; i++) {
            if (rand() % 3 == 0)
                buf[i] = glitch_chars[rand() % strlen(glitch_chars)];
        }
        printf("\r\033[38;2;255;0;0m%s" RESET, buf);
        fflush(stdout);
        ms_sleep(70);
        print_rgb(r, g, b);
        printf("\r%s" RESET, text);
        fflush(stdout);
        ms_sleep(100);
    }
    printf("\n");
}

void fwz_anim_blink(const char *text, int r, int g, int b, int times) {
    for (int i = 0; i < times; i++) {
        print_rgb(r, g, b);
        printf("%s" RESET "\n", text);
        fflush(stdout);
        ms_sleep(300);
        printf("\033[1A\033[2K"); // move up + clear line
        ms_sleep(200);
    }
    print_rgb(r, g, b);
    printf("%s" RESET "\n", text);
}

void fwz_anim_scroll(const char *text, int r, int g, int b) {
    int width = 40;
    int len = strlen(text);
    int total = width + len + width;
    char padded[FWZ_MAX_STR * 2];
    memset(padded, ' ', width);
    strncpy(padded + width, text, FWZ_MAX_STR-1);
    memset(padded + width + len, ' ', width);
    padded[total] = '\0';

    for (int i = 0; i < total - width; i++) {
        print_rgb(r, g, b);
        printf("\r%.40s" RESET, padded + i);
        fflush(stdout);
        ms_sleep(50);
    }
    printf("\n");
}

void fwz_anim_rgbcycle(const char *text, float duration) {
    int steps = (int)(duration * 20);
    char esc[32];
    for (int i = 0; i < steps; i++) {
        fwz_color_cycle(esc, i);
        printf("\r%s%s" RESET, esc, text);
        fflush(stdout);
        ms_sleep(50);
    }
    printf("\n");
}

void fwz_anim_matrix(float duration) {
    int steps = (int)(duration * 10);
    const char *chars = "01アイウエオカキ!@#$%";
    int cols = 40;
    srand(time(NULL));
    for (int s = 0; s < steps; s++) {
        for (int c = 0; c < cols; c++) {
            int idx = rand() % strlen(chars);
            int g = 100 + rand() % 155;
            print_rgb(0, g, 0);
            // Print random single char (handle multi-byte)
            printf("%c", chars[idx]);
        }
        printf(RESET "\n");
        fflush(stdout);
        ms_sleep(100);
    }
}

void fwz_anim_progress(const char *label, int r, int g, int b) {
    int width = 30;
    for (int i = 0; i <= width; i++) {
        int pct = (int)((float)i / width * 100);
        print_rgb(r, g, b);
        printf("\r%s [", label);
        for (int j = 0; j < width; j++)
            printf("%s", j < i ? "█" : "░");
        printf("] %d%%" RESET, pct);
        fflush(stdout);
        ms_sleep(60);
    }
    printf("\n");
}

void fwz_anim_fadein(const char *text, int r, int g, int b) {
    for (int i = 0; i <= 8; i++) {
        int dim = (int)((float)i / 8 * 255);
        int nr = (r * dim) / 255;
        int ng = (g * dim) / 255;
        int nb = (b * dim) / 255;
        printf("\r");
        print_rgb(nr, ng, nb);
        printf("%s" RESET, text);
        fflush(stdout);
        ms_sleep(60);
    }
    printf("\n");
}

// ─────────────────────────────────────────────
//  ANIMATE DISPATCHER
// ─────────────────────────────────────────────

void fwz_animate(FWZState *s, const char *type, const char *args) {
    int r = s->color_set ? s->cur_r : 0;
    int g = s->color_set ? s->cur_g : 255;
    int b = s->color_set ? s->cur_b : 150;

    char TYPE[64];
    strncpy(TYPE, type, 63);
    str_upper(TYPE);

    if (strcmp(TYPE, "TYPE") == 0) {
        fwz_anim_type(args, r, g, b);
    } else if (strcmp(TYPE, "GLITCH") == 0) {
        fwz_anim_glitch(args, r, g, b, 6);
    } else if (strcmp(TYPE, "BLINK") == 0) {
        int times = atoi(args);
        if (times <= 0) times = 3;
        fwz_anim_blink(args, r, g, b, times);
    } else if (strcmp(TYPE, "SCROLL") == 0) {
        fwz_anim_scroll(args, r, g, b);
    } else if (strcmp(TYPE, "RGBCYCLE") == 0) {
        // args: "text" duration
        char text[FWZ_MAX_STR];
        float dur = 3.0f;
        // parse: first quoted or word, then optional number
        if (args[0] == '"') {
            int end = 1;
            while (args[end] && args[end] != '"') end++;
            strncpy(text, args+1, end-1);
            text[end-1] = '\0';
            if (args[end+1]) dur = atof(args+end+1);
        } else {
            char tmp[FWZ_MAX_STR];
            strncpy(tmp, args, FWZ_MAX_STR-1);
            char *sp = strchr(tmp, ' ');
            if (sp) { *sp = '\0'; dur = atof(sp+1); }
            strncpy(text, tmp, FWZ_MAX_STR-1);
        }
        fwz_anim_rgbcycle(text, dur);
    } else if (strcmp(TYPE, "MATRIX") == 0) {
        float dur = args[0] ? atof(args) : 3.0f;
        fwz_anim_matrix(dur);
    } else if (strcmp(TYPE, "PROGRESS") == 0) {
        const char *label = args[0] ? args : "Loading";
        fwz_anim_progress(label, r, g, b);
    } else if (strcmp(TYPE, "FADEIN") == 0) {
        fwz_anim_fadein(args, r, g, b);
    } else {
        printf("\033[38;2;255;100;0m[FWZ] Unknown animation: %s" RESET "\n", TYPE);
    }
}
