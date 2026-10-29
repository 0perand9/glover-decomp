# diagall.sh -- rank every section by ACTIONABLE rows (REAL+ADDED+REMOVED)
M=$(cd "$(dirname "$0")" && pwd)
cd glover
for s in sec00 sec01 sec02 sec03 sec04 sec05 sec07 sec08 sec09 sec11 sec14 sec16 \
         sec17 sec18 sec19 sec20 sec21 sec22 sec23 sec24 sec25 sec26 sec27 sec28 \
         sec30 sec31 sec32 sec33 sec34 sec35 sec36 sec37 sec38 sec39 sec40 sec41 \
         sec42 sec43 sec44; do
  o=$(bash "$M/diag.sh" $s 2>/dev/null)
  printf '%-7s %s\n' "$s" "$(echo "$o" | awk '
    /^  EXACT/{e=$2} /^  REAL/{r=$2} /^  ADDED/{a=$2} /^  REMOVED/{d=$2}
    /ROM .* rows/{n=$3}
    END{printf "rom %4s  exact %4s  REAL %3s ADD %3s REM %3s  -> actionable %3d", n,e,r,a,d,r+a+d}')"
done | sort -t'>' -k2 -rn
