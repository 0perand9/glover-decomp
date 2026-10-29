# sec.sh <startHex> <endHex> -- dump one section, compactly
awk -v lo="$1" -v hi="$2" '
  match($0,/[0-9A-F]{8} [0-9A-F]{8} \*\//){
     a=strtonum("0x" substr($0,RSTART,8))
     if(a>=strtonum("0x" lo) && a<strtonum("0x" hi)) p=1; else p=0
  }
  /^  [.a-zA-Z]/{ if(p||prev) print; next }
  p{ sub(/^ *\/\* [0-9A-F]+ /,""); sub(/ \*\//," |"); print; prev=1 }
' asm/nonmatchings/code_80165340/func_8016A058.s
