#include <bits/time.h>
#include <stdint.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>
#include "pc-power-metrics.h"

sample_result_t sample(sample_arg_t arg) {
    sample_result_t result = {
        .value = 0,
        .is_error = 0
    };

    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // We sample 3 values for a more accurate average
    reading_result_t res1 = take_reading(arg);
    usleep(TIME_DELTA);

    reading_result_t res2 = take_reading(arg);
    usleep(TIME_DELTA);

    reading_result_t res3 = take_reading(arg);

    clock_gettime(CLOCK_MONOTONIC, &end);

    if (res1.is_error || res2.is_error || res3.is_error) {
        result.is_error = 1;
        return result;
    }

    double tdiff = ((double) end.tv_nsec - start.tv_nsec) / 1E9;
    tdiff += (double) (end.tv_sec - start.tv_sec);

    uint64_t diff1 = res2.value - res1.value;
    uint64_t diff2 = res3.value - res2.value;

    double energy_avg = (double) (diff1 + diff2) / 2;
    double t_avg = tdiff / 2;

    // Conversion to watts
    result.value = (energy_avg / SI_MICRO_FACTOR) / t_avg;

    return result;
}
