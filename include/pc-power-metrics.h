#ifndef _PC_POWER_METRICS_H_
#define _PC_POWER_METRICS_H_

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include "mmio.h"
#include "msr.h"
#include "proc.h"

#define TIME_DELTA 100000
#define SI_MICRO_FACTOR 1000000

#define ANSI_ENTER_ALTERNATE_SCREEN "\x1b[?1049h"
#define ANSI_EXIT_ALTERNATE_SCREEN "\x1b[?1049l"
#define ANSI_TOP_LEFT "\x1b[1;1H"

#define STR_IMPL(x) #x
#define STR(x) STR_IMPL(x)

#ifdef ENABLE_MMIO
    #define RESERVE_LINES 20

    // Although we don't interact with the sysfs driver anywhere else, it is
    // the most sensible check to test if MMIO+RAPL is enabled.
    #define POWERCAP_DIR "/sys/devices/virtual/powercap/intel-rapl-mmio"

    /**
     * An aliased type to abstract the different metadata types depending on if
     * MMIO is enabled.
     *
     * This type represents the result of calling mmap on an MMIO resource.
     */
    typedef struct {
        void *base;
        unsigned long long size;
        char *device_path;
    } meta_t;

    typedef meta_t sample_arg_t;
#else
    #define RESERVE_LINES 23

    #define POWERCAP_DIR "/sys/devices/virtual/powercap/intel-rapl"

    /**
     * An aliased type to abstract the different metadata types depending on if
     * MMIO is enabled.
     *
     * This type represents the root element list for the tree of power zones
     * that can be read via the MSR driver interface.
     */
    typedef zone_node_t** meta_t;

    /**
     * A zone path
     */
    typedef char* sample_arg_t;
#endif

typedef struct reading_result_t {
    uint64_t value;
    uint8_t is_error;
} reading_result_t;

typedef struct sample_result_t {
    double value;
    uint8_t is_error;
} sample_result_t;

char *concat_str(char *a, char *b);
char *read_file(char *path);

int check_powercap_dir();
int check_rapl_enabled();

void print_domains_header();
void print_domains_footer();
void print_domain(char *domain, double wattage, size_t depth);

/**
 * Prepares the correct type of metadata for reading samples.
 *
 * With MMIO, this involves finding the right PCIe device and mmaping the
 * associated file. Otherwise, this involves correctly discovering all the
 * right power domains for the sysfs MSR driver interface.
 */
int prepare_meta(meta_t *meta);

void cleanup_meta(meta_t meta);

/**
 * Prints some sort of display depending upon the enabled backend.
 * Additionally, a total wattage is calculated.
 */
int display_and_calculate_total(meta_t meta, double *total_wattage);

/**
 * Get a single sample.
 *
 * NOTE: `arg` is just passed through to `take_reading`. See its declaration
 * for more details about it.
 */
sample_result_t sample(sample_arg_t arg);

/**
 * Read a single value
 *
 * `arg` is an caller-side abstraction over the differences between MMIO and
 * MSR.
 */
reading_result_t take_reading(sample_arg_t arg);

#endif
