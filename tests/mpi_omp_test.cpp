#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <omp.h>
#include <mpi.h>

#define omp_control_tool_start 1
#define omp_control_tool_end 4

int main(int argc, char** argv) {
  int num_threads = 4;
  int num_iter = 1;
  int sleep_time = 333333;  // microseconds

  double start_time, end_time;

  // Initialize MPI
  MPI_Init(&argc, &argv);
  int world_rank, world_size;
  MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  MPI_Comm_size(MPI_COMM_WORLD, &world_size);

  if (world_rank == 0) {
    printf("Starting mpi_omp_test.c with %d MPI ranks\n", world_size);
  }

  // Set number of threads globally
  omp_set_num_threads(num_threads);
  if (world_rank == 0)
    printf("omp_set_num_threads(%d)\n", num_threads);

  // Parallel region 1
#pragma omp parallel private(start_time, end_time)
  {
    int thread_id = omp_get_thread_num();
    for (int i = 0; i < num_iter; i++) {
      start_time = omp_get_wtime();
      usleep(sleep_time * thread_id);
      end_time = omp_get_wtime();

#pragma omp barrier
      {
        printf("[Rank %d] Region 1: Thread %d slept %.3f seconds\n",
               world_rank, thread_id, end_time - start_time);
      }
    }
  }

  MPI_Pcontrol(1);
  omp_control_tool(omp_control_tool_start, 0, NULL);
  // Parallel region 2 (fewer threads)
#pragma omp parallel private(start_time, end_time) num_threads(3)
  {
    int thread_id = omp_get_thread_num();
    for (int i = 0; i < num_iter; i++) {
      start_time = omp_get_wtime();
      usleep(sleep_time * thread_id);
      end_time = omp_get_wtime();

#pragma omp barrier
      {
        printf("[Rank %d] Region 2: Thread %d slept %.3f seconds\n",
               world_rank, thread_id, end_time - start_time);
      }
    }
  }
  MPI_Pcontrol(0);
  omp_control_tool(omp_control_tool_end, 0, NULL);

  MPI_Barrier(MPI_COMM_WORLD);
  if (world_rank == 0) {
    printf("End of the program\n");
  }

  MPI_Finalize();
  return 0;
}
