#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>

#ifndef ROWS
#define ROWS 1000
#endif
#ifndef COLS
#define COLS 1000
#endif

/* ── Aloca o matrice de (nrows+2) x COLS ──
   +2 pentru cele doua linii halo (sus si jos)       */
int** alloc_local(int nrows) {
    int **g = malloc((nrows + 2) * sizeof(int*));
    for (int i = 0; i < nrows + 2; i++)
        g[i] = calloc(COLS, sizeof(int));
    return g;
}

void free_local(int **g, int nrows) {
    for (int i = 0; i < nrows + 2; i++) free(g[i]);
    free(g);
}

/* ── Initializare: procesul 0 genereaza toata grila,
   apoi distribuie fiecarui proces portiunea sa       */
void init_and_scatter(int **local, int local_rows,
                      int rank, int size, unsigned int seed) {
    if (rank == 0) {
        /* Aloca grila completa temporar */
        int **full = malloc(ROWS * sizeof(int*));
        for (int i = 0; i < ROWS; i++)
            full[i] = malloc(COLS * sizeof(int));

        srand(seed);
        for (int i = 0; i < ROWS; i++)
            for (int j = 0; j < COLS; j++)
                full[i][j] = (rand() % 100 < 30) ? 1 : 0;

        /* Trimite fiecarui proces portiunea sa */
        for (int p = 0; p < size; p++) {
            int start = p * local_rows;
            for (int i = 0; i < local_rows; i++) {
                if (p == 0)
                    memcpy(local[i + 1], full[start + i],
                           COLS * sizeof(int));
                else
                    MPI_Send(full[start + i], COLS, MPI_INT,
                             p, i, MPI_COMM_WORLD);
            }
        }

        for (int i = 0; i < ROWS; i++) free(full[i]);
        free(full);
    } else {
        /* Procesele 1..size-1 primesc liniile lor */
        for (int i = 0; i < local_rows; i++)
            MPI_Recv(local[i + 1], COLS, MPI_INT,
                     0, i, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
}

/* ── Schimb de halo intre vecini ──
   Folosim comunicatii NON-BLOCKING (MPI_Isend / MPI_Irecv)
   pentru a putea suprapune calcul si comunicatie mai tarziu  */
void exchange_halo(int **g, int local_rows, int rank, int size) {
    int prev = (rank - 1 + size) % size;  /* vecinul de sus */
    int next = (rank + 1)        % size;  /* vecinul de jos */

    MPI_Request reqs[4];

    /* Trimite linia de sus (g[1]) vecinului de sus
       si linia de jos (g[local_rows]) vecinului de jos  */
    MPI_Isend(g[1],           COLS, MPI_INT, prev, 0,
              MPI_COMM_WORLD, &reqs[0]);
    MPI_Isend(g[local_rows],  COLS, MPI_INT, next, 1,
              MPI_COMM_WORLD, &reqs[1]);

    /* Primeste in liniile fantoma:
       g[0]             = halo sus (vine de la prev)
       g[local_rows+1]  = halo jos (vine de la next)  */
    MPI_Irecv(g[0],            COLS, MPI_INT, prev, 1,
              MPI_COMM_WORLD, &reqs[2]);
    MPI_Irecv(g[local_rows+1], COLS, MPI_INT, next, 0,
              MPI_COMM_WORLD, &reqs[3]);

    /* Asteapta finalizarea tuturor comunicatiilor */
    MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);
}

/* ── Numarare vecini (acelasi ca serial, indexat cu offset +1) ── */
int count_neighbors(int **g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr;          /* halo rezolva marginile sus/jos */
            int nc = (c + dc + COLS) % COLS;  /* toroidal stanga/dreapta */
            count += g[nr][nc];
        }
    return count;
}

/* ── O generatie locala (lucreaza doar pe liniile 1..local_rows) ── */
void next_generation(int **cur, int **nxt, int local_rows) {
    for (int i = 1; i <= local_rows; i++)
        for (int j = 0; j < COLS; j++) {
            int n = count_neighbors(cur, i, j);
            if (cur[i][j])
                nxt[i][j] = (n == 2 || n == 3) ? 1 : 0;
            else
                nxt[i][j] = (n == 3) ? 1 : 0;
        }
}

/* ── Numara celule vii local, reduce global ── */
long count_alive_global(int **g, int local_rows) {
    long local = 0;
    for (int i = 1; i <= local_rows; i++)
        for (int j = 0; j < COLS; j++)
            local += g[i][j];
    long global = 0;
    MPI_Reduce(&local, &global, 1, MPI_LONG, MPI_SUM,
               0, MPI_COMM_WORLD);
    return global;
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Parametri */
    int generations  = (argc >= 2) ? atoi(argv[1]) : 100;
    unsigned int seed = (argc >= 3) ? (unsigned int)atoi(argv[2]) : 42;

    /* Fiecare proces primeste ROWS/size linii
       (presupunem ca ROWS e divizibil cu size)  */
    int local_rows = ROWS / size;

    if (rank == 0)
        printf("Grid: %d x %d | Procese: %d | Linii/proces: %d | "
               "Generatii: %d\n",
               ROWS, COLS, size, local_rows, generations);

    /* Aloca buffere locale (cu halo) */
    int **current = alloc_local(local_rows);
    int **next    = alloc_local(local_rows);

    /* Distribuie grila initiala */
    init_and_scatter(current, local_rows, rank, size, seed);

    /* Sincronizare + start timer */
    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();

    for (int gen = 1; gen <= generations; gen++) {
        /* 1. Schimb halo cu vecinii */
        exchange_halo(current, local_rows, rank, size);

        /* 2. Calculeaza generatia urmatoare */
        next_generation(current, next, local_rows);

        /* 3. Swap buffere */
        int **tmp = current;
        current   = next;
        next      = tmp;

        /* Afiseaza progres din 10 in 10 generatii */
        if (gen % 10 == 0) {
            long alive = count_alive_global(current, local_rows);
            if (rank == 0)
                printf("Generatia %d: %ld celule vii\n", gen, alive);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t_end = MPI_Wtime();

    if (rank == 0) {
        printf("\n=== REZULTATE ===\n");
        printf("Timp total:      %.4f secunde\n", t_end - t_start);
        printf("Timp/generatie:  %.4f ms\n",
               (t_end - t_start) / generations * 1000.0);
    }

    free_local(current, local_rows);
    free_local(next,    local_rows);

    MPI_Finalize();
    return 0;
}
