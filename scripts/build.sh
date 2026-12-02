#!/usr/bin/env bash
# Сборка всех C-реализаций.
#
# На кластере перед сборкой загрузите модули, например:
#   module load gcc
#   module load openmpi        # или: module load intel intel-mpi
# Точные имена модулей смотрите командой `module avail`.
set -euo pipefail

HERE=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT=$(cd "$HERE/.." && pwd)
cd "$ROOT"

make all
echo "built binaries:"
ls -l "$ROOT/bin"
