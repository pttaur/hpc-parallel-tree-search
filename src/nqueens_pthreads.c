#define _GNU_SOURCE
#include "nqueens.h"

#include <pthread.h>
#include <stdatomic.h>
#include <unistd.h>

typedef struct {
    const nq_task *tasks;
    long ntasks;
    _Atomic long next;
    uint32_t all;
    long long *partial;
} nq_ctx;

typedef struct {
    nq_ctx *ctx;
    int tid;
} nq_worker_arg;

/*
 * Динамическая балансировка: потоки атомарно "выдёргивают" следующий номер
 * подзадачи из общего счётчика. Каждый поток копит локальную сумму, чтобы
 * не сериализоваться на общей переменной.
 */
static void *nq_worker(void *arg) {
    nq_worker_arg *wa = (nq_worker_arg *)arg;
    nq_ctx *ctx = wa->ctx;
    long long total = 0;

    for (;;) {
        long idx = atomic_fetch_add_explicit(&ctx->next, 1, memory_order_relaxed);
        if (idx >= ctx->ntasks) {
            break;
        }
        nq_task task = ctx->tasks[idx];
        total += nq_count(ctx->all, task.cols, task.d1, task.d2);
    }

    ctx->partial[wa->tid] = total;
    return NULL;
}

static void usage(const char *prog) {
    fprintf(stderr,
            "Usage: %s [-n N] [-t THREADS] [-d DEPTH]\n"
            "  -n N        board size, 1..%d (default 16)\n"
            "  -t THREADS  number of threads (default: online CPUs)\n"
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
        long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
        threads = (ncpu > 0) ? (int)ncpu : 1;
    }
    if (threads > 4096) {
        threads = 4096;
    }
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

    long long *partial = (long long *)calloc((size_t)threads, sizeof(long long));
    pthread_t *tids = (pthread_t *)malloc((size_t)threads * sizeof(pthread_t));
    nq_worker_arg *args = (nq_worker_arg *)malloc((size_t)threads * sizeof(nq_worker_arg));
    if (!partial || !tids || !args) {
        fprintf(stderr, "out of memory\n");
        free(partial);
        free(tids);
        free(args);
        nq_task_list_free(&tasks);
        return 1;
    }

    nq_ctx ctx;
    ctx.tasks = tasks.data;
    ctx.ntasks = (long)tasks.len;
    ctx.all = nq_all_mask(n);
    ctx.partial = partial;
    atomic_init(&ctx.next, 0);

    double t0 = nq_now();
    int created = 0;
    for (int i = 0; i < threads; ++i) {
        args[i].ctx = &ctx;
        args[i].tid = i;
        int rc = pthread_create(&tids[i], NULL, nq_worker, &args[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed for thread %d (rc=%d)\n", i, rc);
            break;
        }
        ++created;
    }
    for (int i = 0; i < created; ++i) {
        pthread_join(tids[i], NULL);
    }
    double t1 = nq_now();

    long long solutions = 0;
    for (int i = 0; i < created; ++i) {
        solutions += partial[i];
    }

    double solve_time = t1 - t0;
    double gen_time = tg1 - tg0;

    printf("threads=%d n=%d depth=%d tasks=%zu solutions=%lld time=%.6f s (gen %.6f s)\n",
           created, n, depth, tasks.len, solutions, solve_time, gen_time);
    printf("RESULT n=%d solutions=%lld solve_time=%.6f workers=%d depth=%d tasks=%zu\n",
           n, solutions, solve_time, created, depth, tasks.len);

    free(partial);
    free(tids);
    free(args);
    nq_task_list_free(&tasks);
    return (created == threads) ? 0 : 1;
}
