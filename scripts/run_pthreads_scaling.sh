#!/usr/bin/env bash
# Масштабирование pthreads: меняем число потоков.
# Переменные окружения: N, DEPTH, REPS, THREADS, OUT, BIN
set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
cd "$ROOT"
# shellcheck source=./common.sh
source "$HERE/common.sh"

BIN=${BIN:-bin/nqueens_pthreads}
N=${N:-17}
DEPTH=${DEPTH:-4}
REPS=${REPS:-3}
THREADS=${THREADS:-"1 2 4 8 16 24 32 48"}
OUT=${OUT:-data/pthreads.csv}

[[ -x "$BIN" ]] || { echo "binary '$BIN' not found; run make first" >&2; exit 1; }
mkdir -p "$(dirname "$OUT")"
echo "impl,n,workers,rep,depth,tasks,solutions,time_sec" > "$OUT"

for t in $THREADS; do
    for r in $(seq 1 "$REPS"); do
        line=$("$BIN" -n "$N" -t "$t" -d "$DEPTH" | extract_result)
        tasks=$(csv_field "$line" tasks)
        sol=$(csv_field "$line" solutions)
        sec=$(csv_field "$line" solve_time)
        echo "pthreads,$N,$t,$r,$DEPTH,$tasks,$sol,$sec" >> "$OUT"
        echo "pthreads n=$N t=$t rep=$r: $sec s, solutions=$sol"
    done
done
echo "wrote $OUT"
