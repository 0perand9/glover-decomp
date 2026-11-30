#!/usr/bin/env bash
# dis.sh func [from] [to]  compact asm listing (address insn); feed it to compress.py
F=$(cd "$(dirname "$0")/../.." && pwd)/asm/nonmatchings/code_80133E60/$1.s   # needs the function to be a pragma in a split tree
awk -v a="${2:-0}" -v b="${3:-FFFFFFFF}" '
/^ *\.L|^glabel|^ *alabel/ {lab=$0; next}
/\/\* [0-9A-F]+ [0-9A-F]+ [0-9A-F]+ \*\// {
  addr=$3; if (addr>=a && addr<=b) { if(lab!=""){print lab; lab=""}; s=$0; sub(/^.*\*\/ */,"",s); gsub(/  +/," ",s); print substr(addr,5) "  " s } else lab="" }' $F
