/*
 * nqueens.h - общее ядро для параллельного поиска по дереву (задача N ферзей).
 *
 * Дерево поиска: неявное дерево перебора расстановок ферзей по строкам.
 * Узел дерева - частичная расстановка, кодируется тремя битовыми масками:
 *   cols  - занятые столбцы;
 *   d1    - занятые диагонали "\" (со сдвигом влево на каждом уровне);
 *   d2    - занятые диагонали "/" (со сдвигом вправо на каждом уровне).
 * Лист, в котором cols == all_mask, соответствует одному решению.
 *
 * Задача распараллеливается по "фронту" дерева: на глубине depth
 * генерируется список независимых поддеревьев (nq_task), каждое из которых
 * можно обходить независимо.
 */
#ifndef NQUEENS_H
#define NQUEENS_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NQ_MAX_BOARD 30

typedef struct {
    uint32_t cols;
    uint32_t d1;
    uint32_t d2;
} nq_task;

typedef struct {
    nq_task *data;
    size_t len;
    size_t cap;
} nq_task_list;

static inline double nq_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static inline uint32_t nq_all_mask(int n) {
    return (n >= 32) ? UINT32_MAX : (uint32_t)((1u << n) - 1u);
}

/* Число решений в поддереве, заданном частичной расстановкой. */
static inline long long nq_count(uint32_t all, uint32_t cols, uint32_t d1, uint32_t d2) {
    if (cols == all) {
        return 1;
    }
    uint32_t avail = all & ~(cols | d1 | d2);
    long long total = 0;
    while (avail) {
        uint32_t bit = avail & (~avail + 1u); /* младший установленный бит */
        avail ^= bit;
        total += nq_count(all, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

static inline int nq_task_list_push(nq_task_list *list, nq_task task) {
    if (list->len == list->cap) {
        size_t new_cap = list->cap ? list->cap * 2u : 256u;
        nq_task *new_data = (nq_task *)realloc(list->data, new_cap * sizeof(nq_task));
        if (!new_data) {
            return -1;
        }
        list->data = new_data;
        list->cap = new_cap;
    }
    list->data[list->len++] = task;
    return 0;
}

static inline int nq_gen_rec(nq_task_list *list, uint32_t all, int depth,
                             uint32_t cols, uint32_t d1, uint32_t d2) {
    if (depth == 0) {
        nq_task task = {cols, d1, d2};
        return nq_task_list_push(list, task);
    }
    uint32_t avail = all & ~(cols | d1 | d2);
    while (avail) {
        uint32_t bit = avail & (~avail + 1u);
        avail ^= bit;
        if (nq_gen_rec(list, all, depth - 1, cols | bit,
                       (d1 | bit) << 1, (d2 | bit) >> 1) != 0) {
            return -1;
        }
    }
    return 0;
}

/* Сгенерировать все подзадачи на глубине depth. */
static inline int nq_gen_tasks(int n, int depth, nq_task_list *list) {
    list->data = NULL;
    list->len = 0;
    list->cap = 0;
    if (depth < 0) {
        depth = 0;
    }
    if (depth > n) {
        depth = n;
    }
    return nq_gen_rec(list, nq_all_mask(n), depth, 0, 0, 0);
}

static inline void nq_task_list_free(nq_task_list *list) {
    free(list->data);
    list->data = NULL;
    list->len = 0;
    list->cap = 0;
}

/* Подсчёт количества подзадач на глубине (без материализации списка). */
static inline long long nq_count_tasks_rec(uint32_t all, int depth,
                                           uint32_t cols, uint32_t d1, uint32_t d2) {
    if (depth == 0) {
        return 1;
    }
    long long total = 0;
    uint32_t avail = all & ~(cols | d1 | d2);
    while (avail) {
        uint32_t bit = avail & (~avail + 1u);
        avail ^= bit;
        total += nq_count_tasks_rec(all, depth - 1, cols | bit,
                                    (d1 | bit) << 1, (d2 | bit) >> 1);
    }
    return total;
}

static inline long long nq_count_tasks(int n, int depth) {
    if (depth <= 0) {
        return 1;
    }
    if (depth > n) {
        depth = n;
    }
    return nq_count_tasks_rec(nq_all_mask(n), depth, 0, 0, 0);
}

/*
 * Автоматический выбор глубины разреза: наименьшая глубина, на которой
 * число подзадач не меньше workers * target_per_worker.
 */
static inline int nq_choose_depth(int n, int workers, int target_per_worker) {
    if (workers < 1) {
        workers = 1;
    }
    long long target = (long long)workers * (long long)target_per_worker;
    for (int depth = 1; depth < n; ++depth) {
        if (nq_count_tasks(n, depth) >= target) {
            return depth;
        }
    }
    return n;
}

#endif /* NQUEENS_H */
