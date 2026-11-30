/* HOW TO RUN
   Compile: mpicc -O2 -o 2A_array_sum 2A_array_sum.c
   Run:     mpirun -np 1 ./2A_array_sum   (then also -np 2 and -np 4)
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000000

/* Program 2A: parallel array sum using MPI_Scatter + MPI_Reduce */
int main(int argc, char **argv) {
    int rank, p;
    long long local_sum = 0, global_sum = 0;
    int *arr = NULL;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (N % p != 0) {                        /* Scatter needs equal chunks */
        if (rank == 0) fprintf(stderr, "Error: N must be divisible by p\n");
        MPI_Finalize();
        return 1;
    }
    int chunk = N / p;
    int *local = malloc(chunk * sizeof(int));

    if (rank == 0) {                         /* only root builds the full array */
        arr = malloc(N * sizeof(int));
        for (int i = 0; i < N; i++) arr[i] = i + 1;
    }

    MPI_Barrier(MPI_COMM_WORLD);             /* start all processes together */
    double t0 = MPI_Wtime();

    /* give every process an equal chunk */
    MPI_Scatter(arr, chunk, MPI_INT, local, chunk, MPI_INT, 0, MPI_COMM_WORLD);

    for (int i = 0; i < chunk; i++) local_sum += local[i];   /* local sum */

    /* add all local sums at root */
    MPI_Reduce(&local_sum, &global_sum, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD);

    double t1 = MPI_Wtime();

    if (rank == 0) {
        long long expected = (long long)N * (N + 1) / 2;
        printf("p = %d  sum = %lld  expected = %lld  %s\n", p, global_sum, expected,
               global_sum == expected ? "PASS" : "FAIL");
        printf("Elapsed time: %.6f s\n", t1 - t0);
        free(arr);
    }

    free(local);
    MPI_Finalize();
    return 0;
}
