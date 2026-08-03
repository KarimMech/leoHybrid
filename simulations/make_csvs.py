#!/usr/bin/env python3
import os, pandas as pd

df = pd.read_csv("results/all.csv")
os.makedirs("results/excel", exist_ok=True)
scalars = df[df["type"]=="scalar"]; vectors = df[df["type"]=="vector"]; stats = df[df["type"]=="statistic"]

def series(row):
    return [float(x) for x in str(row["vectime"]).split()], [float(x) for x in str(row["vecvalue"]).split()]

cols=[c for c in ["module","name","count","mean","stddev","min","max"] if c in stats.columns]
stats[cols].sort_values(["module","name"]).to_csv("results/excel/1_Summary.csv", index=False)

cols=[c for c in ["module","name","value"] if c in scalars.columns]
scalars[cols].sort_values(["module","name"]).to_csv("results/excel/2_Scalars.csv", index=False)

g = vectors[vectors["name"].str.contains("globalAvgDelay", na=False)]
if not g.empty:
    t,v = series(g.iloc[0])
    pd.DataFrame({"time_s":t,"globalAvgDelay_ms":[x*1000 for x in v]}).to_csv("results/excel/3_GlobalDelay.csv", index=False)

dd = vectors[vectors["name"].str.contains("domainAvgDelay", na=False)]
if not dd.empty:
    frames=[]
    for _,row in dd.iterrows():
        t,v = series(row)
        mod = row["module"].split(".")[-1]
        frames.append(pd.DataFrame({"time_s":t, f"{mod}_delay_ms":[x*1000 for x in v]}).set_index("time_s"))
    pd.concat(frames,axis=1).sort_index().reset_index().to_csv("results/excel/4_DomainDelay.csv", index=False)

mg = vectors[vectors["name"].str.contains("migration:vector", na=False)]
if not mg.empty:
    t,v = series(mg.iloc[0])
    pd.DataFrame({"time_s":t,"migration_no":range(1,len(t)+1)}).to_csv("results/excel/5_Migrations.csv", index=False)

print("Wrote CSVs to", os.path.abspath("results/excel"))
