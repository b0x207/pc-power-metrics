#ifndef _SYSFS_H_
#define _SYSFS_H_

#include <stddef.h>

typedef struct zone_node_t {
    char *name;
    char *path;

    /**
     * A null terminated array of nodes
     */
    struct zone_node_t **children;
} zone_node_t;

/**
 * Build a zone path string starting at `base_dir`.
 *
 * The formatting string used depends upon `file` and `parent` where `parent`
 * is the zone number of the parent for a subzone.
 */
char *get_zone_path(char *base_dir, size_t n, char *file, int parent);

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

/**
 * Counts the total number of zones from an initial null terminated list of
 * root-level power zones.
 */
int count_zones(zone_node_t **root_list);

char *get_zone_name(char *zone_path);

/*** DISPLAY METHODS ***/

int visit_zones(zone_node_t **zones, double *total, int depth);
int visit_zone(zone_node_t *zone, double *total, int depth);

#endif // _SYSFS_H_
