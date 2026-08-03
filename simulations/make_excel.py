#!/usr/bin/env python3
import os, sys
import pandas as pd

CSV = "results/all.csv"
OUT = "results/leoHybrid_results.xlsx"

if not os.path.exists(CSV):
    sys.exit(f"{CSV} not found. Run the opp_scavetool export first.")

df = pd.read_csv(CSV)
scalars = df[df["type"] == "scalar"].copy()
vectors = df[df["type"] == "vector"].copy()
stats   = df[df["type"] == "statistic"].copy()

def vec_series(row):
    t = [float(x) for x in str(row["vectime"]).split()]
    v = [float(x) for x in str(row["vecvalue"]).split()]
    return t, v

with pd.ExcelWriter(OUT, engine="openpyxl") as xl:
    if not stats.empty:
        cols = [c for c in ["module","name","count","mean","stddev","min","max"] if c in stats.columns]
        stats[cols].sort_values(["module","name"]).to_excel(xl, sheet_name="Summary", index=False)

    if not scalars.empty:
        cols = [c for c in ["module","name","value"] if c in scalars.columns]
        scalars[cols].sort_values(["module","name"]).to_excel(xl, sheet_name="Scalars", index=False)

    g = vectors[vectors["name"].str.contains("globalAvgDelay", na=False)]
    if not g.empty:
        t, v = vec_series(g.iloc[0])
        pd.DataFrame({"time_s": t, "globalAvgDelay_ms": [x*1000 for x in v]}).to_excel(
            xl, sheet_name="GlobalDelay", index=False)

    dd = vectors[vectors["name"].str.contains("domainAvgDelay", na=False)]
    if not dd.empty:
        frames = []
        for _, row in dd.iterrows():
            t, v = vec_series(row)
            mod = row["module"].split(".")[-1]
            frames.append(pd.DataFrame({"time_s": t, f"{mod}_delay_ms": [x*1000 for x in v]}).set_index("time_s"))
        pd.concat(frames, axis=1).sort_index().reset_index().to_excel(
            xl, sheet_name="DomainDelay", index=False)

    mg = vectors[vectors["name"].str.contains("migration:vector", na=False)]
    if not mg.empty:
        t, v = vec_series(mg.iloc[0])
        pd.DataFrame({"time_s": t, "migration_no": list(range(1, len(t)+1))}).to_excel(
            xl, sheet_name="Migrations", index=False)

print("Wrote", os.path.abspath(OUT))
