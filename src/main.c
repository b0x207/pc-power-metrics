#include <errno.h>
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>
#include "mmio.h"
#include "pc-power-metrics.h"

static int init_signals();
static void sig_handler(int _signo, siginfo_t *_info, void *_context);

// In order to rebind the MMIO driver on signals, the handler must have access
// to the device path. This therefore requires a global pointer to the
// initialized metadata.
meta_t *META = NULL;

int main(int argc, char **argv) {
    // Ensure that the binary is an suid
    if (getuid() == geteuid()) {
        fprintf(stderr, "This binary does not have the suid bit set!\n");
        return EXIT_FAILURE;
    }

    setlocale(LC_ALL, "");

    int loop = argc > 1 && strcmp(argv[1], "looped") == 0;
    if (argc > 1 && strcmp(argv[1], "looped") != 0) {
        fprintf(stderr, "Unknown argument %s\n", argv[1]);
        return EXIT_FAILURE;
    }

    if (check_powercap_dir() < 0 || check_rapl_enabled() != 1) {
        fprintf(stderr, "This computer must support Intel RAPL and have a powercap sysfs!\n");
        return EXIT_FAILURE;
    }

    if (init_signals() < 0) {
        fprintf(stderr, "Failed to install signal handlers!\n");
        return EXIT_FAILURE;
    }

    meta_t meta;
    META = &meta;
    if (prepare_meta(META) < 0)
        return EXIT_FAILURE;

    if (loop)
        printf(ANSI_ENTER_ALTERNATE_SCREEN);
    else
        printf("\n");

    do {
        if (loop) {
            printf(ANSI_TOP_LEFT);
            printf("PC Power Metrics\n\n");
        }

        double total_wattage = 0.0;
        if (display_and_calculate_total(meta, &total_wattage) < 0) {
            cleanup_meta(meta);
            return EXIT_FAILURE;
        }

        printf("\n");

        if (print_top_processes(total_wattage) < 0) {
            cleanup_meta(meta);
            return EXIT_FAILURE;
        }

#ifdef ENABLE_MMIO
        // Under mmio, reads are really fast since there is only one domain
        // therefore, we pace things out when looping
        if (loop) usleep(TIME_DELTA * 4);
#endif
    } while (loop);

    if (loop) printf(ANSI_ENTER_ALTERNATE_SCREEN);

    cleanup_meta(meta);
    return EXIT_SUCCESS;
}

int init_signals() {
    struct sigaction act = { 0 };

    act.sa_flags = SA_SIGINFO;
    act.sa_sigaction = &sig_handler;
    sigemptyset(&act.sa_mask);

    if (sigaction(SIGINT, &act, NULL) == -1) {
        perror("sigaction");
        return -1;
    }

    if (sigaction(SIGTERM, &act, NULL) == -1) {
        perror("sigaction");
        return -1;
    }

    return 0;
}

void sig_handler(int _signo, siginfo_t *_info, void *_context) {
    (void)_signo;
    (void)_info;
    (void)_context;

    printf("\x1b[?1049l");
    printf("Got Signal handler. Exiting\n");

    if (META)
        cleanup_meta(*META);

    _exit(EXIT_SUCCESS);
}

void print_domains_header() {
    printf("\x1b[2K+----------------------+-----------------+\n");
    printf("\x1b[2K|        Domain        |     Wattage     |\n");
    printf("\x1b[2K+----------------------+-----------------+\n");
}

void print_domains_footer() {
    printf("\x1b[2K+----------------------+-----------------+\n");
}

void print_domain(char *domain, double wattage, size_t depth) {
    // Clear the current line (in case we are in live mode)
    printf("\x1b[2K");

    const char *domain_fmt = "%-20s";

    // Domains shouldn't be nested more than one level so this poses no risk
    if (depth > 0)
        domain_fmt = "  %-18s";

    printf("| ");
    printf(domain_fmt, domain);
    printf(" | %9.04f Watts |\n", wattage);
}

char *concat_str(char *a, char *b) {
    size_t size = strlen(a) + strlen(b) + 1;
    char *result = malloc(sizeof(char) * size);
    if (!result) {
        fprintf(stderr, "\nFailed to allocate memory! %s\n", strerror(errno));
        return NULL;
    }

    result[size - 1] = '\0';
    strcpy(result, a);
    strcat(result, b);

    return result;
}
