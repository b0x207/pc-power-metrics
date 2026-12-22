#include <bits/time.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <unistd.h>
#include "pc-power-metrics.h"

static reading_result_t take_reading_(void *base, size_t size);

reading_result_t take_reading(sample_arg_t arg) {
    return take_reading_(arg.base, arg.size);
}

reading_result_t take_reading_(void *base, size_t size) {
    reading_result_t result = {
        .value = 0,
        .is_error = 1
    };

    return result;
}
