import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np

# ── Datele tale reale din referat ──
procese      = [1, 2, 4]
timpi_strong = [35.74, 20.57, 13.85]   # secunde, grila 5000x5000, 100 gen
serial_ref   = 40.17

# ── Calcule ──
speedup    = [serial_ref / t for t in timpi_strong]
eficienta  = [s / p * 100 for s, p in zip(speedup, procese)]

timpi_weak = [1.42, 3.42, 8.89]        # weak scaling
ef_weak    = [timpi_weak[0] / t * 100 for t in timpi_weak]

fig, axes = plt.subplots(2, 3, figsize=(16, 9))
fig.patch.set_facecolor('#0a0f1a')
for ax in axes.flat:
    ax.set_facecolor('#0d1b2a')
    ax.tick_params(colors='#8ab4c8')
    ax.xaxis.label.set_color('#8ab4c8')
    ax.yaxis.label.set_color('#8ab4c8')
    ax.title.set_color('#00d4ff')
    for spine in ax.spines.values():
        spine.set_edgecolor('#1a3a4a')

# 1. Strong scaling - timp
ax = axes[0,0]
ax.plot(procese, timpi_strong, 'o-', color='#00d4ff', lw=2, ms=8, label='MPI (overlap ON)')
ideal = [timpi_strong[0] / p for p in procese]
ax.plot(procese, ideal, '--', color='#3a6070', lw=1.5, label='Ideal')
ax.axhline(serial_ref, color='#ff6b35', lw=1, ls=':', label=f'Serial: {serial_ref}s')
for p, t in zip(procese, timpi_strong):
    ax.annotate(f'{t}s', (p, t), textcoords='offset points',
                xytext=(8, 4), color='#00ff88', fontsize=9)
ax.set_title('Strong Scaling — Timp Execuție')
ax.set_xlabel('Număr procese MPI')
ax.set_ylabel('Timp total (secunde)')
ax.legend(facecolor='#0d1b2a', edgecolor='#1a3a4a', labelcolor='#8ab4c8')
ax.set_xticks(procese)

# 2. Speedup
ax = axes[0,1]
ax.plot(procese, speedup, 'o-', color='#00ff88', lw=2, ms=8, label='Speedup real')
ax.plot(procese, procese, '--', color='#3a6070', lw=1.5, label='Ideal liniar')
for p, s in zip(procese, speedup):
    ax.annotate(f'{s:.2f}×', (p, s), textcoords='offset points',
                xytext=(8, 4), color='#00d4ff', fontsize=9)
ax.set_title('Strong Scaling — Speedup')
ax.set_xlabel('Număr procese MPI')
ax.set_ylabel('Speedup față de serial')
ax.legend(facecolor='#0d1b2a', edgecolor='#1a3a4a', labelcolor='#8ab4c8')
ax.set_xticks(procese)

# 3. Eficienta strong
ax = axes[0,2]
culori = ['#00ff88' if e >= 80 else '#ffaa00' if e >= 60 else '#ff4455' for e in eficienta]
bars = ax.bar(procese, eficienta, color=culori, width=0.5, edgecolor='#1a3a4a')
ax.axhline(80, color='#ffaa00', lw=1, ls='--', label='Prag 80%')
for bar, e in zip(bars, eficienta):
    ax.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1,
            f'{e:.1f}%', ha='center', color='white', fontsize=10, fontweight='bold')
ax.set_title('Strong Scaling — Eficiență Paralelă')
ax.set_xlabel('Număr procese MPI')
ax.set_ylabel('Eficiență (%)')
ax.set_ylim(0, 115)
ax.legend(facecolor='#0d1b2a', edgecolor='#1a3a4a', labelcolor='#8ab4c8')
ax.set_xticks(procese)

# 4. Weak scaling - timp
ax = axes[1,0]
grile = ['1000×1000\n(p=1)', '2000×1000\n(p=2)', '4000×1000\n(p=4)']
ax.plot([1,2,4], timpi_weak, 'o-', color='#ff6b35', lw=2, ms=8, label='Timp real')
ax.axhline(timpi_weak[0], color='#3a6070', lw=1.5, ls='--', label=f'Ideal: {timpi_weak[0]}s')
for p, t in zip([1,2,4], timpi_weak):
    ax.annotate(f'{t}s', (p, t), textcoords='offset points',
                xytext=(8, 4), color='#ffaa00', fontsize=9)
ax.set_title('Weak Scaling — Timp Execuție')
ax.set_xlabel('Număr procese MPI')
ax.set_ylabel('Timp total (secunde)')
ax.set_xticks([1,2,4])
ax.set_xticklabels(grile)
ax.legend(facecolor='#0d1b2a', edgecolor='#1a3a4a', labelcolor='#8ab4c8')

# 5. Weak scaling - eficienta
ax = axes[1,1]
culori_w = ['#00ff88', '#ffaa00', '#ff4455']
bars = ax.bar([1,2,4], ef_weak, color=culori_w, width=0.5, edgecolor='#1a3a4a')
ax.axhline(70, color='#ffaa00', lw=1, ls='--', label='Prag 70%')
for bar, e in zip(bars, ef_weak):
    ax.text(bar.get_x() + bar.get_width()/2, bar.get_height() + 1,
            f'{e:.1f}%', ha='center', color='white', fontsize=10, fontweight='bold')
ax.set_title('Weak Scaling — Eficiență')
ax.set_xlabel('Număr procese MPI')
ax.set_ylabel('Eficiență weak scaling (%)')
ax.set_ylim(0, 120)
ax.set_xticks([1,2,4])
ax.set_xticklabels(grile)
ax.legend(facecolor='#0d1b2a', edgecolor='#1a3a4a', labelcolor='#8ab4c8')

# 6. Calcul vs Comunicatie
ax = axes[1,2]
calc_pct = 95.2
comm_pct = 4.0
over_pct = 100 - calc_pct - comm_pct
wedges, texts, autotexts = ax.pie(
    [calc_pct, comm_pct, over_pct],
    labels=['Calcul', 'Comunicație', 'Overhead MPI'],
    colors=['#00d4ff', '#ff6b35', '#ffaa00'],
    autopct='%1.1f%%', startangle=90,
    textprops={'color': '#8ab4c8'},
    wedgeprops={'edgecolor': '#0a0f1a', 'linewidth': 2}
)
for at in autotexts:
    at.set_color('white'); at.set_fontweight('bold')
ax.set_title('Raport Calcul / Comunicație\n(p=4, grilă 5000×5000)')

fig.suptitle("Conway's Game of Life — Analiza Performanței MPI\nPlatforma: WSL2 / Ubuntu 24.04 / OpenMPI 4.1.6",
             color='#00d4ff', fontsize=13, fontweight='bold', y=0.98)

plt.tight_layout()
plt.savefig('/tmp/grafice_mpi.png', dpi=150, bbox_inches='tight',
            facecolor='#0a0f1a')
print("Grafice salvate la: /tmp/grafice_mpi.png")
plt.show()
