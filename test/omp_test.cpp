#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <unistd.h>


int main() {
    printf("Starting omp_test.c\n");
    int num_threads = 4, num_iter = 1, sleep_time = 333333;
    double start_time, end_time;

    omp_set_num_threads(num_threads);
//    omp_set_nested(true);
    printf("omp_set_num_threads(%d)\n", num_threads);

    #pragma omp parallel private(start_time, end_time) num_threads(4)
    {
        for (int i = 0; i < num_iter; i++) {

            start_time = omp_get_wtime();
            int thread_id = omp_get_thread_num();
            #pragma omp barrier
            usleep(sleep_time * thread_id);
            end_time = omp_get_wtime();

        }
        // implicit barrier here
    }
    #pragma omp parallel private(start_time, end_time) num_threads(3)
    {
        for (int i = 0; i < num_iter; i++) {

            start_time = omp_get_wtime();
            int thread_id = omp_get_thread_num();
            usleep(sleep_time * thread_id);
            end_time = omp_get_wtime();
//
//            #pragma omp barrier
        }
//        // implicit barrier here
    }
    printf("End of the program\n");
    return 0;
}
