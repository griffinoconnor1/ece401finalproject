import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results/paper_mispred_table.csv")
x = np.arange(len(df), dtype=float)
x_smooth = np.linspace(0, len(df) - 1, 200) 

plt.rcParams["font.family"] = "serif"
fig, ax = plt.subplots(figsize=(6, 4.5))

series = [
    ("Gshare_Mispred_Pct", "Gshare", "-.", "o"),
    ("BiMode_Mispred_Pct", "Bi-Mode", "--", "s"),
    ("Perceptron_Mispred_Pct", "Perceptron", "-", "D"),
]

for col, name, ls, marker in series:
    y = df[col].to_numpy()
    coeffs = np.polyfit(x, np.log(y), deg=2)
    y_fit = np.exp(np.polyval(coeffs, x_smooth))

    ax.plot(x, y, color="gray", marker=marker, linestyle="none", alpha=0.55)
    ax.plot(x_smooth, y_fit, color="black", linestyle=ls, linewidth=1.6, label=f"{name} (fit)")

ax.spines["top"].set_visible(False)
ax.spines["right"].set_visible(False)

ax.set_xticks(x)
ax.set_xticklabels(df["Budget_KB"])
ax.set_ylim(0, 26)
ax.set_xlabel("Hardware Budget, Kilobytes", fontweight="bold")
ax.set_ylabel("Percent Mispredicted", fontweight="bold")

ax.legend(loc="lower left", frameon=False)
plt.tight_layout()
plt.savefig("results/figure3_trend_fit.png", dpi=200)