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
module load iimpi/2022a likwid/5.4 hwloc

export LIKWID_ROOT=/cvmfs/software.hpc.rwth.de/Linux/RH8/x86_64/intel/sapphirerapids/software/likwid/5.4.0-GCCcore-11.3.0

cd ..
make lib && \
make clean

cd test
$CC omp_test.cpp -fopenmp -I$LIKWID_ROOT/include -L$LIKWID_ROOT/lib -llikwid -I.. -DLIKWID -g -o omp_test && \
LD_PRELOAD=../libEECPT.impi.so OMP_TOOL_LIBRARIES=../libEECPT.impi.so ./omp_test

$MPICXX mpi_omp_test.cpp -fopenmp -I$LIKWID_ROOT/include -L$LIKWID_ROOT/lib -llikwid -I.. -DLIKWID -g -o mpi_omp_test && \
$MPIEXEC -n 4 env LD_PRELOAD=../libEECPT.impi.so env OMP_TOOL_LIBRARIES=../libEECPT.impi.so ./mpi_omp_test

#likwid-powermeter test/omp_test
