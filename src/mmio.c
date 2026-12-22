#include <stdio.h>
#include <sys/mman.h>
#include "pc-power-metrics.h"

int prepare_meta(meta_t *meta) {
    fprintf(stderr, "The MMIO backend is incomplete\n");
    return -1;
}

void cleanup_meta(meta_t meta) {
    munmap(meta.base, meta.size);
}

int display_and_calculate_total(meta_t meta, double *total_wattage) {
    return -1;
}

char *find_rapl_mmio() {
    return NULL;
}
