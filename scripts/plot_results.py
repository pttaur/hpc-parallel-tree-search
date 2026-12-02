#!/usr/bin/env python3
"""Построение графиков по CSV из data/.

Ожидаемые колонки: impl,n,workers,rep,depth,tasks,solutions,time_sec
Строит:
  - время от числа потоков/процессов;
  - ускорение S(p) = T(min_workers) / T(p);
  - эффективность E(p) = S(p) / p.

Запуск: python3 scripts/plot_results.py [--data data] [--out report/figures]
"""
from __future__ import annotations

import argparse
import csv
import glob
import os
import statistics
from collections import defaultdict

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402


def load_rows(data_dir: str) -> list[dict]:
    rows: list[dict] = []
    for path in sorted(glob.glob(os.path.join(data_dir, "*.csv"))):
        with open(path, newline="") as f:
            for rec in csv.DictReader(f):
                try:
                    rec["workers"] = int(rec["workers"])
                    rec["time_sec"] = float(rec["time_sec"])
                    rec["n"] = int(rec["n"])
                    rec["depth"] = int(rec["depth"])
                except (KeyError, ValueError):
                    continue
                rows.append(rec)
    return rows


def aggregate(rows: list[dict]) -> dict[str, dict[int, float]]:
    times: dict[str, dict[int, list[float]]] = defaultdict(lambda: defaultdict(list))
    for rec in rows:
        times[rec["impl"]][rec["workers"]].append(rec["time_sec"])
    return {
        impl: {w: statistics.median(v) for w, v in by_worker.items()}
        for impl, by_worker in times.items()
    }


def plot_metric(agg: dict[str, dict[int, float]], out: str, metric: str) -> None:
    plt.figure(figsize=(8, 5.5))
    for impl in sorted(agg):
        by_worker = agg[impl]
        if not by_worker:
            continue
        base_w = min(by_worker)
        base_t = by_worker[base_w]
        workers = sorted(by_worker)
        if metric == "time":
            ys = [by_worker[w] for w in workers]
        elif metric == "speedup":
            ys = [base_t / by_worker[w] for w in workers]
        else:  # efficiency
            ys = [base_t / by_worker[w] / w for w in workers]
        plt.plot(workers, ys, marker="o", label=impl)

    if metric in ("speedup", "efficiency"):
        max_w = max((max(v) for v in agg.values() if v), default=1)
        xs = [1, max_w]
        if metric == "speedup":
            plt.plot(xs, xs, linestyle="--", color="gray", label="ideal")
        else:
            plt.plot(xs, [1, 1], linestyle="--", color="gray", label="ideal")

    plt.xlabel("workers (threads / processes)")
    plt.ylabel({"time": "time, s", "speedup": "speedup S(p)",
                "efficiency": "efficiency E(p)"}[metric])
    plt.title("N-Queens parallel tree search: %s" % metric)
    plt.grid(True, which="both", alpha=0.3)
    if metric == "time":
        plt.yscale("log")
    plt.legend()
    plt.tight_layout()
    plt.savefig(out, dpi=150)
    plt.close()
    print("wrote", out)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--data", default="data")
    parser.add_argument("--out", default="report/figures")
    args = parser.parse_args()

    rows = load_rows(args.data)
    if not rows:
        print("no data found in", args.data)
        return 1

    agg = aggregate(rows)
    os.makedirs(args.out, exist_ok=True)
    plot_metric(agg, os.path.join(args.out, "time.png"), "time")
    plot_metric(agg, os.path.join(args.out, "speedup.png"), "speedup")
    plot_metric(agg, os.path.join(args.out, "efficiency.png"), "efficiency")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
