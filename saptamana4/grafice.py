import matplotlib
matplotlib.use('Agg')  # fara display, salvam direct in fisier
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np

# ── Date colectate ──────────────────────────────────────────
procese       = [1, 2, 4]

# Strong scaling (5000x5000)
timp_strong   = [35.74, 20.57, 13.85]
speedup       = [1.00,  1.74,  2.58]
eficienta     = [100.0, 87.0,  64.5]

# Weak scaling
timp_weak     = [1.42,  3.42,  8.89]
efic_weak     = [100.0, 41.4,  15.9]

# Calcul vs comunicatie (p=4, 5000x5000, din output overlap)
calc_pct      = 95.2
comm_pct      = 4.0
rest_pct      = 100.0 - calc_pct - comm_pct

# Baseline serial
t_serial_5k   = 40.17   # gol_serial_v2, 5000x5000

# ── Culori consistente ───────────────────────────────────────
C_BLUE   = '#1f77b4'
C_ORANGE = '#ff7f0e'
C_GREEN  = '#2ca02c'
C_RED    = '#d62728'
C_GRAY   = '#7f7f7f'

fig, axes = plt.subplots(2, 3, figsize=(16, 10))
fig.suptitle('Conway\'s Game of Life — Analiza Performantei MPI\n'
             'Platforma: WSL2 / Ubuntu 24.04 / OpenMPI 4.1.6',
             fontsize=13, fontweight='bold', y=0.98)

# ── 1. Strong Scaling: Timp ─────────────────────────────────
ax = axes[0, 0]
ax.plot(procese, timp_strong, 'o-', color=C_BLUE,
        linewidth=2.5, markersize=9, label='MPI (overlap)')
# Linie ideala
t_ideal = [timp_strong[0] / p for p in procese]
ax.plot(procese, t_ideal, '--', color=C_GRAY,
        linewidth=1.5, alpha=0.7, label='Ideal (T/p)')
# Baseline serial
ax.axhline(y=t_serial_5k, color=C_RED, linestyle=':',
           linewidth=1.5, alpha=0.8, label=f'Serial: {t_serial_5k}s')
for p, t in zip(procese, timp_strong):
    ax.annotate(f'{t:.2f}s', (p, t),
                textcoords='offset points', xytext=(8, 5),
                fontsize=9, color=C_BLUE, fontweight='bold')
ax.set_xlabel('Numar procese MPI', fontsize=11)
ax.set_ylabel('Timp total (secunde)', fontsize=11)
ax.set_title('Strong Scaling — Timp de Executie\n(grila 5000×5000, 100 generatii)',
             fontsize=10)
ax.set_xticks(procese)
ax.legend(fontsize=9)
ax.grid(True, alpha=0.3)
ax.set_ylim(0, t_serial_5k * 1.15)

# ── 2. Strong Scaling: Speedup ──────────────────────────────
ax = axes[0, 1]
ax.plot(procese, speedup, 's-', color=C_ORANGE,
        linewidth=2.5, markersize=9, label='Speedup real')
ax.plot(procese, procese, '--', color=C_GRAY,
        linewidth=1.5, alpha=0.7, label='Speedup ideal')
for p, s in zip(procese, speedup):
    ax.annotate(f'{s:.2f}x', (p, s),
                textcoords='offset points', xytext=(8, -12),
                fontsize=9, color=C_ORANGE, fontweight='bold')
ax.fill_between(procese, speedup, procese,
                alpha=0.08, color=C_GRAY,
                label='Pierdere eficienta')
ax.set_xlabel('Numar procese MPI', fontsize=11)
ax.set_ylabel('Speedup', fontsize=11)
ax.set_title('Strong Scaling — Speedup\n(fata de varianta seriala)',
             fontsize=10)
ax.set_xticks(procese)
ax.legend(fontsize=9)
ax.grid(True, alpha=0.3)
ax.set_ylim(0, 4.5)

# ── 3. Strong Scaling: Eficienta ────────────────────────────
ax = axes[0, 2]
bars = ax.bar(procese, eficienta, color=[C_GREEN, C_ORANGE, C_RED],
              width=0.6, edgecolor='white', linewidth=1.5)
ax.axhline(y=80, color=C_GRAY, linestyle='--',
           linewidth=1.2, alpha=0.6, label='Prag 80%')
for bar, e in zip(bars, eficienta):
    ax.text(bar.get_x() + bar.get_width()/2,
            bar.get_height() + 1.5,
            f'{e:.1f}%', ha='center', va='bottom',
            fontsize=11, fontweight='bold')
ax.set_xlabel('Numar procese MPI', fontsize=11)
ax.set_ylabel('Eficienta (%)', fontsize=11)
ax.set_title('Strong Scaling — Eficienta Paralela\n(E = Speedup / p × 100)',
             fontsize=10)
