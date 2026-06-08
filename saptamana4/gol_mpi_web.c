#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <mpi.h>

#ifndef ROWS
#define ROWS 100
#endif
#ifndef COLS
#define COLS 100
#endif

#define OUTPUT_FILE "/tmp/gol_state.bin"
#define STATUS_FILE "/tmp/gol_status.txt"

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
void init_and_scatter(int **local, int local_rows, int rank, int size, unsigned int seed) {
    if (rank == 0) {
        int **full = malloc(ROWS * sizeof(int*));
        for (int i = 0; i < ROWS; i++) full[i] = malloc(COLS * sizeof(int));
        srand(seed);
        for (int i = 0; i < ROWS; i++)
            for (int j = 0; j < COLS; j++)
                full[i][j] = (rand() % 100 < 30) ? 1 : 0;
        for (int p = 0; p < size; p++) {
            int start = p * local_rows;
            for (int i = 0; i < local_rows; i++) {
                if (p == 0) memcpy(local[i+1], full[start+i], COLS * sizeof(int));
                else MPI_Send(full[start+i], COLS, MPI_INT, p, i, MPI_COMM_WORLD);
            }
        }
        for (int i = 0; i < ROWS; i++) free(full[i]);
        free(full);
    } else {
        for (int i = 0; i < local_rows; i++)
            MPI_Recv(local[i+1], COLS, MPI_INT, 0, i, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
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
void compute_row(int **cur, int **nxt, int row) {
    for (int j = 0; j < COLS; j++) {
        int n = count_neighbors(cur, row, j);
        if (cur[row][j]) nxt[row][j] = (n==2||n==3)?1:0;
        else             nxt[row][j] = (n==3)?1:0;
    }
}
void compute_rows(int **cur, int **nxt, int row_start, int row_end) {
    for (int i = row_start; i <= row_end; i++) compute_row(cur, nxt, i);
}
long count_alive_global(int **g, int local_rows) {
    long local = 0;
    for (int i = 1; i <= local_rows; i++)
        for (int j = 0; j < COLS; j++) local += g[i][j];
    long global = 0;
    MPI_Reduce(&local, &global, 1, MPI_LONG, MPI_SUM, 0, MPI_COMM_WORLD);
    return global;
}
void gather_and_write(int **local, int local_rows, int rank, int size, int gen, long alive) {
    if (rank == 0) {
        unsigned char *full = malloc(ROWS * COLS);
        for (int i = 0; i < local_rows; i++)
            for (int j = 0; j < COLS; j++)
                full[i * COLS + j] = (unsigned char)local[i+1][j];
        for (int p = 1; p < size; p++) {
            int start = p * local_rows;
            int *buf = malloc(local_rows * COLS * sizeof(int));
            MPI_Recv(buf, local_rows * COLS, MPI_INT, p, 999, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
            for (int i = 0; i < local_rows; i++)
                for (int j = 0; j < COLS; j++)
                    full[(start+i)*COLS+j] = (unsigned char)buf[i*COLS+j];
            free(buf);
        }
        FILE *f = fopen(OUTPUT_FILE, "wb");
        if (f) {
            int rows=ROWS, cols=COLS;
            fwrite(&rows, sizeof(int), 1, f);
            fwrite(&cols, sizeof(int), 1, f);
            fwrite(&gen,  sizeof(int), 1, f);
            fwrite(full, 1, ROWS*COLS, f);
            fclose(f);
        }
        FILE *s = fopen(STATUS_FILE, "w");
        if (s) { fprintf(s, "%d %ld\n", gen, alive); fclose(s); }
        free(full);
    } else {
        int *buf = malloc(local_rows * COLS * sizeof(int));
        for (int i = 0; i < local_rows; i++)
            for (int j = 0; j < COLS; j++)
                buf[i*COLS+j] = local[i+1][j];
        MPI_Send(buf, local_rows*COLS, MPI_INT, 0, 999, MPI_COMM_WORLD);
        free(buf);
    }
}
int main(int argc, char *argv[]) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    int generations   = (argc >= 2) ? atoi(argv[1]) : 50;
    unsigned int seed = (argc >= 3) ? (unsigned)atoi(argv[2]) : 42;
    int delay_ms      = (argc >= 4) ? atoi(argv[3]) : 150;
    int local_rows = ROWS / size;
    if (rank == 0) {
        printf("Grid: %d x %d | Procese: %d | Generatii: %d [WEB]\n", ROWS, COLS, size, generations);
        FILE *s = fopen(STATUS_FILE, "w");
        if (s) { fprintf(s, "0 0\n"); fclose(s); }
    }
    int **current = alloc_local(local_rows);
    int **next    = alloc_local(local_rows);
    init_and_scatter(current, local_rows, rank, size, seed);
    int prev_rank = (rank - 1 + size) % size;
    int next_rank = (rank + 1) % size;
    MPI_Barrier(MPI_COMM_WORLD);
    for (int gen = 1; gen <= generations; gen++) {
        MPI_Request reqs[4];
        MPI_Isend(current[1],            COLS, MPI_INT, prev_rank, 0, MPI_COMM_WORLD, &reqs[0]);
        MPI_Isend(current[local_rows],   COLS, MPI_INT, next_rank, 1, MPI_COMM_WORLD, &reqs[1]);
        MPI_Irecv(current[0],            COLS, MPI_INT, prev_rank, 1, MPI_COMM_WORLD, &reqs[2]);
        MPI_Irecv(current[local_rows+1], COLS, MPI_INT, next_rank, 0, MPI_COMM_WORLD, &reqs[3]);
        if (local_rows > 2) compute_rows(current, next, 2, local_rows-1);
        MPI_Waitall(4, reqs, MPI_STATUSES_IGNORE);
        compute_row(current, next, 1);
        compute_row(current, next, local_rows);
        int **tmp = current; current = next; next = tmp;
        long alive = count_alive_global(current, local_rows);
        gather_and_write(current, local_rows, rank, size, gen, alive);
        if (delay_ms > 0) {
            struct timespec ts = {delay_ms/1000, (delay_ms%1000)*1000000L};
            nanosleep(&ts, NULL);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);
    if (rank == 0) {
        FILE *s = fopen(STATUS_FILE, "w");
        if (s) { fprintf(s, "DONE %d\n", generations); fclose(s); }
        printf("Simulare completa!\n");
    }
    free_local(current, local_rows);
    free_local(next, local_rows);
    MPI_Finalize();
    return 0;
}
