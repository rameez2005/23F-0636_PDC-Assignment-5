/* HOW TO RUN
   Compile: mpicc -O2 -o 2B_prime_counter 2B_prime_counter.c
   Run:     mpirun -np 4 ./2B_prime_counter 2 100000
   (Google Colab / root user: add  --allow-run-as-root --oversubscribe  after mpirun; Windows MS-MPI: use  mpiexec -n P  instead of mpirun -np P)
*/

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

/* trial-division primality test */
int is_prime(int n) {
    if (n < 2) return 0;
    for (int d = 2; (long long)d * d <= n; d++)
        if (n % d == 0) return 0;
    return 1;
}

/* Program 2B: distributed prime counter. Usage: mpirun -np 4 ./p2b a b */
int main(int argc, char **argv) {
    int rank, p, range[2];

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &p);

    if (argc < 3) {                          /* error handling: all ranks see same argv */
        if (rank == 0) fprintf(stderr, "Usage: mpirun -np P %s a b\n", argv[0]);
        MPI_Finalize();
        return 1;
    }
    if (rank == 0) {                         /* root reads a and b */
        range[0] = atoi(argv[1]);
        range[1] = atoi(argv[2]);
    }

    MPI_Bcast(range, 2, MPI_INT, 0, MPI_COMM_WORLD);   /* one Bcast for both values */
    int a = range[0], b = range[1];

    /* my sub-range; the last process also takes the leftover numbers */
    int chunk = (b - a + 1) / p;
    int start = a + rank * chunk;
    int end   = (rank == p - 1) ? b : start + chunk - 1;

    int local_count = 0;
    for (int n = start; n <= end; n++) local_count += is_prime(n);

    int *counts = NULL;
    if (rank == 0) counts = malloc(p * sizeof(int));
    MPI_Gather(&local_count, 1, MPI_INT, counts, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        int total = 0;
        for (int r = 0; r < p; r++) {
            printf("Process %d: %d primes\n", r, counts[r]);
            total += counts[r];
        }
        printf("Total primes between %d and %d: %d\n", a, b, total);
        free(counts);
    }

    MPI_Finalize();
    return 0;
}
