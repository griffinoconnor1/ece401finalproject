import pandas as pd
import matplotlib.pyplot as plt

df = pd.read_csv("results/paper_mispred_table.csv")
x = range(len(df))

plt.rcParams["font.family"] = "serif"
fig, ax = plt.subplots(figsize=(6, 4.5))

ax.plot(x, df["Gshare_Mispred_Pct"], "k-.o", label="Gshare")
ax.plot(x, df["BiMode_Mispred_Pct"], "k--s", label="Bi-Mode")
ax.plot(x, df["Perceptron_Mispred_Pct"], "k-D", label="Perceptron")

ax.spines["top"].set_visible(False)
ax.spines["right"].set_visible(False)

ax.set_xticks(x)
ax.set_xticklabels(df["Budget_KB"])
ax.set_ylim(0, 26)
ax.set_xlabel("Hardware Budget, Kilobytes", fontweight="bold")
ax.set_ylabel("Percent Mispredicted", fontweight="bold")

ax.legend(loc="lower left", frameon=False)
plt.tight_layout()
plt.savefig("results/figure3_reproduction.png", dpi=200)