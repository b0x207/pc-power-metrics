#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "pc-power-metrics.h"

#define CHUNK_SIZE 4096

char *read_file(char *path) {
    FILE *file = fopen(path, "r");
    if (!file)
        return NULL;

    size_t read_offset = 0;
    size_t size = CHUNK_SIZE;
    size_t n_read;
    char *buf = malloc(size);
    if (!buf) {
        perror("malloc");
        goto err_exit;
    }

    do {
        n_read = fread(buf + read_offset, 1, CHUNK_SIZE, file);
        if (ferror(file)) {
            perror("fread");
            goto err_exit;
        }

        read_offset += n_read;

        if (read_offset == size) {
            size *= 2;
            char *new = realloc(buf, size);
            if (!new) {
                perror("realloc");
                goto err_exit;
            }
            buf = new;
        }
    } while (n_read == CHUNK_SIZE);

    buf[read_offset] = '\0';
    fclose(file);
    return buf;

err_exit:
    free(buf);
    fclose(file);
    return NULL;
}
