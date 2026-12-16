#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc-power-metrics.h"

char *get_zone_path(char *base_dir, size_t n, char *file) {
    char fmt[21] = "%s/intel-rapl:%lu";
    if (file)
        strcat(fmt, "/%s");

    char *zone_path;
    int size;

    if (file)
        size = snprintf(NULL, 0, fmt, base_dir, n, file) + 1;
    else
        size = snprintf(NULL, 0, fmt, base_dir, n) + 1;

    zone_path = malloc(sizeof(char) * size);
    if (!zone_path) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }

    if (file)
        snprintf(zone_path, size, fmt, base_dir, n, file);
    else
        snprintf(zone_path, size, fmt, base_dir, n);
    return zone_path;
}

int enumerate_power_zones(char *base_dir) {
    fprintf(stderr, "Enumerating zones in %s\n", base_dir);

    int count = 0;
    DIR *zone_dir = NULL;

    do {
        char *zone_path = get_zone_path(base_dir, count, NULL);

        zone_dir = opendir(zone_path);
        if (zone_dir) {
            closedir(zone_dir);
            ++count;
        }

        free(zone_path);
    } while (NULL != zone_dir);

    return count;
}
