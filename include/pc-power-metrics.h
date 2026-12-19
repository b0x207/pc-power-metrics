#ifndef _PC_POWER_METRICS_H_
#define _PC_POWER_METRICS_H_

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#define PROC_DIR "/proc"
#define POWERCAP_DIR "/sys/devices/virtual/powercap/intel-rapl"
#define SI_MICRO_FACTOR 1000000

typedef struct zone_node_t {
    char *name;
    char *path;

    /**
     * A null terminated array of nodes
     */
    struct zone_node_t **children;
} zone_node_t;

typedef struct reading_result_t {
    uint64_t value;
    uint8_t is_error;
} reading_result_t;

typedef struct sample_result_t {
    double value;
    uint8_t is_error;
} sample_result_t;

typedef struct proc_info_t {
    pid_t pid;
    char *name;

    // Number of userspace jiffies
    size_t utime;

    // Number of kernel-space jiffies
    size_t stime;
} proc_info_t;

/**
 * Build a zone path string starting at `base_dir`.
 *
 * The formatting string used depends upon `file` and `parent` where `parent`
 * is the zone number of the parent for a subzone.
 */
char *get_zone_path(char *base_dir, size_t n, char *file, int parent);

char *concat_str(char *a, char *b);

char *read_file(char *path);

int check_powercap_dir();
int check_rapl_enabled();

/**
 * Recursively enumerate all power zones.
 *
 * Set `parent` to -1 if `base_dir` is the containing directory for all
 * root-level power zones (e.g. /sys/devices/virtual/powercap/intel-rapl).
 *
 * Returns a null terminated list of the root-level power zones.
 */
zone_node_t **enumerate_power_zones(char *base_dir, int parent);

void free_power_zones(zone_node_t **root_list);

char *get_zone_name(char *zone_path);

/**
 * Counts the total number of zones from an initial null terminated list of
 * root-level power zones.
 */
int count_zones(zone_node_t **root_list);

reading_result_t take_reading(char *zone_path);
sample_result_t sample(char *zone_path);

proc_info_t *list_processes(size_t *count);

void free_processes(proc_info_t *procs, size_t count);

/**
 * Compare function for sorting high to low
 */
int compare_processes(const void *a, const void *b);

#endif
