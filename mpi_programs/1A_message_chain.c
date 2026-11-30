/* HOW TO RUN
   Compile: mpicc -O2 -o 1A_message_chain 1A_message_chain.c
   Run:     mpirun -np 4 ./1A_message_chain
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>

/* Program 1A: point-to-point chain  42 -> 84 -> 94 -> printed by P3 */
int main(int argc, char **argv) {
    int rank, size, x;
    MPI_Status status;

    MPI_Init(&argc, &argv);                  /* start MPI */
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);    /* my id */
    MPI_Comm_size(MPI_COMM_WORLD, &size);    /* number of processes */

    /* error handling: the chain needs exactly 4 processes */
    if (size != 4) {
        if (rank == 0) fprintf(stderr, "Error: run with exactly 4 processes\n");
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) {
        x = 42;
        printf("P0: sent %d to P1\n", x);
        MPI_Send(&x, 1, MPI_INT, 1, 0, MPI_COMM_WORLD);              /* tag 0: P0 -> P1 */
    } else if (rank == 1) {
        MPI_Recv(&x, 1, MPI_INT, 0, 0, MPI_COMM_WORLD, &status);     /* tag 0 from P0 */
        printf("P1: received %d from P0, ", x);
        x = x * 2;
        printf("sent %d to P2\n", x);
        MPI_Send(&x, 1, MPI_INT, 2, 1, MPI_COMM_WORLD);              /* tag 1: P1 -> P2 */
    } else if (rank == 2) {
        MPI_Recv(&x, 1, MPI_INT, 1, 1, MPI_COMM_WORLD, &status);     /* tag 1 from P1 */
        printf("P2: received %d from P1, ", x);
        x = x + 10;
        printf("sent %d to P3\n", x);
        MPI_Send(&x, 1, MPI_INT, 3, 2, MPI_COMM_WORLD);              /* tag 2: P2 -> P3 */
    } else {
        MPI_Recv(&x, 1, MPI_INT, 2, 2, MPI_COMM_WORLD, &status);     /* tag 2 from P2 */
        printf("P3: received %d from P2, final value = %d\n", x, x);
    }

    MPI_Finalize();                          /* shut down MPI */
    return 0;
}
