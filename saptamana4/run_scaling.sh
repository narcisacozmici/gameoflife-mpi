#!/bin/bash

echo "============================================"
echo "  STRONG SCALING - grila fixa 5000x5000"
echo "============================================"
echo "Procese | Timp(s) | Speedup | Eficienta(%)"
echo "--------|---------|---------|-------------"

T1=""
for p in 1 2 4; do
    # Ruleaza de 3 ori si ia minimul pentru rezultat stabil
    best=99999
    for run in 1 2 3; do
        output=$(mpirun -n $p ./gol_5k 100 42 2>/dev/null | \
                 grep "Timp total" | awk '{print $3}')
        # Pastreaza minimul
        better=$(echo "$output $best" | \
                 awk '{print ($1<$2)?$1:$2}')
        best=$better
    done

    if [ "$p" -eq 1 ]; then
        T1=$best
    fi

    speedup=$(echo "$T1 $best" | awk '{printf "%.2f", $1/$2}')
    efficiency=$(echo "$speedup $p" | \
                 awk '{printf "%.1f", $1/$2*100}')
    printf "   %d    |  %s  |  %sx   |   %s%%\n" \
           $p $best $speedup $efficiency
done

echo ""
echo "============================================"
echo "  WEAK SCALING - grila creste cu p"
echo "  (fiecare proces are ~1000x1000 linii)"
echo "============================================"
echo "Procese | Grila    | Timp(s) | Eficienta(%)"
echo "--------|----------|---------|-------------"

T_weak1=""
for p in 1 2 4; do
    case $p in
        1) bin="./gol_1k" ; grid="1000x1000" ;;
        2) bin="./gol_2k" ; grid="2000x1000" ;;
        4) bin="./gol_4k" ; grid="4000x1000" ;;
    esac

    best=99999
    for run in 1 2 3; do
        output=$(mpirun -n $p $bin 100 42 2>/dev/null | \
                 grep "Timp total" | awk '{print $3}')
        better=$(echo "$output $best" | \
                 awk '{print ($1<$2)?$1:$2}')
        best=$better
    done

    if [ "$p" -eq 1 ]; then
        T_weak1=$best
    fi

    efficiency=$(echo "$T_weak1 $best" | \
                 awk '{printf "%.1f", $1/$2*100}')
    printf "   %d    | %s | %s  |   %s%%\n" \
           $p $grid $best $efficiency
done

echo ""
echo "Toate testele complete!"
