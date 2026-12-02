#define _GNU_SOURCE
#include "nqueens.h"

#include <omp.h>

static void usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [-n N] [-t THREADS] [-d DEPTH]\n"
            "  -n N        board size, 1..%d (default 16)\n"
            "  -t THREADS  number of OpenMP threads (default: OMP_NUM_THREADS)\n"
            "  -d DEPTH    split depth (default: auto)\n",
            prog, NQ_MAX_BOARD);
}

int main(int argc, char **argv) {
    int n = 16;
    int threads = 0;
    int depth = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            n = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            threads = atoi(argv[++i]);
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
    if (threads <= 0) {
        threads = omp_get_max_threads();
    }
    omp_set_num_threads(threads);
    if (depth <= 0) {
        depth = nq_choose_depth(n, threads, 64);
    }

    nq_task_list tasks;
    double tg0 = nq_now();
    if (nq_gen_tasks(n, depth, &tasks) != 0) {
        fprintf(stderr, "failed to generate tasks\n");
        return 1;
    }
    double tg1 = nq_now();

    uint32_t all = nq_all_mask(n);
    long long solutions = 0;
    const nq_task *data = tasks.data;
    long ntasks = (long)tasks.len;

    double t0 = nq_now();
    /* dynamic: подзадачи сильно различаются по размеру, балансируем на лету */
#pragma omp parallel for schedule(dynamic, 1) reduction(+ : solutions)
    for (long i = 0; i < ntasks; ++i) {
        nq_task task = data[i];
        solutions += nq_count(all, task.cols, task.d1, task.d2);
    }
    double t1 = nq_now();

    double solve_time = t1 - t0;
    double gen_time = tg1 - tg0;

    printf("threads=%d n=%d depth=%d tasks=%zu solutions=%lld time=%.6f s (gen %.6f s)\n",
           threads, n, depth, tasks.len, solutions, solve_time, gen_time);
    printf("RESULT n=%d solutions=%lld solve_time=%.6f workers=%d depth=%d tasks=%zu\n",
           n, solutions, solve_time, threads, depth, tasks.len);

    nq_task_list_free(&tasks);
    return 0;
}
