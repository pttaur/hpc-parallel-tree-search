#!/bin/bash
#SBATCH --job-name=nq_pthreads
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=48
#SBATCH --time=01:00:00
#SBATCH --output=logs/pthreads_%j.out
#SBATCH --error=logs/pthreads_%j.err

module load compiler/gcc/11

set -euo pipefail
cd "${SLURM_SUBMIT_DIR:-$(pwd)}"
mkdir -p logs data

make all

N=${N:-17} \
DEPTH=${DEPTH:-4} \
REPS=${REPS:-3} \
THREADS=${THREADS:-"1 2 4 8 16 24 32 48"} \
OUT=${OUT:-data/pthreads.csv} \
bash scripts/run_pthreads_scaling.sh
