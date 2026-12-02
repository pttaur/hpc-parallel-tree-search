#!/bin/bash
#SBATCH --job-name=nq_py_mpi
#SBATCH --nodes=2
#SBATCH --ntasks=112
#SBATCH --ntasks-per-node=56
#SBATCH --time=02:00:00
#SBATCH --output=logs/python_mpi_%j.out
#SBATCH --error=logs/python_mpi_%j.err

module load compiler/gcc/11
module load mpi/openmpi/4.1.6/gcc/11
module load python/3.9

set -euo pipefail
cd "${SLURM_SUBMIT_DIR:-$(pwd)}"
mkdir -p logs data

HOSTFILE="$PWD/hostfile_${SLURM_JOB_ID}.txt"
scontrol show hostnames "$SLURM_JOB_NODELIST" | awk '{print $1" slots=56"}' > "$HOSTFILE"

LAUNCHER=${LAUNCHER:-mpirun} \
NP_FLAG=${NP_FLAG:--np} \
MPI_EXTRA=${MPI_EXTRA:-"--hostfile $HOSTFILE --map-by slot --bind-to none"} \
PYTHON=${PYTHON:-python3} \
N=${N:-15} \
DEPTH=${DEPTH:-4} \
REPS=${REPS:-3} \
PROCS=${PROCS:-"1 2 4 8 16 32 48 64 96 112"} \
OUT=${OUT:-data/python_mpi.csv} \
bash scripts/run_python_mpi_scaling.sh

rm -f "$HOSTFILE"
