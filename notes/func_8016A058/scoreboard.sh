# scoreboard.sh [secNN ...] -- QUIET secdiff score for every (or given) section
set -e
M=$(cd "$(dirname "$0")" && pwd)
cd glover
SECS="${@:-sec00 sec01 sec02 sec03 sec04 sec05 sec07 sec08 sec09 sec11 sec14 sec16 sec17 sec18 sec19 sec20 sec21 sec22 sec23 sec24 sec25 sec26 sec27 sec28 sec30 sec31 sec32 sec33 sec34 sec35 sec36 sec37 sec38 sec39 sec40 sec41 sec42 sec43 sec44}"
for s in $SECS; do
  printf '%-7s ' "$s"
  QUIET=1 bash "$M/secrun.sh" "$s" 2>/dev/null || echo "BUILD FAIL"
done
