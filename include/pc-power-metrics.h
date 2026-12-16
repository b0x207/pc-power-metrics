#ifndef _PC_POWER_METRICS_H_
#define _PC_POWER_METRICS_H_

#include <stddef.h>
#include <stdint.h>

#define POWERCAP_DIR "/sys/devices/virtual/powercap/intel-rapl"
#define SI_MICRO_FACTOR 1000000

typedef struct reading_result_t {
    uint64_t value;
    uint8_t is_error;
} reading_result_t;

typedef struct sample_result_t {
    double value;
    uint8_t is_error;
} sample_result_t;

char *get_zone_path(char *base_dir, size_t n, char *file);
int check_powercap_dir();
int check_rapl_enabled();
int enumerate_power_zones(char *base_dir);
reading_result_t take_reading(char *zone_path);
sample_result_t sample(char *zone_path);

#endif
