#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <libgen.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include "mmio.h"
#include "pc-power-metrics.h"

#define DRIVER_FALLBACK_PATH "/sys/bus/pci/drivers/proc_thermal"
#define DEVICES_PATH "/sys/devices/"

// A singleton that enables optionally falling back onto the legacy driver
static char DRIVER_PATH[45] = "/sys/bus/pci/drivers/proc_thermal_pci";

static int get_resource0_size(char *path, unsigned long long *start,
                              unsigned long long *end);

int prepare_meta(meta_t *meta) {
    printf("Search for device... ");
    char *device_path = find_rapl_mmio();
    if (!device_path) {
        printf("no\n");
        fprintf(stderr, "Failed to find a suitable RAPL MMIO device! "
                        "Are you sure your system supports MMIO?\n");
        return -1;
    }

    printf("%s\n", device_path);

    // Intel's provided driver automatically binds to the MMIO device.
    // In order to mmap it, the device must first be unbound from the driver.
    if (unbind_mmio_driver(device_path) < 0) {
        fprintf(stderr, "Failed to unbind driver from device!\n");
        free(device_path);
        return -1;
    }

    char resource_path[PATH_MAX];
    snprintf(resource_path, sizeof(resource_path), "%s/resource", device_path);
    char resource0_path[PATH_MAX];
    snprintf(resource0_path, sizeof(resource0_path), "%s/resource0",
             device_path);

    unsigned long long start, end;
    if (get_resource0_size(resource_path, &start, &end) < 0) {
        free(device_path);
        return -1;
    }

    int fd = open(resource0_path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        perror("open");
        free(device_path);
        return -1;
    }

    unsigned long long size = end - start + 1;
    void *base = mmap(NULL, size, PROT_READ, MAP_SHARED, fd, 0);
    if (base == MAP_FAILED) {
        fprintf(stderr, "Failed to mmap device resource! %s\n",
                strerror(errno));
        close(fd);
        free(device_path);
        return -1;
    }

    meta->base = base;
    meta->size = size;
    meta->device_path = device_path;

    close(fd);
    return 0;
}

void cleanup_meta(meta_t meta) {
    munmap(meta.base, meta.size);
    rebind_mmio_driver(meta.device_path);
    free(meta.device_path);
}

int display_and_calculate_total(meta_t meta, double *total_wattage) {
    sample_result_t result = sample(meta);
    if (result.is_error) {
        fprintf(stderr, "Failed to read sample!\n");
        return -1;
    }

    // package-0 is the only power domain that is always "on" and thus, is the
    // only one currently available over MMIO.
    print_domains_header();
    print_domain("package-0", result.value, 0);
    print_domains_footer();

    *total_wattage = result.value;

    return 0;
}

int get_resource0_size(char *path, unsigned long long *start,
                       unsigned long long *end) {
    FILE *file = fopen(path, "r");
    if (!file) {
        perror("get_resource0_size: fopen");
        return -1;
    }

    unsigned long long flags;
    if (fscanf(file, "%llx %llx %llx", start, end, &flags) < 3) {
        fprintf(stderr, "Failed to parse resources file!\n");
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

char *find_rapl_mmio() {
    DIR *dir = opendir(DRIVER_PATH);
    if (!dir) {
        printf("Trying legacy driver... ");
        strcpy(DRIVER_PATH, DRIVER_FALLBACK_PATH);
        dir = opendir(DRIVER_PATH);
    }

    if (!dir)
        return NULL;

    struct dirent *ent;
    struct stat st;
    errno = 0;
    char path[PATH_MAX];
    char *target = calloc(PATH_MAX, sizeof(char));
    if (!target) {
        perror("calloc");
        goto err_exit;
    }

    while ((ent = readdir(dir))) {
        if (errno != 0) {
            // Invalid argument indicates the end of all directory entries
            if (errno != EINVAL) perror("readdir");
            goto err_exit;
        }
        if (ent->d_type == DT_DIR)
            continue;

        snprintf(path, sizeof(path), "%s/%s", DRIVER_PATH, ent->d_name);

        int res = lstat(path, &st);
        if (res && errno) {
            perror("lstat");
            goto err_exit;
        }
        if (res || !S_ISLNK(st.st_mode))
            continue;

        if (realpath(path, target) == NULL) {
            perror("realpath");
            goto err_exit;
        }

        // Not an actual device (e.g. module dir symlink)
        if (strstr(target, DEVICES_PATH) == NULL)
            continue;

        // Accept the first file to pass all the checks
        break;
    }

    closedir(dir);
    return target;

err_exit:
    closedir(dir);
    return NULL;
}

int unbind_mmio_driver(char *device_path) {
    char unbind_path[PATH_MAX];
    snprintf(unbind_path, sizeof(unbind_path), "%s/unbind", DRIVER_PATH);

    char *bus_id = basename(device_path);

    FILE *file = fopen(unbind_path, "w");
    if (!file) {
        perror("fopen");
        return -1;
    }

    if (fprintf(file, "%s", bus_id) < 0) {
        perror("fprintf");
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}

int rebind_mmio_driver(char *device_path) {
    char bind_path[PATH_MAX];
    snprintf(bind_path, sizeof(bind_path), "%s/bind", DRIVER_PATH);

    char *bus_id = basename(device_path);

    FILE *file = fopen(bind_path, "w");
    if (!file) {
        perror("fopen");
        return -1;
    }

    if (fprintf(file, "%s", bus_id) < 0) {
        perror("fprintf");
        fclose(file);
        return -1;
    }

    fclose(file);
    return 0;
}
