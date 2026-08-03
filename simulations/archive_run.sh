#!/bin/bash
CONFIG=${1:-Baseline}
STAMP=$(date +%Y-%m-%d_%H-%M)
DEST=../results-archive/${STAMP}_${CONFIG}
mkdir -p $DEST
cp results/leoHybrid_results.xlsx $DEST/ 2>/dev/null
cp -r results/excel $DEST/ 2>/dev/null
cp results/${CONFIG}-*.sca $DEST/ 2>/dev/null
echo "Archived to $DEST"
