#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc-power-metrics.h"

static int test_dir(char *path) {
    DIR *zone_dir = opendir(path);
    if (zone_dir) {
        closedir(zone_dir);
        return 1;
    }

    return 0;
}

char *get_zone_path(char *base_dir, size_t n, char *file, int parent) {
    char fmt[30];
    if (parent >= 0)
        strcpy(fmt, "%s/intel-rapl:%lu:%lu");
    else
        strcpy(fmt, "%s/intel-rapl:%lu");
    if (file)
        strcat(fmt, "/%s");

    char *zone_path;
    int size;

    if (file && parent >= 0)
        size = snprintf(NULL, 0, fmt, base_dir, parent, n, file) + 1;
    else if (file)
        size = snprintf(NULL, 0, fmt, base_dir, n, file) + 1;
    else if (!file && parent >= 0)
        size = snprintf(NULL, 0, fmt, base_dir, parent, n) + 1;
    else
        size = snprintf(NULL, 0, fmt, base_dir, n) + 1;

    zone_path = malloc(sizeof(char) * size);
    if (!zone_path) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }

    if (file && parent >= 0)
        snprintf(zone_path, size, fmt, base_dir, parent, n, file);
    else if (file)
        snprintf(zone_path, size, fmt, base_dir, n, file);
    else if (!file && parent >= 0)
        snprintf(zone_path, size, fmt, base_dir, parent, n);
    else
        snprintf(zone_path, size, fmt, base_dir, n);
    return zone_path;
}

// TODO: simplify to zone_node_t*
zone_node_t** enumerate_power_zones(char *base_dir, int parent) {
    int count = 0;
    zone_node_t **result;

    // Discovery
    while (1) {
        char *zone_path = get_zone_path(base_dir, count, NULL, parent);
        if (!zone_path)
            return NULL;

        int exists = test_dir(zone_path);
        free(zone_path);

        if (exists)
            ++count;
        else
            break;
    }

    // Fill out results
    result = malloc(sizeof(zone_node_t *) * (count + 1));
    if (result == NULL) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }
    result[count] = NULL;

    int i;
    for (i = 0; i < count; i++) {
        zone_node_t *node = malloc(sizeof(zone_node_t));
        if (!node) {
            fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
            goto partial_cleanup;
        }
        memset(node, 0, sizeof(zone_node_t));

        node->path = get_zone_path(base_dir, i, NULL, parent);
        if (!node->path)
            goto partial_cleanup;

        node->name = get_zone_name(node->path);
        if (!node->name)
            goto partial_cleanup;

        node->children = enumerate_power_zones(node->path, i);

        result[i] = node;
    }

    return result;

partial_cleanup:
    for (int j = i; j >= 0; j--) {
        free(result[j]);
    }
    free(result);

    return NULL;
}

void free_power_zones(zone_node_t **root_list) {
    if (!root_list)
        return;

    for (int i = 0; root_list[i] != NULL; i++) {
        free_power_zones(root_list[i]->children);
        free(root_list[i]->name);
        free(root_list[i]->path);
        free(root_list[i]);
    }

    free(root_list);
}

char *get_zone_name(char *zone_path) {
    char *result = NULL;

    const char *file = "/name";
    char *path = malloc(sizeof(char) * (strlen(zone_path) + strlen(file) + 1));
    if (!path) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }

    strcpy(path, zone_path);
    strcat(path, file);

    FILE *f = fopen(path, "r");
    if (!f) {
        fprintf(stderr, "Failed to open file %s! %s\n", path, strerror(errno));
        goto exit_path;
    }

    // The file name will never be more than PATH_MAX. Since sysfs doesn't
    // support SEEK_END + ftell, we'll accept the slight memory overhead of a
    // few extra kilobytes from using PATH_MAX rather than paying the round
    // trip cost of repeatedly reading chunks and calling realloc.
    char *name = malloc(sizeof(char) * (PATH_MAX + 1));
    if (!name) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        goto exit_file;
    }
    memset(name, 0, PATH_MAX + 1);

    size_t res = fread(name, sizeof(char), PATH_MAX, f);
    (void)res;

    if (ferror(f)) {
        fprintf(stderr, "Failed to read %s! %s\n", path, strerror(ferror(f)));
        goto exit_file;
    }
    if (strlen(name) < 1) {
        fprintf(stderr, "Invalid zone name: '%s'\n", name);
        free(name);
        goto exit_file;
    }

    // Discard the newline. If the name read is actually PATH_MAX characters
    // long, then this will safely fall back to the existing null terminator.
    name[strlen(name) - 1] = '\0';
    result = name;

    // Labels to support reverse order cleanup
exit_file:
    fclose(f);
exit_path:
    free(path);

    return result;
}

int count_zones(zone_node_t **root_list) {
    if (!root_list)
        return 0;

    int count = 0;

    for (int i = 0; root_list[i] != NULL; i++)
        count += count_zones(root_list[i]->children) + 1;

    return count;
}
