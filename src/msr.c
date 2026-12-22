#include "msr.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "pc-power-metrics.h"

int prepare_meta(meta_t *meta) {
    zone_node_t **tl_power_zones = enumerate_power_zones(POWERCAP_DIR, -1);
    if (NULL == tl_power_zones)
        return -1;

    int num_zones = count_zones(tl_power_zones);
    fprintf(stderr, "Found %d RAPL power zones\n", num_zones);
    if (num_zones < 1) {
        free_power_zones(tl_power_zones);
        return -1;
    }

    *meta = tl_power_zones;
    return 0;
}

void cleanup_meta(meta_t meta) {
    free_power_zones(meta);
}

int display_and_calculate_total(meta_t meta, double *total_wattage) {
    return visit_zones(meta, total_wattage, 0);
}

int visit_zones(zone_node_t **zones, double *total, int depth) {
    if (!zones)
        return 0;

    for (int i = 0; zones[i] != NULL; i++) {
        int res1 = visit_zone(zones[i], total, depth);
        int res2 = visit_zones(zones[i]->children, total, depth + 1);

        if (res1 < 0 || res2 < 0)
            return -1;
    }

    return 0;
}

int visit_zone(zone_node_t *zone, double *total, int depth) {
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

    *total += result.value;

    // To get unicode, the stdout stream must be switch from byte orientation
    // into wide orientation. Annoyingly, this requires reopening the file
    // descriptor and must also be done afterwards to return to byte
    // orientation.
    freopen(NULL, "w", stdout);
    fwide(stdout, 1);

    // Clear the current line (in case we are in live mode)
    wprintf(L"\x1b[2K");

    wprintf(L"\x1b[90m├%ls─\x1b[0m \x1b[36m%s:\x1b[0m %.4f Watts\n", padding, zone->name, result.value);

    freopen(NULL, "w", stdout);
    fwide(stdout, -1);

    free(padding);
    return 0;
}
