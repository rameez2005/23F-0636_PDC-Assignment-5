/* HOW TO RUN
   Compile: mpicc -O2 -o 1C_all_to_all 1C_all_to_all.c
   Run:     mpirun -np 3 ./1C_all_to_all
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/* Program 1C: all-to-all exchange using only MPI_Send / MPI_Recv. */
int main(int argc, char **argv) {
    int rank, p;
    MPI_Status status;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    int *local_data = malloc(p * sizeof(int));
    int *recv_buf   = malloc(p * sizeof(int));
    if (!local_data || !recv_buf) {          /* error handling */
        fprintf(stderr, "P%d: malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    for (int i = 0; i < p; i++) local_data[i] = rank * 10 + i;
    recv_buf[rank] = local_data[rank];       /* my own element needs no message */

    /* Deadlock-free strategy: for every pair of processes the LOWER rank sends first
       and the HIGHER rank receives first, so two processes never both wait in Send. */
    for (int j = 0; j < p; j++) {
        if (j == rank) continue;
        if (rank < j) {
            MPI_Send(&local_data[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD);
            MPI_Recv(&recv_buf[j],   1, MPI_INT, j, 0, MPI_COMM_WORLD, &status);
        } else {
            MPI_Recv(&recv_buf[j],   1, MPI_INT, j, 0, MPI_COMM_WORLD, &status);
            MPI_Send(&local_data[j], 1, MPI_INT, j, 0, MPI_COMM_WORLD);
        }
    }

    /* print recv_buf and verify recv_buf[i] == i*10 + rank */
    int ok = 1;
    printf("Process %d recv_buf:", rank);
    for (int i = 0; i < p; i++) {
        printf(" %d", recv_buf[i]);
        if (recv_buf[i] != i * 10 + rank) ok = 0;
    }
    printf("  -> %s\n", ok ? "VERIFIED" : "WRONG");

    free(local_data);
    free(recv_buf);
    MPI_Finalize();
    return 0;
}
