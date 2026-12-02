#!/bin/bash
#SBATCH --job-name=nq_mpi
#SBATCH --nodes=2
#SBATCH --ntasks=112
#SBATCH --ntasks-per-node=56
#SBATCH --time=01:00:00
#SBATCH --output=logs/mpi_%j.out
#SBATCH --error=logs/mpi_%j.err

module load compiler/gcc/11
module load mpi/openmpi/4.1.6/gcc/11

set -euo pipefail
cd "${SLURM_SUBMIT_DIR:-$(pwd)}"
mkdir -p logs data

HOSTFILE="$PWD/hostfile_${SLURM_JOB_ID}.txt"
scontrol show hostnames "$SLURM_JOB_NODELIST" | awk '{print $1" slots=56"}' > "$HOSTFILE"

make all

LAUNCHER=${LAUNCHER:-mpirun} \
NP_FLAG=${NP_FLAG:--np} \
MPI_EXTRA=${MPI_EXTRA:-"--hostfile $HOSTFILE --map-by slot --bind-to none"} \
N=${N:-17} \
DEPTH=${DEPTH:-4} \
REPS=${REPS:-3} \
PROCS=${PROCS:-"1 2 4 8 16 32 48 64 96 112"} \
OUT=${OUT:-data/mpi.csv} \
bash scripts/run_mpi_scaling.sh

rm -f "$HOSTFILE"
