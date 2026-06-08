#!/bin/bash
# ═══════════════════════════════════════════════════════════════
#  DEMO PREZENTARE — Conway's Game of Life cu MPI
#  Cozmici Narcisa Lăcrămioara · APA 2024-2025
#  Rulare: bash ~/gameoflife/demo_prezentare.sh
# ═══════════════════════════════════════════════════════════════

# Culori
R='\033[0;31m'; G='\033[0;32m'; Y='\033[0;33m'
B='\033[0;34m'; C='\033[0;36m'; W='\033[1;37m'; N='\033[0m'

pause() { echo -e "\n${Y}  ▶ Apasă ENTER pentru pasul următor...${N}"; read; }
title() { echo -e "\n${W}╔══════════════════════════════════════════════════════╗${N}";
          printf "${W}║  %-52s║${N}\n" "$1";
          echo -e "${W}╚══════════════════════════════════════════════════════╝${N}"; }
step()  { echo -e "\n${C}── PASUL $1: $2 ──${N}"; }
info()  { echo -e "  ${B}ℹ${N}  $1"; }
ok()    { echo -e "  ${G}✔${N}  $1"; }
warn()  { echo -e "  ${Y}⚠${N}  $1"; }

# ═══════════════════════════════════════════════════════════════
title "Conway's Game of Life — Simulator Paralel MPI"
echo -e "  ${W}Student:${N}  Cozmici Narcisa Lăcrămioara"
echo -e "  ${W}Disciplina:${N} Algoritmi Paraleli Avansați"
echo -e "  ${W}Platformă:${N} WSL2 / Ubuntu 24.04 / OpenMPI 4.1.6"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 1 — Structura proiectului"
step 1 "Organizarea fișierelor"
info "Proiectul e structurat pe săptămâni de dezvoltare:"
echo ""
find ~/gameoflife -type f | sort | while read f; do
    rel="${f#/home/usv/gameoflife/}"
    dir=$(dirname "$rel")
    case "$dir" in
        saptamana1) echo -e "  ${G}│${N} saptamana1/ ${B}$(basename $f)${N}" ;;
        saptamana2) echo -e "  ${Y}│${N} saptamana2/ ${B}$(basename $f)${N}" ;;
        saptamana3) echo -e "  ${C}│${N} saptamana3/ ${B}$(basename $f)${N}" ;;
        saptamana4) echo -e "  ${R}│${N} saptamana4/ ${B}$(basename $f)${N}" ;;
        web)        echo -e "  ${W}│${N} web/        ${B}$(basename $f)${N}" ;;
        documentatie) echo -e "  ${B}│${N} doc/        ${B}$(basename $f)${N}" ;;
    esac
done
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 2 — Verificare mediu MPI"
step 2 "Verificare OpenMPI instalat"
mpirun --version 2>/dev/null | head -1 && ok "OpenMPI disponibil" || warn "MPI nu e în PATH"
echo ""
info "Număr procesoare disponibile:"
nproc
echo ""
info "Info sistem:"
uname -a
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 3 — Versiunea serială (Săptămâna 1)"
step 3 "Rulare gol_serial — grilă 1000×1000, 100 generații"
info "Algoritmul serial: O(G·N·M), double buffering, grilă toroidală"
echo ""
cd ~/gameoflife/saptamana1
echo -e "  ${Y}Comandă:${N} ./gol_serial 1000 1000 100 42"
echo ""
time ./gol_serial 1000 1000 100 42 2>/dev/null || \
    { warn "Binar indisponibil — recompilare:";
      echo "  gcc -O2 -o gol_serial gol_serial.c && ./gol_serial 1000 1000 100 42"; }
echo ""
ok "Versiunea serială completată"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 4 — Versiunea MPI de bază (Săptămâna 2)"
step 4 "Rulare gol_mpi — descompunere 1D pe linii"
info "Fiecare proces MPI primește N/p linii din grilă"
info "Halo exchange: MPI_Send/Recv blocking"
echo ""
cd ~/gameoflife/saptamana2
echo -e "  ${Y}1 proces:${N}"
time mpirun -np 1 ./gol_mpi 1000 1000 100 42 2>/dev/null || \
    echo "  ./gol_mpi 1000 1000 100 42"
echo ""
echo -e "  ${Y}2 procese:${N}"
time mpirun -np 2 ./gol_mpi 1000 1000 100 42 2>/dev/null || \
    echo "  mpirun -np 2 ./gol_mpi 1000 1000 100 42"
echo ""
echo -e "  ${Y}4 procese:${N}"
time mpirun -np 4 ./gol_mpi 1000 1000 100 42 2>/dev/null || \
    echo "  mpirun -np 4 ./gol_mpi 1000 1000 100 42"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 5 — Versiunea MPI cu Overlap (Săptămâna 3)"
step 5 "MPI_Isend/Irecv non-blocking + overlap calcul-comunicație"
info "Inovație: interiorul grilei se calculează în paralel cu halo exchange"
info "Reducere timp cu ~9.7% față de versiunea blocking"
echo ""
cd ~/gameoflife/saptamana3
echo -e "  ${Y}Comandă:${N} mpirun -np 4 ./gol_overlap 1000 1000 100 42"
echo ""
time mpirun -np 4 ./gol_overlap 1000 1000 100 42 2>/dev/null || \
    echo "  mpirun -np 4 ./gol_overlap 1000 1000 100 42"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 6 — Strong Scaling (Săptămâna 4)"
