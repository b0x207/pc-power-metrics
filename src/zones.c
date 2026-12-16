#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc-power-metrics.h"

int enumerate_power_zones(char *base_dir) {
    fprintf(stderr, "Enumerating zones in %s\n", base_dir);

    int count = 0;
    DIR *zone_dir = NULL;

    do {
        char *zone_path;
        int size = snprintf(NULL, 0, "%s/intel-rapl:%d", base_dir, count) + 1;

        zone_path = malloc(sizeof(char) * size);
        if (!zone_path) {
            fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
            return -1;
        }

        snprintf(zone_path, size, "%s/intel-rapl:%d", base_dir, count);

        zone_dir = opendir(zone_path);
        if (zone_dir) {
            closedir(zone_dir);
            ++count;
        }

        free(zone_path);
    } while (NULL != zone_dir);

    return count;
}
