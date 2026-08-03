# Opening leoHybrid in OMNeT++ 6.x on Windows

This copy is cleaned for a fresh machine. Removed from the old zip:

- `out/`, all `.o` files, and the Linux ELF binaries (`leoHybrid`, `leoHybrid_dbg`)
  — these were compiled for Linux/clang and are useless (and confusing) on Windows.
- The whole `.metadata/` folder — that was your old Eclipse **workspace**, not part
  of the project. It should never travel with a project.
- `.settings/` and the generated `Makefile`s — the IDE regenerates these for Windows.
- `ClusterMessages_m.cc/.h` — auto-generated from `ClusterMessages.msg`; regenerated
  on build.
- **The INET dependency.** The fixed model uses no INET modules, so `inet4.5` was
  removed from the project references. You do **not** need INET in your workspace.

## Import (recommended path)

1. Unzip somewhere **without spaces or accents** in the path, e.g. `C:\omnetpp-work\`.
   Do **not** put it inside the OMNeT++ install folder's `samples` — a normal
   workspace folder is cleaner.
2. Launch the OMNeT++ IDE (run `mingwenv.cmd` from your OMNeT++ folder first if the
   IDE isn't already on your Start menu, then `omnetpp`).
3. **File ▸ Import… ▸ General ▸ Existing Projects into Workspace ▸ Next**.
4. **Select root directory ▸ Browse…** → pick the unzipped `leoHybrid` folder.
5. Make sure `leoHybrid` is ticked. Leave **"Copy projects into workspace"** unticked
   if it's already in your workspace folder; tick it otherwise. **Finish**.
6. **Project ▸ Clean… ▸ Clean all**. This regenerates the Windows Makefiles, runs the
   message compiler on `ClusterMessages.msg`, and builds `leoHybrid.exe`.

If the C++ indexer shows red marks right after import but the build succeeds, ignore
them — right-click the project ▸ **Index ▸ Rebuild** clears them.

## If import gives you any trouble (fallback path)

Create the project fresh and drop the files in — this sidesteps every cross-platform
descriptor issue:

1. **File ▸ New ▸ OMNeT++ Project…**, name it `leoHybrid`, choose **Empty project**
   with a `src` folder, Finish.
2. In Windows Explorer, copy the contents of this `src/` into the new project's `src/`,
   and this `simulations/` into a new `simulations/` folder in the project.
3. **Project ▸ Properties ▸ OMNeT++ ▸ NED Source Folders** → tick both `src` and
   `simulations`.
4. **Project ▸ Clean all**.

## Run

1. In **Project Explorer**, open `simulations/omnetpp.ini`.
2. Click the green **Run** arrow. When asked, pick the executable `leoHybrid`.
3. In the run dialog, set **Config name** to `Baseline` (not `General`), **OK**.
4. Qtenv opens. Press **Run** (the fast-forward button) and let it reach 3600s.

Terminal alternative (from the `simulations` folder, inside `mingwenv`):

```
../src/leoHybrid.exe -u Cmdenv -c Baseline -n "src;simulations" omnetpp.ini
```

Note the Windows NED path separator is **`;`**, not `:` like on Linux.

## Getting the charts (Windows)

From the `simulations` folder inside the `mingwenv` shell:

```
opp_scavetool export -o results/all.csv -F CSV-R results/*.sca results/*.vec
python make_charts.py
```

OMNeT++ on Windows bundles Python; if `pandas`/`matplotlib` are missing:
`python -m pip install pandas matplotlib`.

Or stay in the IDE: right-click `results/` ▸ **New ▸ Analysis File (.anf)**, then in
**Browse Data** filter by `globalAvgDelay`, `domainAvgDelay`, `migration:vector`,
select them and choose **Plot**.

## Confirm it worked

After running `Baseline`, open `results/Baseline-0.sca`. It should contain many
`scalar` and `statistic` lines (e.g. `statistic ... migration:count`). If the file is
tiny and has none, the run didn't emit — check that Config name was `Baseline` and the
build actually recompiled.
