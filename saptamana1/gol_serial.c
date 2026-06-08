#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ROWS 20
#define COLS 40

/* Aloca o grila de ROWS x COLS initializata cu 0 */
int** alloc_grid() {
    int **g = malloc(ROWS * sizeof(int*));
    for (int i = 0; i < ROWS; i++) {
        g[i] = calloc(COLS, sizeof(int));
    }
    return g;
}

/* Elibereaza memoria grilei */
void free_grid(int **g) {
    for (int i = 0; i < ROWS; i++) free(g[i]);
    free(g);
}

/* Umple grila aleator: ~30% celule vii */
void init_random(int **g) {
    srand(42); /* seed fix pentru reproducibilitate */
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            g[i][j] = (rand() % 100 < 30) ? 1 : 0;
}

/* Numara vecinii vii ai celulei (r, c) pe grila toroidala */
int count_neighbors(int **g, int r, int c) {
    int count = 0;
    for (int dr = -1; dr <= 1; dr++) {
        for (int dc = -1; dc <= 1; dc++) {
            if (dr == 0 && dc == 0) continue; /* sari peste celula insasi */
            /* % ROWS si % COLS fac grila toroidala (margini periodice) */
            int nr = (r + dr + ROWS) % ROWS;
            int nc = (c + dc + COLS) % COLS;
            count += g[nr][nc];
        }
    }
    return count;
}

/* Calculeaza o generatie noua: aplica regulile GoL */
void next_generation(int **current, int **next) {
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            int n = count_neighbors(current, i, j);
            if (current[i][j] == 1) {
                /* Celula vie: supravietuieste cu 2 sau 3 vecini */
                next[i][j] = (n == 2 || n == 3) ? 1 : 0;
            } else {
                /* Celula moarta: devine vie cu exact 3 vecini */
                next[i][j] = (n == 3) ? 1 : 0;
            }
        }
    }
}

/* Afiseaza grila in terminal: # = vie, . = moarta */
void print_grid(int **g, int gen) {
    printf("\n=== Generatia %d ===\n", gen);
    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            printf("%c", g[i][j] ? '#' : '.');
        }
        printf("\n");
    }
}

/* Numara celulele vii din grila */
int count_alive(int **g) {
    int total = 0;
    for (int i = 0; i < ROWS; i++)
        for (int j = 0; j < COLS; j++)
            total += g[i][j];
    return total;
}

int main() {
    int **current = alloc_grid();
    int **next    = alloc_grid();

    init_random(current);

    int generations = 10;

    print_grid(current, 0);
    printf("Celule vii: %d\n", count_alive(current));

    for (int gen = 1; gen <= generations; gen++) {
        next_generation(current, next);

        /* Schimba pointerii: next devine current, fara sa copiem date */
        int **tmp = current;
        current   = next;
        next      = tmp;

        print_grid(current, gen);
        printf("Celule vii: %d\n", count_alive(current));
    }

    free_grid(current);
    free_grid(next);
    return 0;
}
