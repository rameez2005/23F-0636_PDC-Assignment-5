/* HOW TO RUN
   Compile: mpicc -O2 -o 1B_ring_blocking 1B_ring_blocking.c
   Run:     mpirun -np 4 ./1B_ring_blocking     (then also -np 6)
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>

/* Program 1B (Version 1): ring with blocking MPI_Send / MPI_Recv.
   Even ranks send first, odd ranks receive first -> no circular wait. */
int main(int argc, char **argv) {
    int rank, p, val;
    MPI_Status status;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    int next = (rank + 1) % p;               /* neighbour I send to */
    int prev = (rank - 1 + p) % p;           /* neighbour I receive from */

    if (rank % 2 == 0) {
        MPI_Send(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD);        /* send my rank first */
        MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, &status);
    } else {
        MPI_Recv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, &status);/* receive first */
        MPI_Send(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD);
    }

    printf("Process %d: sent %d to P%d, received %d from P%d\n", rank, rank, next, val, prev);

    MPI_Finalize();
    return 0;
}