ax.set_xticks(procese)
ax.set_ylim(0, 115)
ax.legend(fontsize=9)
ax.grid(True, alpha=0.3, axis='y')

# ── 4. Weak Scaling ─────────────────────────────────────────
ax = axes[1, 0]
ax.plot(procese, timp_weak, 'D-', color=C_BLUE,
        linewidth=2.5, markersize=9, label='Timp real')
ax.axhline(y=timp_weak[0], color=C_GRAY, linestyle='--',
           linewidth=1.5, alpha=0.7, label=f'Ideal: {timp_weak[0]:.2f}s')
for p, t in zip(procese, timp_weak):
    ax.annotate(f'{t:.2f}s', (p, t),
                textcoords='offset points', xytext=(8, 5),
                fontsize=9, color=C_BLUE, fontweight='bold')
labels_weak = ['1000×1000\n(p=1)', '2000×1000\n(p=2)',
               '4000×1000\n(p=4)']
ax.set_xticks(procese)
ax.set_xticklabels(labels_weak, fontsize=8)
ax.set_ylabel('Timp total (secunde)', fontsize=11)
ax.set_title('Weak Scaling — Timp de Executie\n'
             '(grila creste proportional cu p)',
             fontsize=10)
ax.legend(fontsize=9)
ax.grid(True, alpha=0.3)

# ── 5. Weak Scaling: Eficienta ──────────────────────────────
ax = axes[1, 1]
ax.bar(procese, efic_weak,
       color=[C_GREEN, C_ORANGE, C_RED],
       width=0.6, edgecolor='white', linewidth=1.5)
ax.axhline(y=70, color=C_GRAY, linestyle='--',
           linewidth=1.2, alpha=0.6, label='Prag 70%')
for p, e in zip(procese, efic_weak):
    ax.text(p, e + 1.5, f'{e:.1f}%',
            ha='center', va='bottom',
            fontsize=11, fontweight='bold')
ax.set_xticks(procese)
ax.set_xticklabels(labels_weak, fontsize=8)
ax.set_ylabel('Eficienta weak scaling (%)', fontsize=11)
ax.set_title('Weak Scaling — Eficienta\n'
             '(ideal = 100% indiferent de p)',
             fontsize=10)
ax.set_ylim(0, 115)
ax.legend(fontsize=9)
ax.grid(True, alpha=0.3, axis='y')
ax.text(2.5, 25,
        'Valori mici datorate\nWSL2 (nu cluster real)\nOverhead init_scatter\ncrescator cu p',
        fontsize=8, color=C_GRAY, ha='center',
        bbox=dict(boxstyle='round', facecolor='wheat', alpha=0.4))

# ── 6. Calcul vs Comunicatie (pie chart) ────────────────────
ax = axes[1, 2]
sizes  = [calc_pct, comm_pct, rest_pct]
labels = [f'Calcul\n{calc_pct:.1f}%',
          f'Comunicatie MPI\n{comm_pct:.1f}%',
          f'Overhead\n{rest_pct:.1f}%']
colors = [C_BLUE, C_RED, C_GRAY]
explode = (0.03, 0.08, 0.03)
wedges, texts, autotexts = ax.pie(
    sizes, labels=labels, colors=colors,
    explode=explode, autopct='%1.1f%%',
    startangle=90, textprops={'fontsize': 9})
for at in autotexts:
    at.set_fontweight('bold')
ax.set_title('Raport Calcul vs Comunicatie\n'
             '(p=4, grila 5000×5000, overlap ON)',
             fontsize=10)

# ── Layout si salvare ────────────────────────────────────────
plt.tight_layout(rect=[0, 0, 1, 0.96])
plt.savefig('grafice_performanta.png', dpi=150,
            bbox_inches='tight', facecolor='white')
print("Grafic salvat: grafice_performanta.png")

# ── Tabel sumar in terminal ──────────────────────────────────
print("\n" + "="*55)
print("  SUMAR REZULTATE FINALE")
print("="*55)
print(f"  {'Config':<22} {'Timp':>8} {'Speedup':>9} {'Efic':>8}")
print("-"*55)
print(f"  {'Serial 5000x5000':<22} {'40.17s':>8} {'1.00x':>9} {'100%':>8}")
for p, t, s, e in zip(procese, timp_strong, speedup, eficienta):
    cfg = f'MPI p={p} (overlap)'
    print(f"  {cfg:<22} {t:>7.2f}s {s:>8.2f}x {e:>7.1f}%")
print("="*55)
print(f"  Raport calcul/comunicatie (p=4): "
      f"{calc_pct:.1f}% / {comm_pct:.1f}%")
print(f"  Cel mai bun speedup: 2.58x (p=4)")
print(f"  Reducere timp: 40.17s → 13.85s (-65.5%)")
print("="*55)
