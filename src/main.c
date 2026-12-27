#include <errno.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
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

void print_domains_header() {
    printf("\x1b[2K+----------------------+-----------------+\n");
    printf("\x1b[2K|        Domain        |     Wattage     |\n");
    printf("\x1b[2K+----------------------+-----------------+\n");
}

void print_domains_footer() {
    printf("\x1b[2K+----------------------+-----------------+\n");
}

void print_domain(char *domain, double wattage, size_t depth) {
    // Clear the current line (in case we are in live mode)
    printf("\x1b[2K");

    const char *domain_fmt = "%-20s";

    // Domains shouldn't be nested more than one level so this poses no risk
    if (depth > 0)
        domain_fmt = "  %-18s";

    printf("| ");
    printf(domain_fmt, domain);
    printf(" | %9.04f Watts |\n", wattage);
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
