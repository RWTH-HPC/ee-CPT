#!/usr/bin/zsh

### Maximum runtime
#SBATCH --time=00:15:00
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4

### Name the job
#SBATCH --job-name=omp_test

### Declare the merged STDOUT/STDERR file
#SBATCH --output=output.%J.txt
#SBATCH --account=rwth1403

#SBATCH --hwctr=likwid

### Beginning of executable commands
module purge
module load iimpi likwid/5.4 hwloc

export LIKWID_ROOT=/cvmfs/software.hpc.rwth.de/Linux/RH8/x86_64/intel/sapphirerapids/software/likwid/5.4.0-GCCcore-11.3.0

make lib && \
make clean && \

$CC test/omp_test.cpp likwidHandler.cpp -fopenmp -I$LIKWID_ROOT/include -L$LIKWID_ROOT/lib -llikwid -I. -DLIKWID -g -o test/omp_test && \
LD_PRELOAD=/hpcwork/kr166361/ee-cpt/libEECPT.impi.so OMP_TOOL_LIBRARIES=/hpcwork/kr166361/ee-cpt/libEECPT.impi.so test/omp_test

#likwid-powermeter test/omp_test
