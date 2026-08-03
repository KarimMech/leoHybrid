#!/usr/bin/env python3
"""
make_charts.py - turn OMNeT++ results into figures you can put in a report.

Usage (from the simulations/ folder, after a run):
    opp_scavetool export -o results/all.csv -F CSV-R results/*.sca results/*.vec
    python3 make_charts.py

Requires: pandas, matplotlib  (pip3 install pandas matplotlib)
"""

import os
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

CSV = "results/all.csv"
OUT = "figures"
os.makedirs(OUT, exist_ok=True)

df = pd.read_csv(CSV)

vectors = df[df["type"] == "vector"].copy()
scalars = df[df["type"] == "scalar"].copy()
stats   = df[df["type"] == "statistic"].copy()


def vec(name_contains, module_contains=None):
    """Return (time, value) arrays for the first matching vector."""
    m = vectors[vectors["name"].str.contains(name_contains, na=False)]
    if module_contains:
        m = m[m["module"].str.contains(module_contains, na=False)]
    if m.empty:
        return None, None
    row = m.iloc[0]
    t = [float(x) for x in str(row["vectime"]).split()]
    v = [float(x) for x in str(row["vecvalue"]).split()]
    return t, v


# ---- 1. Constellation-wide delay over time --------------------------------
t, v = vec("globalAvgDelay")
if t:
    plt.figure(figsize=(9, 4))
    plt.plot(t, [x * 1000 for x in v], linewidth=1.6)
    plt.axhline(50, color="crimson", linestyle="--", label="50 ms SLA")
    plt.xlabel("Simulation time (s)")
    plt.ylabel("Average control-plane delay (ms)")
    plt.title("Constellation-wide average delay")
    plt.legend()
    plt.grid(alpha=.3)
    plt.tight_layout()
    plt.savefig(f"{OUT}/global_delay.png", dpi=150)
    plt.close()

# ---- 2. Per-domain delay ---------------------------------------------------
dom = vectors[vectors["name"].str.contains("domainAvgDelay", na=False)]
if not dom.empty:
    plt.figure(figsize=(9, 5))
    for _, row in dom.iterrows():
        t = [float(x) for x in str(row["vectime"]).split()]
        v = [float(x) * 1000 for x in str(row["vecvalue"]).split()]
        label = row["module"].split(".")[-1]
        plt.plot(t, v, linewidth=1.0, alpha=.8, label=label)
    plt.axhline(50, color="crimson", linestyle="--")
    plt.xlabel("Simulation time (s)")
    plt.ylabel("Average delay (ms)")
    plt.title("Per-domain average delay")
    plt.legend(ncol=5, fontsize=7)
    plt.grid(alpha=.3)
    plt.tight_layout()
    plt.savefig(f"{OUT}/domain_delay.png", dpi=150)
    plt.close()

# ---- 3. Cumulative controller migrations -----------------------------------
t, v = vec("migration:vector")
if t:
    cum = list(range(1, len(t) + 1))
    plt.figure(figsize=(9, 4))
    plt.step(t, cum, where="post", linewidth=1.8)
    plt.xlabel("Simulation time (s)")
    plt.ylabel("Cumulative migrations")
    plt.title("Controller migrations triggered by the GEO controller")
    plt.grid(alpha=.3)
    plt.tight_layout()
    plt.savefig(f"{OUT}/migrations.png", dpi=150)
    plt.close()

# ---- 4. Domains over SLA ----------------------------------------------------
t, v = vec("domainsOverThreshold")
if t:
    plt.figure(figsize=(9, 4))
    plt.step(t, v, where="post", linewidth=1.5, color="darkorange")
    plt.xlabel("Simulation time (s)")
    plt.ylabel("Domains exceeding SLA")
    plt.title("Domains over threshold at each reassessment")
    plt.grid(alpha=.3)
    plt.tight_layout()
    plt.savefig(f"{OUT}/domains_over_sla.png", dpi=150)
    plt.close()

# ---- 5. Summary table -------------------------------------------------------
summary = stats[stats["name"].str.contains(
    "globalAvgDelay|domainAvgDelay|migration|reportsReceived", na=False)]
if not summary.empty:
    cols = [c for c in ["module", "name", "count", "mean", "max"] if c in summary.columns]
    summary[cols].to_csv(f"{OUT}/summary.csv", index=False)

print("Figures written to", os.path.abspath(OUT))
