#!/bin/sh
# two workers, lineages in order; finished lineages are never rerun
cd "$(dirname "$0")"; sha256sum -c --quiet FROZEN.sha256 || exit 1
w(){ for k in $1; do [ -e runs/L$k.json ] && continue; nice -n 5 python3 -B run.py $k || { echo "lineage $k failed"; return; }; done; }
w "0 2 4 6 8" & w "1 3 5 7 9" & wait
[ $(ls runs/L*.json | wc -l) = 10 ] && sha256sum -c --quiet FROZEN.sha256 && python3 -B analyze.py; echo STUDY DONE
