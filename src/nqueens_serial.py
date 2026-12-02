#!/usr/bin/env python3
"""Последовательный эталон для задачи N ферзей (обход дерева с возвратом).

Этот файл также используется как библиотека тестами и MPI-реализацией:
    from nqueens_serial import make_counter, gen_tasks, count_tasks, choose_depth
"""
from __future__ import annotations

import argparse
import sys
import time

sys.setrecursionlimit(1_000_000)

MAX_BOARD = 30


def make_counter(n: int):
    """Вернуть функцию count(cols, d1, d2) -> число решений в поддереве."""
    all_mask = (1 << n) - 1

    def count(cols: int, d1: int, d2: int) -> int:
        if cols == all_mask:
            return 1
        avail = all_mask & ~(cols | d1 | d2)
        total = 0
        while avail:
            bit = avail & -avail
            avail ^= bit
            total += count(cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1)
        return total

    return count


def count_solutions(n: int) -> int:
    return make_counter(n)(0, 0, 0)


def gen_tasks(n: int, depth: int) -> list[tuple[int, int, int]]:
    """Все частичные расстановки после `depth` строк (фронт дерева)."""
    if depth < 0:
        depth = 0
    if depth > n:
        depth = n
    all_mask = (1 << n) - 1
    tasks: list[tuple[int, int, int]] = []
    append = tasks.append

    def rec(d: int, cols: int, d1: int, d2: int) -> None:
        if d == 0:
            append((cols, d1, d2))
            return
        avail = all_mask & ~(cols | d1 | d2)
        while avail:
            bit = avail & -avail
            avail ^= bit
            rec(d - 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1)

    rec(depth, 0, 0, 0)
    return tasks


def _count_tasks_rec(n: int, all_mask: int, depth: int,
                     cols: int, d1: int, d2: int) -> int:
    if depth == 0:
        return 1
    total = 0
    avail = all_mask & ~(cols | d1 | d2)
    while avail:
        bit = avail & -avail
        avail ^= bit
        total += _count_tasks_rec(n, all_mask, depth - 1,
                                  cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1)
    return total


def count_tasks(n: int, depth: int) -> int:
    if depth <= 0:
        return 1
    if depth > n:
        depth = n
    return _count_tasks_rec(n, (1 << n) - 1, depth, 0, 0, 0)


def choose_depth(n: int, workers: int, target_per_worker: int = 64) -> int:
    if workers < 1:
        workers = 1
    target = workers * target_per_worker
    for depth in range(1, n):
        if count_tasks(n, depth) >= target:
            return depth
    return n


def main() -> int:
    parser = argparse.ArgumentParser(description="Serial N-Queens tree search")
    parser.add_argument("-n", "--n", type=int, default=12,
                        help="board size (1..%d)" % MAX_BOARD)
    parser.add_argument("-d", "--depth", type=int, default=0,
                        help="split depth (0: whole tree, no split)")
    args = parser.parse_args()

    if not (1 <= args.n <= MAX_BOARD):
        parser.error("n must be in 1..%d" % MAX_BOARD)

    t0 = time.perf_counter()
    if args.depth > 0:
        counter = make_counter(args.n)
        solutions = 0
        for cols, d1, d2 in gen_tasks(args.n, args.depth):
            solutions += counter(cols, d1, d2)
        depth = min(args.depth, args.n)
    else:
        solutions = count_solutions(args.n)
        depth = args.n
    t1 = time.perf_counter()

    solve_time = t1 - t0
    print("n=%d solutions=%d time=%.6f s" % (args.n, solutions, solve_time))
    print("RESULT n=%d solutions=%d solve_time=%.6f workers=1 depth=%d tasks=%d"
          % (args.n, solutions, solve_time, depth,
             count_tasks(args.n, depth) if depth < args.n else 1))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
