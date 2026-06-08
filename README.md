# Conway's Game of Life — Simulator Paralel MPI

**Student:** Cozmici Narcisa Lacrămioara  
**Disciplina:** Algoritmi Paraleli Avansati  
**Master:** Sisteme Informatice si Comunicatii — Universitatea Stefan cel Mare Suceava  
**Platforma:** WSL2 / Ubuntu 24.04 / OpenMPI 4.1.6  
**An:** 2024-2025

---

## Descriere

Simulator paralel distribuit pentru Conway's Game of Life pe grile 2D mari, implementat in C cu MPI. Foloseste descompunere de domeniu 1D, halo exchange non-blocking si overlap calcul-comunicatie. Include o interfata web live conectata direct la procesele MPI.

## Structura proiectului

- saptamana1/ — Versiunea seriala + hello MPI
- saptamana2/ — Prima versiune MPI cu halo exchange
- saptamana3/ — MPI cu comunicatii non-blocking
- saptamana4/gol_mpi_overlap.c — Versiunea finala cu overlap calcul-comunicatie
- saptamana4/gol_mpi_web.c — Versiunea cu output pentru interfata web
- web/gameoflife.html — Interfata web live
- web/server.py — Server Flask intermediar

## Rezultate cheie

| Procese | Timp (s) | Speedup | Eficienta |
|---------|----------|---------|-----------|
| Serial  | 40.17    | 1.00x   | 100%      |
| 1       | 35.74    | 1.12x   | -         |
| 2       | 20.57    | 1.95x   | 97.5%     |
| 4       | 13.85    | 2.90x   | 72.5%     |

Grila: 5000x5000, 100 generatii. Comunicatia reprezinta doar 4% din timp.

## Cum rulezi versiunea terminal

    mpicc -O2 -o gol_mpi saptamana4/gol_mpi_overlap.c
    mpirun -np 4 --oversubscribe ./gol_mpi 100 42

## Cum rulezi interfata web

    pip3 install flask --break-system-packages
    cd web && python3 server.py
    # Deschide http://localhost:5000 in browser
    # Apasa Compileaza MPI apoi Porneste Simularea

## Tehnologii

- C + OpenMPI 4.1.6 — simulatorul paralel
- MPI_Isend / MPI_Irecv — comunicatii non-blocking
- Python Flask — server intermediar browser si MPI
- HTML5 Canvas + SSE — vizualizare live in browser
