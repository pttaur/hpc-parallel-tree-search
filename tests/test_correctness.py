#!/usr/bin/env python3
"""Проверка корректности всех реализаций задачи N ферзей.

Запуск:
    python3 tests/test_correctness.py            # быстрые тесты
    FAST_TESTS=0 python3 tests/test_correctness.py  # добавить n=14 для Python

Тесты:
  1) последовательный Python сверяется с известными числами решений;
  2) сумма по сгенерированным подзадачам равна полному числу решений
     (проверяет корректность декомпозиции дерева);
  3) собранные C-бинарники (если есть) сверяются с эталоном;
  4) MPI-реализации запускаются, если доступны mpirun/mpi4py.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "src"
BIN = ROOT / "bin"
sys.path.insert(0, str(SRC))

import nqueens_serial as nq  # noqa: E402


def load_known() -> dict[int, int]:
    known: dict[int, int] = {}
    for line in (ROOT / "tests" / "known_solutions.txt").read_text().splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        n, sol = line.split()
        known[int(n)] = int(sol)
    return known


KNOWN = load_known()
RESULT_RE = re.compile(r"^RESULT\b")


def parse_result(stdout: str) -> dict[str, str] | None:
    for line in stdout.splitlines():
        if RESULT_RE.match(line):
            out: dict[str, str] = {}
            for token in line.split()[1:]:
                if "=" in token:
                    key, value = token.split("=", 1)
                    out[key] = value
            return out
    return None


def run_cmd(cmd: list[str], timeout: int = 600) -> subprocess.CompletedProcess:
    return subprocess.run(
        cmd, cwd=ROOT, capture_output=True, text=True, timeout=timeout
    )


class Checker:
    def __init__(self) -> None:
        self.passed = 0
        self.failed = 0
        self.skipped = 0

    def check(self, name: str, ok: bool, detail: str = "") -> None:
        if ok:
            self.passed += 1
            print("PASS  %s" % name)
        else:
            self.failed += 1
            print("FAIL  %s%s" % (name, (": " + detail) if detail else ""))

    def skip(self, name: str, reason: str) -> None:
        self.skipped += 1
        print("SKIP  %s (%s)" % (name, reason))

    def summary(self) -> int:
        print("\n%d passed, %d failed, %d skipped" % (self.passed, self.failed, self.skipped))
        return 0 if self.failed == 0 else 1


def test_python_serial(c: Checker) -> None:
    fast = os.environ.get("FAST_TESTS", "1") != "0"
    ns = list(range(4, 13))
    if not fast:
        ns.append(13)
    for n in ns:
        got = nq.count_solutions(n)
        c.check("python serial n=%d" % n, got == KNOWN[n],
                "got %d, expected %d" % (got, KNOWN[n]))


def test_decomposition(c: Checker) -> None:
    for n in range(4, 13):
        counter = nq.make_counter(n)
        for depth in range(1, min(4, n) + 1):
            tasks = nq.gen_tasks(n, depth)
            got = sum(counter(*task) for task in tasks)
            c.check("decomposition n=%d depth=%d (%d tasks)" % (n, depth, len(tasks)),
                    got == KNOWN[n], "got %d, expected %d" % (got, KNOWN[n]))


def check_binary(c: Checker, name: str, cmd: list[str], n: int,
                 timeout: int = 600) -> None:
    try:
        proc = run_cmd(cmd, timeout=timeout)
    except subprocess.TimeoutExpired:
        c.check(name, False, "timeout after %ds" % timeout)
        return
    if proc.returncode != 0:
        c.check(name, False, "exit code %d, stderr: %s"
                % (proc.returncode, proc.stderr.strip()[:300]))
        return
    res = parse_result(proc.stdout)
    if res is None:
        c.check(name, False, "no RESULT line in stdout")
        return
    got = int(res.get("solutions", "-1"))
    c.check(name, got == KNOWN[n], "got %d, expected %d" % (got, KNOWN[n]))


def test_c_binaries(c: Checker) -> None:
    serial = BIN / "nqueens_serial"
    pthreads = BIN / "nqueens_pthreads"
    openmp = BIN / "nqueens_openmp"
    mpi_bin = BIN / "nqueens_mpi"

    if serial.exists():
        for n in (4, 8, 10, 12):
            check_binary(c, "C serial n=%d" % n, [str(serial), "-n", str(n)], n)
    else:
        c.skip("C serial", "bin/nqueens_serial not built")

    for label, path in (("pthreads", pthreads), ("openmp", openmp)):
        if path.exists():
            check_binary(c, "C %s n=10 t=4" % label,
                         [str(path), "-n", "10", "-t", "4", "-d", "2"], 10)
            check_binary(c, "C %s n=12 t=4" % label,
                         [str(path), "-n", "12", "-t", "4", "-d", "3"], 12)
        else:
            c.skip("C %s" % label, "bin/nqueens_%s not built" % label)

    launcher = shutil.which("mpirun") or shutil.which("mpiexec")
    if mpi_bin.exists() and launcher:
        extra = os.environ.get("MPIRUN_EXTRA", "").split()
        for np_ in (1, 2, 4):
            check_binary(c, "C MPI n=12 np=%d" % np_,
                         [launcher, *extra, "-np", str(np_), str(mpi_bin),
                          "-n", "12", "-d", "3"], 12)
    elif not mpi_bin.exists():
        c.skip("C MPI", "bin/nqueens_mpi not built")
    else:
        c.skip("C MPI", "mpirun/mpiexec not found")


def test_python_mpi(c: Checker) -> None:
    launcher = shutil.which("mpirun") or shutil.which("mpiexec")
    try:
        import mpi4py  # noqa: F401
        has_mpi4py = True
    except Exception:
        has_mpi4py = False

    if not (launcher and has_mpi4py):
        c.skip("Python MPI", "mpi4py or mpirun not available")
        return

    extra = os.environ.get("MPIRUN_EXTRA", "").split()
    for np_ in (1, 2, 4):
        check_binary(c, "Python MPI n=8 np=%d" % np_,
                     [launcher, *extra, "-np", str(np_), sys.executable,
                      str(SRC / "nqueens_mpi.py"), "-n", "8", "-d", "2"], 8)


def main() -> int:
    c = Checker()
    test_python_serial(c)
    test_decomposition(c)
    test_c_binaries(c)
    test_python_mpi(c)
    return c.summary()


if __name__ == "__main__":
    raise SystemExit(main())
