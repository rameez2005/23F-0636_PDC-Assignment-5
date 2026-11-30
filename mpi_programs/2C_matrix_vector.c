/* HOW TO RUN
   Compile: mpicc -O2 -o 2C_matrix_vector 2C_matrix_vector.c
   Run:     mpirun -np 2 ./2C_matrix_vector   (then also -np 4)
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define M 8

/* Program 2C: y = A.x using MPI_Bcast, MPI_Scatter, MPI_Gather */
int main(int argc, char **argv) {
    int rank, p;
    int A[M * M], x[M], y[M], y_serial[M];

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (M % p != 0) {                        /* rows must split equally */
        if (rank == 0) fprintf(stderr, "Error: M must be divisible by p\n");
        MPI_Finalize();
        return 1;
    }
    int rows = M / p;
    int local_A[M * M];                      /* big enough for rows*M */
    int local_y[M];

    if (rank == 0) {                         /* root initialises A and x */
        for (int i = 0; i < M; i++) {
            x[i] = i + 1;
            for (int j = 0; j < M; j++) A[i * M + j] = i + j;
        }
    }

    MPI_Bcast(x, M, MPI_INT, 0, MPI_COMM_WORLD);                       /* everyone gets x */
    MPI_Scatter(A, rows * M, MPI_INT, local_A, rows * M, MPI_INT, 0, MPI_COMM_WORLD); /* rows of A */

    for (int i = 0; i < rows; i++) {         /* multiply my rows by x */
        local_y[i] = 0;
        for (int j = 0; j < M; j++) local_y[i] += local_A[i * M + j] * x[j];
    }

    MPI_Gather(local_y, rows, MPI_INT, y, rows, MPI_INT, 0, MPI_COMM_WORLD);  /* collect y */

    if (rank == 0) {
        int ok = 1;
        printf("p = %d, y =", p);
        for (int i = 0; i < M; i++) {
            y_serial[i] = 0;                 /* serial check */
            for (int j = 0; j < M; j++) y_serial[i] += A[i * M + j] * x[j];
            printf(" %d", y[i]);
            if (y[i] != y_serial[i]) ok = 0;
        }
        printf("\nSerial check: %s\n", ok ? "MATCH" : "MISMATCH");
    }

    MPI_Finalize();
    return 0;
}
