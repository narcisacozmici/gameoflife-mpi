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

void init_and_scatter(int **local, int local_rows,
                      int rank, int size, unsigned int seed) {
    if (rank == 0) {
        int **full = malloc(ROWS * sizeof(int*));
        for (int i = 0; i < ROWS; i++)
            full[i] = malloc(COLS * sizeof(int));
        srand(seed);
        for (int i = 0; i < ROWS; i++)
            for (int j = 0; j < COLS; j++)
                full[i][j] = (rand() % 100 < 30) ? 1 : 0;
        for (int p = 0; p < size; p++) {
            int start = p * local_rows;
            for (int i = 0; i < local_rows; i++) {
                if (p == 0)
                    memcpy(local[i+1], full[start+i],
                           COLS * sizeof(int));
                else
                    MPI_Send(full[start+i], COLS, MPI_INT,
                             p, i, MPI_COMM_WORLD);
            }
        }
        for (int i = 0; i < ROWS; i++) free(full[i]);
        free(full);
    } else {
        for (int i = 0; i < local_rows; i++)
            MPI_Recv(local[i+1], COLS, MPI_INT,
                     0, i, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
}

int count_neighbors(int **g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = r + dr;
            int nc = (c + dc + COLS) % COLS;
            count += g[nr][nc];
        }
    return count;
}

/* ── Calculeaza o singura linie ── */
void compute_row(int **cur, int **nxt, int row) {
    for (int j = 0; j < COLS; j++) {
        int n = count_neighbors(cur, row, j);
        if (cur[row][j])
            nxt[row][j] = (n == 2 || n == 3) ? 1 : 0;
        else
            nxt[row][j] = (n == 3) ? 1 : 0;
    }
}

/* ── Calculeaza un interval de linii [row_start, row_end] ── */
void compute_rows(int **cur, int **nxt,
                  int row_start, int row_end) {
    for (int i = row_start; i <= row_end; i++)
        compute_row(cur, nxt, i);
}

long count_alive_global(int **g, int local_rows) {
    long local = 0;
    for (int i = 1; i <= local_rows; i++)
        for (int j = 0; j < COLS; j++)
            local += g[i][j];
    long global = 0;
    MPI_Reduce(&local, &global, 1, MPI_LONG,
               MPI_SUM, 0, MPI_COMM_WORLD);
    return global;
}

int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int generations   = (argc >= 2) ? atoi(argv[1]) : 100;
    unsigned int seed = (argc >= 3) ? (unsigned)atoi(argv[2]) : 42;

    int local_rows = ROWS / size;

    if (rank == 0)
        printf("Grid: %d x %d | Procese: %d | Generatii: %d "
               "[overlap ON]\n",
               ROWS, COLS, size, generations);

    int **current = alloc_local(local_rows);
    int **next    = alloc_local(local_rows);

    init_and_scatter(current, local_rows, rank, size, seed);

    int prev = (rank - 1 + size) % size;
    int next_rank = (rank + 1) % size;

    /* Masurare timp comunicatie vs calcul */
    double t_comm = 0.0, t_calc = 0.0;

    MPI_Barrier(MPI_COMM_WORLD);
    double t_start = MPI_Wtime();

    for (int gen = 1; gen <= generations; gen++) {
        MPI_Request reqs[4];
        double tc, tk;

        /* ── PASUL 1: Porneste comunicatia halo (non-blocking) ── */
        tc = MPI_Wtime();
        MPI_Isend(current[1],          COLS, MPI_INT, prev, 0,
                  MPI_COMM_WORLD, &reqs[0]);
        MPI_Isend(current[local_rows], COLS, MPI_INT, next_rank, 1,
                  MPI_COMM_WORLD, &reqs[1]);
        MPI_Irecv(current[0],            COLS, MPI_INT, prev, 1,
                  MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(current[local_rows+1], COLS, MPI_INT, next_rank, 0,
                  MPI_COMM_WORLD, &reqs[3]);
        t_comm += MPI_Wtime() - tc;

        /* ── PASUL 2: Calculeaza INTERIORUL in timp ce
                       comunicatia se desfasoara             ── */
        tk = MPI_Wtime();
        if (local_rows > 2)
            compute_rows(current, next, 2, local_rows - 1);
        t_calc += MPI_Wtime() - tk;

        /* ── PASUL 3: Asteapta finalizarea halo-ului ── */
        tc = MPI_Wtime();
        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);
        t_comm += MPI_Wtime() - tc;

        /* ── PASUL 4: Calculeaza MARGINILE (depind de halo) ── */
        tk = MPI_Wtime();
        compute_row(current, next, 1);
        compute_row(current, next, local_rows);
        t_calc += MPI_Wtime() - tk;

        /* Swap */
        int **tmp = current;
        current   = next;
        next      = tmp;

        if (gen % 10 == 0) {
            long alive = count_alive_global(current, local_rows);
            if (rank == 0)
                printf("Generatia %d: %ld celule vii\n",
                       gen, alive);
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t_end = MPI_Wtime();
    double elapsed = t_end - t_start;

    /* Aduna timpii de pe toate procesele si afiseaza media */
    double comm_avg, calc_avg;
    MPI_Reduce(&t_comm, &comm_avg, 1, MPI_DOUBLE,
               MPI_SUM, 0, MPI_COMM_WORLD);
    MPI_Reduce(&t_calc, &calc_avg, 1, MPI_DOUBLE,
               MPI_SUM, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        comm_avg /= size;
        calc_avg /= size;
        printf("\n=== REZULTATE ===\n");
        printf("Timp total:        %.4f secunde\n", elapsed);
        printf("Timp/generatie:    %.4f ms\n",
               elapsed / generations * 1000.0);
        printf("Timp calcul (avg): %.4f s (%.1f%%)\n",
               calc_avg,
               calc_avg / elapsed * 100.0);
        printf("Timp comunicatie:  %.4f s (%.1f%%)\n",
               comm_avg,
               comm_avg / elapsed * 100.0);
    }

    free_local(current, local_rows);
    free_local(next,    local_rows);
    MPI_Finalize();
    return 0;
}
