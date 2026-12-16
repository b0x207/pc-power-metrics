#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include "pc-power-metrics.h"

int main(int argc, char **argv) {
    int loop = argc > 1 && strcmp(argv[1], "1") == 0;

    if (check_powercap_dir() < 0 || check_rapl_enabled() != 1) {
        fprintf(stderr, "This computer must support Intel RAPL and have a powercap sysfs!\n");
        return EXIT_FAILURE;
    }

    int tl_power_zones = enumerate_power_zones(POWERCAP_DIR);
    if (-1 == tl_power_zones) {
        return EXIT_FAILURE;
    }

    fprintf(stderr, "Found %d top-level RAPL power zones\n", tl_power_zones);

    do {
        for (int i = 0; i < tl_power_zones; i++) {
            printf("\nZone #%d:\n", i);

            char *zone_path = get_zone_path(POWERCAP_DIR, i, "energy_uj");

            sample_result_t result = sample(zone_path);
            free(zone_path);

            if (1 == result.is_error) {
                fprintf(stderr, "Failed to sample power consumption\n");
                return EXIT_FAILURE;
            }

            printf("%f Watts\n", result.value);
        }
    } while (loop);

    return EXIT_SUCCESS;
}
