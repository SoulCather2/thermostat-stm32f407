"""Строит ожидаемый график работы термостата из CSV модели (test/sim_thermostat.c).
Запуск: make sim"""
import csv, sys
import matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
rows = list(csv.DictReader(open(sys.argv[1])))
t = [float(r["t_s"]) for r in rows]
T = [float(r["temp_dC"]) / 10 for r in rows]
h = [int(r["heater"]) for r in rows]
fig, (a1, a2) = plt.subplots(2, 1, figsize=(10, 5.5), sharex=True, gridspec_kw={"height_ratios": [3, 1]})
a1.plot(t, T, color="#c62828", lw=1.6, label="Температура")
a1.axhline(26.0, color="k", lw=0.8, ls="--", label="Уставка 26.0 °C")
a1.axhspan(25.5, 26.5, color="#90caf9", alpha=0.35, label="Петля гистерезиса AUTO (H = 1.0 °C)")
a1.axhline(23.5, color="#2e7d32", lw=0.8, ls=":", label="Порог включения ECO 23.5 °C")
for x, name in [(0, "AUTO"), (120, "ECO"), (240, "CONT"), (300, "OFF")]:
    a1.axvline(x, color="grey", lw=0.6); a1.text(x + 3, 41, name, fontsize=10, fontweight="bold")
a1.set_ylabel("T, °C"); a1.set_ylim(21, 43); a1.grid(alpha=0.3); a1.legend(loc="center left", fontsize=8)
a2.step(t, h, where="post", color="#e53935"); a2.set_yticks([0, 1]); a2.set_yticklabels(["OFF", "ON"])
a2.set_ylabel("Нагрев (PE9)"); a2.set_xlabel("t, с"); a2.grid(alpha=0.3)
fig.suptitle("Модель: работа термостата в режимах AUTO → ECO → CONT → OFF")
fig.tight_layout(); fig.savefig(sys.argv[2], dpi=150)
