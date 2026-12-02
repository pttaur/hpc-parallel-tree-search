#define _GNU_SOURCE
#include <mpi.h>

#include "nqueens.h"

static void usage(const char *prog) {
    if (prog != NULL) {
        fprintf(stderr,
                "Usage: mpirun -np P %s [-n N] [-d DEPTH]\n"
                "  -n N      board size, 1..%d (default 16)\n"
                "  -d DEPTH  split depth (default: auto by process count)\n",
                prog, NQ_MAX_BOARD);
    }
}

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank = 0;
    int size = 1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int n = 16;
    int depth = 0;
    int bad_args = 0;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            n = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-d") == 0 && i + 1 < argc) {
            depth = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            if (rank == 0) {
                usage(argv[0]);
            }
            MPI_Finalize();
            return 0;
        } else {
            bad_args = 1;
        }
    }

    if (n < 1 || n > NQ_MAX_BOARD || bad_args) {
        if (rank == 0) {
            usage(argv[0]);
        }
        MPI_Finalize();
        return 2;
    }

    if (depth <= 0) {
        depth = nq_choose_depth(n, size, 64);
    }

    /*
     * Каждый процесс детерминированно строит один и тот же список подзадач.
     * Это дешевле широковещательной рассылки и не влияет на замер времени
     * поиска (генерация выполняется до старта таймера).
     */
    nq_task_list tasks;
    if (nq_gen_tasks(n, depth, &tasks) != 0) {
        if (rank == 0) {
            fprintf(stderr, "failed to generate tasks\n");
        }
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    uint32_t all = nq_all_mask(n);
    long long local = 0;

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    /* Циклическое (round-robin) распределение подзадач между процессами. */
    for (long i = rank; i < (long)tasks.len; i += size) {
        nq_task task = tasks.data[i];
        local += nq_count(all, task.cols, task.d1, task.d2);
    }

    long long solutions = 0;
    MPI_Reduce(&local, &solutions, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    double t1 = MPI_Wtime();

    if (rank == 0) {
        double solve_time = t1 - t0;
        printf("processes=%d n=%d depth=%d tasks=%zu solutions=%lld time=%.6f s\n",
               size, n, depth, tasks.len, solutions, solve_time);
        printf("RESULT n=%d solutions=%lld solve_time=%.6f workers=%d depth=%d tasks=%zu\n",
               n, solutions, solve_time, size, depth, tasks.len);
    }

    nq_task_list_free(&tasks);
    MPI_Finalize();
    return 0;
}
