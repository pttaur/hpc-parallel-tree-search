#!/usr/bin/env python3
"""N ферзей: параллельный поиск по дереву, Python + MPI (mpi4py).

Распределение статическое циклическое: процесс rank обходит подзадачи
rank, rank+size, rank+2*size, ...; результаты суммируются через MPI_Reduce.
"""
from __future__ import annotations

import argparse
import sys
import time

from mpi4py import MPI

from nqueens_serial import choose_depth, gen_tasks, make_counter, MAX_BOARD


def main() -> int:
    parser = argparse.ArgumentParser(description="Python MPI N-Queens tree search")
    parser.add_argument("-n", "--n", type=int, default=14,
                        help="board size (1..%d)" % MAX_BOARD)
    parser.add_argument("-d", "--depth", type=int, default=0,
                        help="split depth (0: auto by process count)")
    args = parser.parse_args()

    comm = MPI.COMM_WORLD
    rank = comm.Get_rank()
    size = comm.Get_size()

    if not (1 <= args.n <= MAX_BOARD):
        if rank == 0:
            parser.error("n must be in 1..%d" % MAX_BOARD)
        comm.Abort(2)

    n = args.n
    depth = args.depth if args.depth > 0 else choose_depth(n, size, 64)
    if depth > n:
        depth = n

    tasks = gen_tasks(n, depth)
    counter = make_counter(n)

    comm.Barrier()
    t0 = MPI.Wtime()

    local = 0
    for i in range(rank, len(tasks), size):
        cols, d1, d2 = tasks[i]
        local += counter(cols, d1, d2)

    total = comm.reduce(local, op=MPI.SUM, root=0)
    t1 = MPI.Wtime()

    if rank == 0:
        solve_time = t1 - t0
        print("processes=%d n=%d depth=%d tasks=%d solutions=%d time=%.6f s"
              % (size, n, depth, len(tasks), total, solve_time))
        print("RESULT n=%d solutions=%d solve_time=%.6f workers=%d depth=%d tasks=%d"
              % (n, total, solve_time, size, depth, len(tasks)))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
