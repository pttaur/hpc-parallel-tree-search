#!/usr/bin/env bash
# Масштабирование Python+MPI: меняем число процессов.
# Переменные окружения:
#   N, DEPTH, REPS, PROCS, OUT, PYTHON
#   LAUNCHER (mpirun | srun), NP_FLAG (-np | -n), MPI_EXTRA
set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
cd "$ROOT"
# shellcheck source=./common.sh
source "$HERE/common.sh"

PYTHON=${PYTHON:-python3}
SCRIPT=${SCRIPT:-src/nqueens_mpi.py}
N=${N:-15}
DEPTH=${DEPTH:-4}
REPS=${REPS:-3}
PROCS=${PROCS:-"1 2 4 8 16 32 48 64 96 112"}
OUT=${OUT:-data/python_mpi.csv}
LAUNCHER=${LAUNCHER:-mpirun}
NP_FLAG=${NP_FLAG:--np}
MPI_EXTRA=${MPI_EXTRA:-}

mkdir -p "$(dirname "$OUT")"
echo "impl,n,workers,rep,depth,tasks,solutions,time_sec" > "$OUT"

for p in $PROCS; do
    for r in $(seq 1 "$REPS"); do
        # shellcheck disable=SC2086
        line=$("$LAUNCHER" $NP_FLAG "$p" $MPI_EXTRA "$PYTHON" "$SCRIPT" \
            -n "$N" -d "$DEPTH" | extract_result)
        tasks=$(csv_field "$line" tasks)
        sol=$(csv_field "$line" solutions)
        sec=$(csv_field "$line" solve_time)
        echo "python_mpi,$N,$p,$r,$DEPTH,$tasks,$sol,$sec" >> "$OUT"
        echo "python_mpi n=$N procs=$p rep=$r: $sec s, solutions=$sol"
    done
done
echo "wrote $OUT"
