#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <wchar.h>
#include "pc-power-metrics.h"

int main(int argc, char **argv) {
    setlocale(LC_ALL, "");

    int loop = argc > 1 && strcmp(argv[1], "looped") == 0;

    if (check_powercap_dir() < 0 || check_rapl_enabled() != 1) {
        fprintf(stderr, "This computer must support Intel RAPL and have a powercap sysfs!\n");
        return EXIT_FAILURE;
    }

    meta_t meta;
    if (prepare_meta(&meta) < 0)
        return EXIT_FAILURE;

    // Spacing
    for (int i = 0; i < RESERVE_LINES + 1; i++) printf("\n");

    do {
        // For looped mode, keeps prints in the same area without scrolling
        printf("\x1b[" STR(RESERVE_LINES) "A");
        fflush(stdout);

        double total_wattage = 0.0;
        if (display_and_calculate_total(meta, &total_wattage) < 0) {
            cleanup_meta(meta);
            return EXIT_FAILURE;
        }

        printf("\n");

        if (print_top_processes(total_wattage) < 0) {
            cleanup_meta(meta);
            return EXIT_FAILURE;
        }

    } while (loop);

    cleanup_meta(meta);
    return EXIT_SUCCESS;
}

void print_domain(char *domain, double wattage, size_t depth) {
    wchar_t *padding = malloc(sizeof(wchar_t) * (depth + 1));
    if (!padding) {
        fprintf(stderr, "\nFailed to allocate memory! %s\n", strerror(errno));
    }
    for (size_t i = 0; i < depth; i++)
        padding[i] = L'─';
    padding[depth] = L'\0';

    // To get unicode, the stdout stream must be switch from byte orientation
    // into wide orientation. Annoyingly, this requires reopening the file
    // descriptor and must also be done afterwards to return to byte
    // orientation.
    freopen(NULL, "w", stdout);
    fwide(stdout, 1);

    // Clear the current line (in case we are in live mode)
    wprintf(L"\x1b[2K");

    wprintf(L"\x1b[90m├%ls─\x1b[0m \x1b[36m%s:\x1b[0m %.4f Watts\n", padding,
            domain, wattage);

    freopen(NULL, "w", stdout);
    fwide(stdout, -1);

    free(padding);
}

char *concat_str(char *a, char *b) {
    size_t size = strlen(a) + strlen(b) + 1;
    char *result = malloc(sizeof(char) * size);
    if (!result) {
        fprintf(stderr, "\nFailed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }

    result[size - 1] = '\0';
    strcpy(result, a);
    strcat(result, b);

    return result;
}
