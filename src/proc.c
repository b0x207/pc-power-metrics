#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc-power-metrics.h"

static int fill_process_info(proc_info_t *info, char *name);
static int parse_stat(char *raw, size_t *utime, size_t *stime);

proc_info_t *list_processes(size_t *count) {
    DIR *proc_dir = opendir(PROC_DIR);
    if (!proc_dir) {
        fprintf(stderr, "Failed to open %s! %s\n", PROC_DIR, strerror(errno));
        goto err_exit;
    }

    // 1000 is arbitrary and holds little significance
    size_t result_size = 1000;
    proc_info_t *result = calloc(result_size, sizeof(proc_info_t));
    if (!result) {
        fprintf(stderr, "Failed to allocate memory! %s\n", strerror(errno));
        goto err_exit_with_dir;
    }

    struct dirent *ent;
    for (*count = 0;;) {
        errno = 0;
        ent = readdir(proc_dir);
        if (!ent || errno)
            break;

        if (ent->d_type != DT_DIR || strcspn(ent->d_name, "0123456789") != 0)
            continue;

        proc_info_t info;
        if (fill_process_info(&info, ent->d_name) < 0) {
            fprintf(stderr, "Failed to populate process info (%s)!\n",
                    ent->d_name);
            goto err_exit_with_dir;
        }

        printf("pid=%d stime=%lu utime=%lu\n", info.pid, info.stime, info.utime);
        result[*count] = info;

        if (*count + 1 >= result_size) {
            result_size *= 2;
            result = reallocarray(result, result_size, sizeof(proc_info_t));
            if (!result) {
                fprintf(stderr, "Failed to allocate memory! %s\n",
                        strerror(errno));
                free(result);
                goto err_exit_with_dir;
            }
        }

        (*count)++;
    }

    if (errno != 0) {
        fprintf(stderr, "Failed to read dir! %s\n", strerror(errno));
        goto err_exit_with_dir;
    }

    return result;

err_exit_with_dir:
    closedir(proc_dir);
err_exit:
    *count = 0;
    return NULL;
}

int fill_process_info(proc_info_t *info, char *name) {
    char path[PATH_MAX] = "/proc/";
    strcat(path, name);
    strcat(path, "/stat");

    char *contents = read_file(path);
    if (!contents) {
        fprintf(stderr, "Failed to read file %s! %s\n", path, strerror(errno));
        return -1;
    }

    if (parse_stat(contents, &info->utime, &info->stime) < 0) {
        fprintf(stderr, "Failed to parse pid stats!\n");
        free(contents);
        return -1;
    }

    char *end;
    info->pid = strtol(name, &end, 10);
    if (name == end || errno) {
        fprintf(stderr, "Failed to convert name to pid!");
        if (errno)
            fprintf(stderr, " %s\n", strerror(errno));
        else
            fprintf(stderr, "\n");
        free(contents);
        return -1;
    }

    free(contents);
    return 0;
}

int parse_stat(char *raw, size_t *utime, size_t *stime) {
    if (!raw)
        return -1;

    // The only complicated field is comm which can contain spaces
    char *comm_start = strchr(raw, '(');
    char *comm_end = strchr(raw, ')');
    if (!comm_start || !comm_end || comm_end < comm_start)
        return -1;

    char *tok = strtok(comm_end + 1, " ");
    if (!tok) goto err_tok;

    // utime and stime are the 14th and 15th fields. Skip up to them
    for (int i = 0; i < 10; i++) {
        tok = strtok(NULL, " ");
        if (!tok) goto err_tok;
    }

    // utime
    tok = strtok(NULL, " ");
    if (!tok) goto err_tok;
    char *end;
    *utime = strtoul(tok, &end, 10);
    if (end == tok || errno) goto err_toul;

    // stime
    tok = strtok(NULL, " ");
    if (!tok) goto err_tok;
    *stime = strtoul(tok, &end, 10);
    if (end == tok || errno) goto err_toul;

    return 0;

err_toul:
    fprintf(stderr, "strtoul failed to parse!");
    if (errno)
        fprintf(stderr, " %s\n", strerror(errno));
    else
        fprintf(stderr, "\n");
    return -1;

err_tok:
    fprintf(stderr, "strtok ended early\n");
    return -1;
}
