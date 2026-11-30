/* HOW TO RUN
   Compile: mpicc -O2 -o 1B_ring_nonblocking 1B_ring_nonblocking.c
   Run:     mpirun -np 4 ./1B_ring_nonblocking  (then also -np 6)
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>

/* Program 1B (Version 2): same ring with non-blocking calls.
   Isend/Irecv return immediately, so call order cannot deadlock. */
int main(int argc, char **argv) {
    int rank, p, val;
    MPI_Request reqs[2];

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    int next = (rank + 1) % p;
    int prev = (rank - 1 + p) % p;

    MPI_Irecv(&val, 1, MPI_INT, prev, 0, MPI_COMM_WORLD, &reqs[0]);  /* post receive */
    MPI_Isend(&rank, 1, MPI_INT, next, 0, MPI_COMM_WORLD, &reqs[1]); /* post send */
    MPI_Waitall(2, reqs, MPI_STATUSES_IGNORE);                       /* wait for both */

    printf("Process %d: sent %d to P%d, received %d from P%d\n", rank, rank, next, val, prev);

    MPI_Finalize();
    return 0;
}
