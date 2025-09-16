#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <iostream>
#include <mpi.h>
#include <omp.h>
#include <math.h>

#define ARRAY_SIZE 1000000
#define NUM_ITER 100

// Dummy compute-intensive function
double compute_heavy(int id, int iter) {
  double sum = 0.0;
  for (int i = 0; i < ARRAY_SIZE; i++) {
    sum += sin(i + id + iter) * cos(i + id);
  }
  return sum;
}

int main(int argc, char** argv) {
  MPI_Init(&argc, &argv);
  double start_time = MPI_Wtime();

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  int num_threads = 4;
  omp_set_num_threads(num_threads);

  if (rank == 0)
    printf("MPI ranks: %d, OpenMP threads per rank: %d\n", size, num_threads);


  // Buffer for communication
  double* sendbuf = (double*)malloc(sizeof(double) * size);
  double* recvbuf = (double*)malloc(sizeof(double) * size);
  double local_result = 0.0;

  for (int iter = 0; iter < NUM_ITER; iter++) {
    double t0 = MPI_Wtime();

    // Parallel compute region
#pragma omp parallel
    {
      int tid = omp_get_thread_num();
      double local = compute_heavy(rank * 100 + tid, iter);
#pragma omp atomic
      local_result += local;
    }

    double t1 = MPI_Wtime();

    // Fill send buffer with dummy data
    for (int i = 0; i < size; i++) {
      sendbuf[i] = local_result + i + iter;
    }

    // Add artificial communication pressure
    MPI_Alltoall(sendbuf, 1, MPI_DOUBLE, recvbuf, 1, MPI_DOUBLE, MPI_COMM_WORLD);

    // Artificial delay to simulate synchronization overhead
    MPI_Barrier(MPI_COMM_WORLD);

    double t2 = MPI_Wtime();

    if (rank == 0 && iter % 10 == 0) {
      printf("[Iter %d] Compute time: %.3f s, Comm+Sync time: %.3f s\n", iter, t1 - t0, t2 - t1);
    }
  }

  // --- Add 20-minute sleep ---
//  if (rank == 0) {
//    printf("Sleeping 4 minutes to simulate long-running program...\n");
//  }
//  sleep(4 * 60);  // 4 minutes

  free(sendbuf);
  free(recvbuf);

  MPI_Barrier(MPI_COMM_WORLD);

  double end_time = MPI_Wtime();
  if (rank == 0) {
    printf("Total runtime: %.3f seconds\n", end_time - start_time);
  }

  MPI_Finalize();
  return 0;
}