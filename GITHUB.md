# Putting leoHybrid on GitHub and pulling it back

## What gets committed vs ignored

**Committed** (the portable project — this is all a fresh machine needs):
`src/`, `simulations/omnetpp.ini`, `simulations/make_charts.py`, `.project`,
`.nedfolders`, `.oppbuildspec`, `.oppfeaturestate`, `.gitignore`, the `.md` guides.

**Ignored** (`.gitignore` handles these — never commit them):
`out/`, `*.o`, generated `*_m.cc/_m.h`, the `Makefile`, the compiled
`leoHybrid` / `leoHybrid.exe` binaries, `simulations/results/*`, and Eclipse
local state (`.metadata/`, `.settings/`, `.cproject`).

Reason: those are machine- and OS-specific. If you commit a Linux `out/` folder
and clone it on Windows, the build breaks. Committing only sources means every
machine regenerates its own correct build with **Project ▸ Clean all**.

## First-time push (run once, from the project folder)

Open the OMNeT++ **mingwenv** shell (or Git Bash / PowerShell with git installed),
`cd` into the `leoHybrid` folder, then:

```
git init
git add .
git commit -m "leoHybrid: LEO SDN control-plane simulation"
git branch -M main
```

Create an empty repo on github.com (no README, no .gitignore — you already have one),
copy its URL, then:

```
git remote add origin https://github.com/<your-username>/leoHybrid.git
git push -u origin main
```

## Pulling it onto another machine

```
git clone https://github.com/<your-username>/leoHybrid.git
```

Then in the OMNeT++ IDE:
1. **File ▸ Import ▸ Existing Projects into Workspace**, pick the cloned folder.
2. **Project ▸ Clean all** — regenerates Makefiles, compiles the `.msg`, builds.
3. Open `simulations/omnetpp.ini`, Run, Config name `Baseline`.

(Same steps as OPEN_ON_WINDOWS.md — cloning just replaces the unzip step.)

## Day-to-day

After you change code:
```
git add -A
git commit -m "describe what you changed"
git push
```

On the other machine, before you start working:
```
git pull
```

If `git pull` ever complains about local changes to generated files, it means
something ignored slipped into the repo earlier. Fix once with:
```
git rm -r --cached out
git commit -m "stop tracking build output"
```

## Tip: tag the version you show your instructor

```
git tag -a v1-demo -m "version shown in class"
git push origin v1-demo
```

That way you can always get back to exactly what you presented, even after more edits.
