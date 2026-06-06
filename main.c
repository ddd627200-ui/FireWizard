#include "fwz.h"
#include <stdlib.h>

int main(int argc, char *argv[]) {
    // Allocate on heap to avoid stack overflow (FWZState is large)
    FWZState *s = (FWZState *)calloc(1, sizeof(FWZState));
    if (!s) { fprintf(stderr, "Out of memory\n"); return 1; }

    // Set home directory
    const char *home = getenv("HOME");
    if (!home) home = "/tmp";
    strncpy(s->home, home, sizeof(s->home)-1);

    // Ensure ~/.fwz/modules exists
    char moddir[600];
    snprintf(moddir, sizeof(moddir), "mkdir -p '%s/.fwz/modules' 2>/dev/null", s->home);
    system(moddir);

    if (argc == 1) {
        fwz_repl(s);
    } else if (argc == 2) {
        if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
            fwz_print_banner();
            fwz_print_help();
        } else if (strcmp(argv[1], "--version") == 0 || strcmp(argv[1], "-v") == 0) {
            printf("FWZ Lang v%s\n", FWZ_VERSION);
        } else {
            fwz_run_file(s, argv[1]);
        }
    } else if (argc == 3 && strcmp(argv[1], "install") == 0) {
        fwz_mod_install(s, argv[2]);
    } else {
        fwz_run_file(s, argv[1]);
    }

    free(s);
    return 0;
}