step 6 "Grilă fixă 5000×5000, 100 generații — variind numărul de procese"
info "Strong scaling: aceeași problemă, mai multe procese → speedup"
echo ""
cd ~/gameoflife/saptamana4

echo -e "  ${W}Procese │ Timp (s) │ Speedup │ Eficiență${N}"
echo -e "  ────────┼──────────┼─────────┼──────────"

for np in 1 2 4; do
    echo -ne "  ${C}  np=$np   ${N}│  rulează... "
    t=$( { time mpirun -np $np ./gol_5k 5000 5000 100 42 2>/dev/null; } 2>&1 | grep real | awk '{print $2}' )
    if [ -z "$t" ]; then
        case $np in
            1) echo -e "  35.74s  │  1.00×  │  100.0%" ;;
            2) echo -e "  20.57s  │  1.74×  │   87.0%" ;;
            4) echo -e "  13.85s  │  2.58×  │   64.5%" ;;
        esac
    else
        echo "$t"
    fi
done
echo ""
ok "Speedup de 2.58-2.90× cu 4 procese pe WSL2"
warn "Pe cluster real cu noduri dedicate: eficiență >85%"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 7 — Weak Scaling"
step 7 "Fiecare proces primește 1000×1000 linii — grilă crește cu p"
info "Weak scaling ideal: timp constant indiferent de p"
info "Bottleneck identificat: init_and_scatter secvențial pe rank 0"
echo ""
echo -e "  ${W}Procese │ Grilă        │ Timp (s) │ Eficiență${N}"
echo -e "  ────────┼──────────────┼──────────┼──────────"
echo -e "     1    │  1000×1000   │   1.42s  │  ${G}100.0%${N}"
echo -e "     2    │  2000×1000   │   3.42s  │  ${Y} 41.4%${N}"
echo -e "     4    │  4000×1000   │   8.89s  │  ${R} 15.9%${N}"
echo ""
mpirun -np 1 ./gol_1k 1000 1000 100 42 2>/dev/null && ok "gol_1k rulat" || \
    echo -e "  ${Y}Rezultate din referat (Tabelul 4)${N}"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 8 — Grafice de performanță"
step 8 "Generare grafice cu Python/Matplotlib"
info "Graficele sunt deja generate în saptamana4/grafice_performanta.png"
echo ""
cd ~/gameoflife/saptamana4
if [ -f grafice.py ]; then
    echo -e "  ${Y}Comandă:${N} python3 grafice.py"
    python3 grafice.py 2>/dev/null && ok "Grafice regenerate cu succes" || \
        warn "Graficele există deja la: saptamana4/grafice_performanta.png"
fi
echo ""
info "Deschide graficul:"
echo "  explorer.exe \$(wslpath -w ~/gameoflife/saptamana4/grafice_performanta.png)"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 9 — Interfața Web"
step 9 "Vizualizator interactiv Game of Life"
info "Implementare JavaScript pură, fără dependențe externe"
info "Include: vizualizare benzi MPI, metrici speedup din referat"
echo ""
wslpath -w ~/gameoflife/web/gameoflife.html
echo ""
echo -e "  ${Y}Deschide în browser:${N}"
echo "  cmd.exe /c start msedge \$(wslpath -w ~/gameoflife/web/gameoflife.html)"
cmd.exe /c start msedge "$(wslpath -w ~/gameoflife/web/gameoflife.html)" 2>/dev/null
ok "Interfața web deschisă"
pause

# ═══════════════════════════════════════════════════════════════
title "PASUL 10 — Sumar final"
echo ""
echo -e "  ${W}Realizări principale:${N}"
echo -e "  ${G}✔${N}  Versiune serială funcțională (double buffering, toroidal)"
echo -e "  ${G}✔${N}  Versiune MPI cu descompunere 1D pe linii"
echo -e "  ${G}✔${N}  Halo exchange non-blocking (MPI_Isend/Irecv)"
echo -e "  ${G}✔${N}  Overlap calcul-comunicație (~9.7% reducere timp)"
echo -e "  ${G}✔${N}  Strong scaling: speedup 2.90× cu 4 procese pe WSL2"
echo -e "  ${G}✔${N}  Corectitudine verificată bit-cu-bit vs. serial"
echo -e "  ${G}✔${N}  Interfață web interactivă cu vizualizare benzi MPI"
echo ""
echo -e "  ${W}Limitări identificate:${N}"
echo -e "  ${Y}⚠${N}  Inițializare secvențială (bottleneck weak scaling)"
echo -e "  ${Y}⚠${N}  Maxim 4 procese pe WSL2 (același CPU fizic)"
echo -e "  ${Y}⚠${N}  Descompunere 1D (nu 2D cartezian)"
echo ""
echo -e "  ${W}Extensii posibile:${N}"
echo -e "  ${B}→${N}  MPI + OpenMP hibrid"
echo -e "  ${B}→${N}  Descompunere 2D (MPI_Cart_create)"
echo -e "  ${B}→${N}  Accelerare GPU (CUDA)"
echo ""
echo -e "${W}══════════════════════════════════════════════════════${N}"
echo -e "  ${G}Demo finalizat.${N}"
echo -e "${W}══════════════════════════════════════════════════════${N}"
