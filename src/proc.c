#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pc-power-metrics.h"

static int fill_process_info(proc_info_t *info, char *name);
static int parse_stat(char *raw, size_t *utime, size_t *stime);

proc_info_t *list_processes(size_t *count) {
    proc_info_t *result = NULL;
    DIR *proc_dir = opendir(PROC_DIR);
    if (!proc_dir) {
        fprintf(stderr, "Failed to open %s! %s\n", PROC_DIR, strerror(errno));
        goto err_exit;
    }

    // 1000 is arbitrary and holds little significance
    size_t result_size = 1000;
    result = calloc(result_size, sizeof(proc_info_t));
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
        if (fill_process_info(&info, ent->d_name) < 0)
            // Sometimes a process ends in between reading the directory entry
            // and populating its information
            continue;

        result[*count] = info;

        if (*count + 1 >= result_size) {
            result_size *= 2;
            proc_info_t *new = reallocarray(result, result_size, sizeof(proc_info_t));
            if (!new) {
                fprintf(stderr, "Failed to allocate memory! %s\n",
                        strerror(errno));
                goto err_exit_with_dir;
            }
            result = new;
        }

        (*count)++;
    }

    if (errno != 0) {
        fprintf(stderr, "Failed to read dir! %s\n", strerror(errno));
        goto err_exit_with_dir;
    }

    closedir(proc_dir);
    return result;

err_exit_with_dir:
    closedir(proc_dir);
err_exit:
    for (size_t i = 0; result && i < *count; i++)
        free(result[i].name);
    free(result);
    *count = 0;
    return NULL;
}

int fill_process_info(proc_info_t *info, char *name) {
    char path[PATH_MAX] = "/proc/";
    strcat(path, name);
    strcat(path, "/stat");

    char *contents = read_file(path);
    if (!contents)
        return -1;

    if (parse_stat(contents, &info->utime, &info->stime) < 0)
        goto err_exit;

    char *end;
    info->pid = strtol(name, &end, 10);
    if (name == end || errno)
        goto err_exit;

    char comm_path[PATH_MAX] = "/proc/";
    strcat(comm_path, name);
    strcat(comm_path, "/comm");

    info->name = read_file(comm_path);
    if (!info->name)
        goto err_exit;

    // Most process names are capped at 16 characters but kernel worker threads
    // can have a name longer than 16 characters. Their names don't matter much
    // so we'll enforce that limit.
    // See lore.kernel.org/stable/20240709162007.30160-38-sashal@kernel.org/t
    if (strlen(info->name) > 16)
        info->name[16] = '\0';

    // Strip newline
    info->name[strlen(info->name) - 1] = '\0';

    free(contents);
    return 0;

err_exit:
    free(contents);
    return -1;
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

void free_processes(proc_info_t *procs, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (procs[i].name) free(procs[i].name);
    }
    free(procs);
}

int compare_processes(const void *a, const void *b) {
    proc_info_t *ap = (proc_info_t *) a;
    proc_info_t *bp = (proc_info_t *) b;

    return (bp->stime + bp->utime) - (ap->stime + ap->utime);
}

int print_top_processes(double total_wattage) {
    size_t procs_count;
    size_t total_jiffies = 0;
    proc_info_t *procs = list_processes(&procs_count);
    if (!procs) {
        fprintf(stderr, "Failed to list processes!\n");
        return -1;
    }

    for (size_t i = 0; i < procs_count; i++) {
        total_jiffies += procs[i].utime + procs[i].stime;
    }

    qsort(procs, procs_count, sizeof(proc_info_t), compare_processes);

    printf("+----+------------------+---------+-----------+------------+-----------------+\n");
    printf("| #  |  Time scheduled  | %% Share |  Wattage  |    PID     |     Name        |\n");
    printf("+----+------------------+---------+-----------+------------+-----------------+\n");

    size_t top_n = procs_count < 10 ? procs_count : 10;
    for (size_t i = 0; i < top_n; i++) {
        size_t jiffies = procs[i].stime + procs[i].utime;
        double percent = (double) jiffies / total_jiffies;
        double relative_wattage = percent * total_wattage;
        printf(
            "| %02lu | %8lu jiffies | %6.2lf%% | %7.2lf W | %-10d | %-15s |\n",
            i + 1, jiffies, percent * 100.0, relative_wattage, procs[i].pid,
            procs[i].name
        );
    }

    printf("+----+------------------+---------+-----------+------------+-----------------+\n");

    free_processes(procs, procs_count);

    return 0;
}
