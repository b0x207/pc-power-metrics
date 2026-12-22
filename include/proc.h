#ifndef _PROC_H_
#define _PROC_H_

#include <stddef.h>
#include <sys/types.h>

#define PROC_DIR "/proc"

typedef struct proc_info_t {
    pid_t pid;
    char *name;

    // Number of userspace jiffies
    size_t utime;

    // Number of kernel-space jiffies
    size_t stime;
} proc_info_t;

/**
 * Get a list of all processes. `count` will be set to the number of elements
 * allocated. The caller is responsible for freeing the return value.
 */
proc_info_t *list_processes(size_t *count);

/**
 * Free a dynamically allocated list of process info
 */
void free_processes(proc_info_t *procs, size_t count);

/**
 * Compare function for sorting high to low
 */
int compare_processes(const void *a, const void *b);

int print_top_processes(double total_wattage);

#endif // _PROC_H_
