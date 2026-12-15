"""Draw the README charts from the CSV files written by the C++ chart_data program.

Usage (from the repository root):
    ./build/chart_data results            # 1. C++ computes the numbers
    python3 scripts/make_charts.py        # 2. Python draws the charts

Reads  results/asia_options.csv and results/convergence.csv
Writes docs/img/carry_vs_call_put.png
       docs/img/early_exercise_premium.png
       docs/img/binomial_convergence.png
"""

import argparse
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # draw to files, no window needed
import matplotlib.pyplot as plt
from matplotlib.patches import Patch

# Colors and text styles shared by all charts.
BLUE, ORANGE, GREY = "#257de0", "#f47230", "#b3b3b3"
INK, INK2, GRID = "#191919", "#666666", "#e6e6e6"

plt.rcParams.update({
    "font.size": 11,
    "axes.edgecolor": GRID,
    "axes.labelcolor": INK2,
    "xtick.color": INK2,
    "ytick.color": INK2,
    "axes.titlecolor": INK,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "figure.dpi": 150,
})

# Shorter display names for the chart labels.
SHORT_NAMES = {
    "Malayan Banking (Maybank)": "Maybank",
    "Bank Central Asia": "BCA",
    "Telkom Indonesia": "Telkom",
    "Tencent Holdings": "Tencent",
    "HSBC Holdings": "HSBC",
    "Samsung Electronics": "Samsung",
    "FPT Corporation": "FPT",
    "BDO Unibank": "BDO",
    "DBS Group": "DBS",
}

# Label offsets (in points) that keep tickers from overlapping in the scatter.
LABEL_OFFSETS = {
    "BBCA.JK": (-58, 4), "FPT": (6, -12), "VCB": (-4, 8), "ALI.PS": (6, -12),
    "0700.HK": (6, 2), "BDO.PS": (-62, -2), "1155.KL": (6, -12), "D05.SI": (-24, -15),
    "PTT.BK": (-12, 8), "TLKM.JK": (6, -12), "005930.KS": (6, -10), "000660.KS": (6, -8),
}


def read_csv(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))


def label(row):
    return f'{SHORT_NAMES.get(row["name"], row["name"])} ({row["market"]})'


def title(ax, text, subtitle=None):
    ax.set_title(text, loc="left", fontsize=13, fontweight="bold", pad=24)
    if subtitle:
        ax.text(0, 1.025, subtitle, transform=ax.transAxes, fontsize=9.5, color=INK2)


def chart_carry(rows, out):
    """Finding 1: call/put ratio against r - q."""
    fig, ax = plt.subplots(figsize=(8, 5))
    ax.grid(color=GRID, lw=0.8)
    ax.set_axisbelow(True)
    ax.axhline(1, color=INK2, lw=1, ls=(0, (4, 3)))
    ax.axvline(0, color=INK2, lw=1, ls=(0, (4, 3)))

    xs = [float(r["carry"]) * 100 for r in rows]
    ys = [float(r["call_put_ratio"]) for r in rows]
    ax.scatter(xs, ys, s=60, color=BLUE, edgecolor="white", linewidth=2, zorder=3)
    for r, x, y in zip(rows, xs, ys):
        dx, dy = LABEL_OFFSETS.get(r["ticker"], (6, -4))
        ax.annotate(label(r), (x, y), xytext=(dx, dy), textcoords="offset points",
                    fontsize=8.5, color=INK)

    ax.set_xlabel("Interest rate minus dividend yield, r − q (percentage points)")
    ax.set_ylabel("Call price ÷ put price")
    title(ax, "Calls cost more than puts exactly when r > q",
          "3-month at-the-money options, 16 stocks in 8 Asian markets (illustrative inputs)")
    ax.set_xlim(min(xs) - 0.8, max(xs) + 1.5)
    ax.set_ylim(min(ys) - 0.05, max(ys) + 0.05)
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)


def chart_early_exercise(rows, out):
    """Finding 2: early-exercise premium of the American put."""
    rows = sorted(rows, key=lambda r: float(r["early_exercise_premium"]))
    vals = [float(r["early_exercise_premium"]) * 100 for r in rows]
    colors = [ORANGE if float(r["carry"]) > 0 else GREY for r in rows]

    fig, ax = plt.subplots(figsize=(8, 5.6))
    ax.grid(axis="x", color=GRID, lw=0.8)
    ax.set_axisbelow(True)
    bars = ax.barh([label(r) for r in rows], vals, color=colors, height=0.62,
                   edgecolor="white", linewidth=2)
    for bar, v in zip(bars, vals):
        ax.text(v + 0.03, bar.get_y() + bar.get_height() / 2, f"{v:.2f}%",
                va="center", fontsize=8.5, color=INK)

    ax.tick_params(axis="y", length=0, labelsize=9, labelcolor=INK)
    ax.set_xlabel("Extra value of an American put over a European put (% of put price)")
    title(ax, "Early exercise gains value as rates rise above dividends",
          "3-month at-the-money puts, both priced on an 800-step binomial tree (illustrative inputs)")
    ax.legend(handles=[Patch(color=ORANGE, label="rate above dividend yield (r > q)"),
                       Patch(color=GREY, label="rate at or below dividend yield (r ≤ q)")],
              frameon=False, loc="lower right", fontsize=9)
    ax.set_xlim(0, max(vals) * 1.18)
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)


def chart_convergence(rows, out):
    """Method check: binomial error against number of steps, log-log."""
    n = [int(r["steps"]) for r in rows]
    err = [float(r["abs_error"]) for r in rows]

    fig, ax = plt.subplots(figsize=(8, 4.6))
    ax.grid(color=GRID, lw=0.8)
    ax.set_axisbelow(True)
    ax.loglog(n, err, color=BLUE, lw=2, marker="o", ms=7, mec="white", mew=2)
    ax.annotate(f"error {err[-1]:.1e} at N = {n[-1]:,}", (n[-1], err[-1]),
                xytext=(-175, -3), textcoords="offset points", fontsize=9, color=INK)

    ax.set_xlabel("Number of tree steps N")
    ax.set_ylabel("|binomial price − Black-Scholes|")
    title(ax, "The binomial tree converges to Black-Scholes at rate 1/N",
          "Error halves each time N doubles (at-the-money call, S = K = 100, r = 5%, σ = 20%, T = 1)")
    fig.tight_layout()
    fig.savefig(out)
    plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--results", default="results", help="folder with chart_data CSVs")
    parser.add_argument("--out", default="docs/img", help="folder to write PNG charts to")
    args = parser.parse_args()

    results, out = Path(args.results), Path(args.out)
    out.mkdir(parents=True, exist_ok=True)

    asia = read_csv(results / "asia_options.csv")
    conv = read_csv(results / "convergence.csv")

    chart_carry(asia, out / "carry_vs_call_put.png")
    chart_early_exercise(asia, out / "early_exercise_premium.png")
    chart_convergence(conv, out / "binomial_convergence.png")
    print(f"Wrote 3 charts to {out}/")


if __name__ == "__main__":
    main()
