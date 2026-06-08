#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ── Dimensiuni implicite, pot fi schimbate la compilare ── */
#ifndef ROWS
#define ROWS 1000
#endif
#ifndef COLS
#define COLS 1000
#endif

/* ── Alocare / eliberare ── */
int** alloc_grid() {
    int **g = malloc(ROWS * sizeof(int*));
    for (int i = 0; i < ROWS; i++)
        g[i] = calloc(COLS, sizeof(int));
    return g;
}

void free_grid(int **g) {
    for (int i = 0; i < ROWS; i++) free(g[i]);
    free(g);
}

/* ── Initializare aleatoare (seed fix = reproducibil) ── */
void init_random(int **g, unsigned int seed) {
    srand(seed);
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            g[i][j] = (rand() % 100 < 30) ? 1 : 0;
}

/* ── Numarare vecini pe grila toroidala ── */
int count_neighbors(int **g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++)
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue;
            int nr = (r + dr + ROWS) % ROWS;
            int nc = (c + dc + COLS) % COLS;
            count += g[nr][nc];
        }
    return count;
}

/* ── O generatie noua ── */
void next_generation(int **cur, int **nxt) {
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++) {
            int n = count_neighbors(cur, i, j);
            if (cur[i][j])
                nxt[i][j] = (n == 2 || n == 3) ? 1 : 0;
            else
                nxt[i][j] = (n == 3) ? 1 : 0;
        }
}

/* ── Salveaza grila intr-un fisier binar ──
   Format: fiecare celula = 1 byte (0 sau 1), linie cu linie          */
void save_grid(int **g, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) { perror("fopen"); return; }
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            unsigned char val = (unsigned char)g[i][j];
            fwrite(&val, 1, 1, f);
        }
    }
    fclose(f);
}

/* ── Numara celulele vii ── */
int count_alive(int **g) {
    int total = 0;
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            total += g[i][j];
    return total;
}

int main(int argc, char *argv[]) {
    int generations = 100;
    unsigned int seed = 42;

    /* Parametri optionali: ./gol_serial_v2 <generatii> <seed> */
    if (argc >= 2) generations = atoi(argv[1]);
    if (argc >= 3) seed        = (unsigned int)atoi(argv[2]);

    printf("Grid: %d x %d | Generatii: %d | Seed: %u\n",
           ROWS, COLS, generations, seed);

    int **current = alloc_grid();
    int **next    = alloc_grid();

    init_random(current, seed);
    printf("Generatia 0: %d celule vii\n", count_alive(current));

    /* Salveaza starea initiala pentru validare */
    save_grid(current, "gen_000.bin");

    /* ── Masurare timp ── */
    struct timespec t_start, t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (int gen = 1; gen <= generations; gen++) {
        next_generation(current, next);

        /* Swap pointeri: fara copiere de date */
        int **tmp = current;
        current   = next;
        next      = tmp;

        /* Afiseaza progres din 10 in 10 generatii */
        if (gen % 10 == 0)
            printf("Generatia %d: %d celule vii\n",
                   gen, count_alive(current));
    }

    clock_gettime(CLOCK_MONOTONIC, &t_end);

    double elapsed = (t_end.tv_sec  - t_start.tv_sec) +
                     (t_end.tv_nsec - t_start.tv_nsec) / 1e9;

    /* Salveaza starea finala pentru validare cu versiunea paralela */
    save_grid(current, "gen_final.bin");

    printf("\n=== REZULTATE ===\n");
    printf("Timp total:        %.4f secunde\n", elapsed);
    printf("Timp/generatie:    %.4f ms\n", elapsed / generations * 1000.0);
    printf("Celule vii final:  %d\n", count_alive(current));
    printf("Fisiere salvate:   gen_000.bin, gen_final.bin\n");

    free_grid(current);
    free_grid(next);
    return 0;
}
