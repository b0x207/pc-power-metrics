#include <errno.h>
#include <locale.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <wchar.h>
#include "pc-power-metrics.h"

static int visit_zones(zone_node_t **zones, double *total, int depth);
static int visit_zone(zone_node_t *zone, double *total, int depth);
static int print_top_processes(double total_wattage);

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
    for (int i = 0; i < 16; i++) printf("\n");

    do {
        // For looped mode, keeps prints in the same area without scrolling
        printf("\x1b[15A");

        double total_wattage = 0.0;
        if (visit_zones(tl_power_zones, &total_wattage, 0) < 0) {
            free_power_zones(tl_power_zones);
            return EXIT_FAILURE;
        }

        printf("\n");

        if (print_top_processes(total_wattage) < 0) {
            free_power_zones(tl_power_zones);
            return EXIT_FAILURE;
        }

    } while (loop);

    free_power_zones(tl_power_zones);

    return EXIT_SUCCESS;
}

int print_top_processes(double total_wattage) {
    size_t procs_count;
    size_t total_jiffies = 0;
    proc_info_t *procs = list_processes(&procs_count);
    if (!procs) {
        fprintf(stderr, "Failed to list processes!\n");
        return -1;
    }

    for (size_t i = 0; i < procs_count; i++) {
        total_jiffies += procs[i].utime + procs[i].stime;
    }

    qsort(procs, procs_count, sizeof(proc_info_t), compare_processes);

    size_t top_n = procs_count < 10 ? procs_count : 10;
    for (size_t i = 0; i < top_n; i++) {
        size_t jiffies = procs[i].stime + procs[i].utime;
        double percent = (double) jiffies / total_jiffies;
        double relative_wattage = percent * total_wattage;
        printf(
            "%02lu. %8lu jiffies (%6.2lf%% or %7.2lf Watts) - pid %-10d %s\n",
            i + 1, jiffies, percent * 100.0, relative_wattage, procs[i].pid,
            procs[i].name
        );
    }

    free_processes(procs, procs_count);

    return 0;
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
