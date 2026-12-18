#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <wchar.h>
#include "pc-power-metrics.h"

static int visit_zones(zone_node_t **zones, int depth);
static int print_zone(zone_node_t *zone, int depth);

int main(int argc, char **argv) {
    setlocale(LC_ALL, "");

    int loop = argc > 1 && strcmp(argv[1], "looped") == 0;

    if (check_powercap_dir() < 0 || check_rapl_enabled() != 1) {
        fprintf(stderr, "This computer must support Intel RAPL and have a powercap sysfs!\n");
        return EXIT_FAILURE;
    }

    zone_node_t **tl_power_zones = enumerate_power_zones(POWERCAP_DIR, -1);
    if (NULL == tl_power_zones) {
        return EXIT_FAILURE;
    }

    fprintf(stderr, "Found %d RAPL power zones\n", count_zones(tl_power_zones));

    // Spacing
    for (int i = 0; i < 5; i++) printf("\n");

    do {
        // For looped mode, keeps prints in the same area without scrolling
        printf("\x1b[4A");

        int result = visit_zones(tl_power_zones, 0);

        if (result < 0) {
            free_power_zones(tl_power_zones);
            return EXIT_FAILURE;
        }
    } while (loop);

    free_power_zones(tl_power_zones);

    // List all processes
    size_t procs_count;
    size_t total_jiffies = 0;
    proc_info_t *procs = list_processes(&procs_count);
    for (size_t i = 0; i < procs_count; i++) {
        total_jiffies += procs[i].utime + procs[i].stime;
    }

    printf("%lu jiffies in total\n", total_jiffies);
    free(procs);

    return EXIT_SUCCESS;
}

int visit_zones(zone_node_t **zones, int depth) {
    if (!zones)
        return 0;

    for (int i = 0; zones[i] != NULL; i++) {
        int res1 = print_zone(zones[i], depth);
        int res2 = visit_zones(zones[i]->children, depth + 1);

        if (res1 < 0 || res2 < 0)
            return -1;
    }

    return 0;
}

int print_zone(zone_node_t *zone, int depth) {
    wchar_t *padding = malloc(sizeof(wchar_t) * (depth + 1));
    if (!padding) {
        fprintf(stderr, "\nFailed to allocate memory! %s\n", strerror(errno));
        return -1;
    }
    for (int i = 0; i < depth; i++)
        padding[i] = L'─';
    padding[depth] = L'\0';

    char *path = concat_str(zone->path, "/energy_uj");
    if (!path) {
        free(padding);
        return -1;
    }

    sample_result_t result = sample(path);
    free(path);

    if (1 == result.is_error) {
        fprintf(stderr, "Failed to sample power consumption\n");
        free(padding);
        return -1;
    }

    // To get unicode, the stdout stream must be switch from byte orientation
    // into wide orientation. Annoyingly, this requires reopening the file
    // descriptor and must also be done afterwards to return to byte
    // orientation.
    freopen(NULL, "w", stdout);
    fwide(stdout, 1);

    // Clear the current line (in case we are in live mode)
    wprintf(L"\x1b[2K");

    wprintf(L"├%ls─ %s: %f Watts\n", padding, zone->name, result.value);

    freopen(NULL, "w", stdout);
    fwide(stdout, -1);

    free(padding);
    return 0;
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
