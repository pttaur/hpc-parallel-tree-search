#!/usr/bin/env bash
# Масштабирование C+MPI: меняем число процессов.
# Переменные окружения:
#   N, DEPTH, REPS, PROCS, OUT, BIN
#   LAUNCHER (mpirun | srun), NP_FLAG (-np | -n), MPI_EXTRA
set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
cd "$ROOT"
# shellcheck source=./common.sh
source "$HERE/common.sh"

BIN=${BIN:-bin/nqueens_mpi}
N=${N:-17}
DEPTH=${DEPTH:-4}
REPS=${REPS:-3}
PROCS=${PROCS:-"1 2 4 8 16 32 48 64 96 112"}
OUT=${OUT:-data/mpi.csv}
LAUNCHER=${LAUNCHER:-mpirun}
NP_FLAG=${NP_FLAG:--np}
MPI_EXTRA=${MPI_EXTRA:-}

[[ -x "$BIN" ]] || { echo "binary '$BIN' not found; run make first" >&2; exit 1; }
mkdir -p "$(dirname "$OUT")"
echo "impl,n,workers,rep,depth,tasks,solutions,time_sec" > "$OUT"

for p in $PROCS; do
    for r in $(seq 1 "$REPS"); do
        # shellcheck disable=SC2086
        line=$("$LAUNCHER" $NP_FLAG "$p" $MPI_EXTRA "$BIN" -n "$N" -d "$DEPTH" \
            | extract_result)
        tasks=$(csv_field "$line" tasks)
        sol=$(csv_field "$line" solutions)
        sec=$(csv_field "$line" solve_time)
        echo "mpi,$N,$p,$r,$DEPTH,$tasks,$sol,$sec" >> "$OUT"
        echo "mpi n=$N procs=$p rep=$r: $sec s, solutions=$sol"
    done
done
echo "wrote $OUT"
