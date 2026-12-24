#include <bits/time.h>
#include <sys/select.h>
#include <unistd.h>
#include "mmio.h"
#include "pc-power-metrics.h"

static reading_result_t take_reading_(void *base);

reading_result_t take_reading(sample_arg_t arg) {
    return take_reading_(arg.base);
}

reading_result_t take_reading_(void *base) {
    reading_result_t result = {
        .value = 0,

        // Reads out of an mmaped buffer are functionally infallible since any
        // errors will result in a SIGBUS which we treat as fatal to the
        // entire program.
        .is_error = 0
    };

    uint32_t units = *((volatile uint32_t*) (base + RAPL_MMIO_UNITS_OFFSET));

    // MSR_RAPL_POWER_UNIT stores the scaling factor in bits 8 through 12
    uint8_t status_units = (units & 0x1F00) >> 8;
    uint64_t scaling_factor = 1ULL << status_units;

    // The energy status field is technically a quad word but only the lower
    // 32 bits are actually used (upper is reserved).
    uint32_t status = *((volatile uint32_t*) (base + RAPL_MMIO_STATUS_OFFSET));

    // Convert to microjoules to be consistent with the MSR backend
    result.value = (uint64_t) status * SI_MICRO_FACTOR / scaling_factor;

    return result;
}
