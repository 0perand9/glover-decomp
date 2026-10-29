#!/bin/sh
# watch.sh -- rebuild the HTML diff whenever the C or types change.
# Run from the glover repo root:  sh notes/func_8016A058/watch.sh
# Leave the page open with auto-reload on; it refreshes itself every 3s.
M=$(cd "$(dirname "$0")" && pwd)
SRC="$M/sections.c $M/types.h $M/head_wip.c $M/tail.c $M/wire.py"
last=""
echo "watching: sections.c types.h head_wip.c tail.c wire.py"
echo "output  : $M/asmdiff.html   (Ctrl-C to stop)"
while :; do
  cur=$(ls -l --time-style=+%s $SRC 2>/dev/null | awk '{print $6}' | tr '\n' ' ')
  if [ "$cur" != "$last" ]; then
    last="$cur"
    printf '%s  rebuilding... ' "$(date +%H:%M:%S)"
    sh "$M/view.sh" 2>&1 | tail -1
  fi
  sleep 2
done
