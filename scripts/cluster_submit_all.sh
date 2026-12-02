#!/usr/bin/env bash
# Запуск всех четырёх серий на кластере (выполнять на login-узле из корня проекта).
module load compiler/gcc/11
module load mpi/openmpi/4.1.6/gcc/11
module load python/3.9
set -euo pipefail
cd "$(dirname "$0")/.."

mkdir -p logs data

make all
# Тесты можно запустить отдельно: python3 tests/test_correctness.py

sbatch scripts/slurm/pthreads.sbatch
sbatch scripts/slurm/openmp.sbatch
sbatch scripts/slurm/mpi.sbatch
sbatch scripts/slurm/python_mpi.sbatch

echo
echo "Задания отправлены. Проверка очереди: squeue -u $USER"
