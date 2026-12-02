#!/usr/bin/env bash
# Собрать результаты после завершения заданий (на login-узле из корня проекта).
set -euo pipefail
cd "$(dirname "$0")/.."

ARCHIVE="cluster_results_$(date +%Y%m%d_%H%M%S).tar.gz"
tar czf "$ARCHIVE" data logs
echo "Создан архив: $(pwd)/$ARCHIVE"
echo
echo "CSV лежат в data/:"
ls -l data/*.csv 2>/dev/null || echo "  (пока нет CSV — задания ещё не завершились)"
echo
echo "Графики удобнее строить локально (на кластере matplotlib сломан):"
echo "  python3 scripts/plot_results.py --data data --out report/figures"
