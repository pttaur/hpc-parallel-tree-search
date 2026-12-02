#define _GNU_SOURCE
#include "nqueens.h"

static void usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [-n N] [-d DEPTH]\n"
            "  -n N      board size, 1..%d (default 16)\n"
            "  -d DEPTH  split depth (default N: no split)\n",
            prog, NQ_MAX_BOARD);
}

int main(int argc, char **argv) {
    int n = 16;
    int depth = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            n = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            depth = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        } else {
            usage(argv[0]);
            return 2;
        }
    }

    if (n < 1 || n > NQ_MAX_BOARD) {
        usage(argv[0]);
        return 2;
    }
    if (depth <= 0 || depth > n) {
        depth = n;
    }

    uint32_t all = nq_all_mask(n);
    double t0 = nq_now();
    long long solutions = nq_count(all, 0, 0, 0);
    double t1 = nq_now();
    double solve_time = t1 - t0;

    printf("n=%d solutions=%lld time=%.6f s\n", n, solutions, solve_time);
    printf("RESULT n=%d solutions=%lld solve_time=%.6f workers=1 depth=%d tasks=1\n",
           n, solutions, solve_time, depth);
    return 0;
}
