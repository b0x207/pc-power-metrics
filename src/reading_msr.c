#include <bits/time.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>
#include "pc-power-metrics.h"

static reading_result_t take_reading_(char *zone_path);

reading_result_t take_reading(sample_arg_t arg) {
    return take_reading_(arg);
}

reading_result_t take_reading_(char *zone_path) {
    reading_result_t result = {
        .value = 0,
        .is_error = 0
    };
    FILE *energy_file = fopen(zone_path, "r");
    if (NULL == energy_file) {
        fprintf(stderr, "Failed to take a reading: %s\n", strerror(errno));
        result.is_error = 1;
        return result;
    }

    int res = fscanf(energy_file, "%" SCNu64, &result.value);
    (void)res;

    if (ferror(energy_file)) {
        fclose(energy_file);
        fprintf(stderr, "Failed to read value: %s\n", strerror(errno));
        result.is_error = 1;
        return result;
    }

    fclose(energy_file);

    return result;
}
