#!/bin/sh
# linked.sh -- build the REAL ROM with the wired func_8016A058 in place of its
# GLOBAL_ASM pragma, compare the result three ways, and put the tree back.
#
#   sh notes/func_8016A058/linked.sh [--resplit] [--keep] [--no-pad]
#
# Runs from any checkout: every path is derived from where this script lives.
# Needs that checkout to have been split already (`make split`), with
# baserom.z64 and tools/sn272 in place.  Re-enters itself through the
# checkout's own shell.nix if make / the mips binutils are not on PATH.
# PYTHON may be set; otherwise the venv beside the PRIMARY checkout is used,
# found through git rather than spelled out.
#
# What it does, in order:
#   1. wire.py                       -> notes/func_8016A058/func_8016A058.c
#   2. the standalone build, exactly as bytes.sh does it (cc1 -O2 -G0, as -O1,
#      .text at 0x8016A058, .rodata at 0x80107B90)   -> build/linked/sa/
#   3. linked_swap.py: src/code_80165340.c with the pragma replaced by the C
#      (types.h inlined), plus a pad if the function or its pool
#      is SHORTER than the ROM's, so nothing behind it moves
#   4. `make build/glover.z64` -- the project's own rule, flags and link.
#      Symbols the C names that the link does not define are added to
#      linker_scripts/hardcoded_syms.txt for this one link and reported.
#   5. restore src/code_80165340.c and hardcoded_syms.txt (always, on any
#      exit) and delete the swapped object/ELF/ROM so no later `make verify`
#      can pick them up
#   6. linked_cmp.py: ROM vs linked split into function text / function pool /
#      ANYWHERE ELSE, then linked vs standalone
#
# Artifacts stay in build/linked/ (gitignored): linked.z64, linked.elf,
# linked.map, the swapped .c and its .s/.o, sa/ for the standalone build.
#
# --resplit  the landing-day order: swap FIRST, then split from scratch and
#            build from an empty build/.  splat then sees the function as C --
#            it writes no func_8016A058.s, emits none of its pool, and derives
#            undefined_syms_auto.txt without it -- which is what the commit
#            that lands the function will be built from.  The default mode
#            reuses the split made while the pragma was in place.  Costs two
#            splits and a full build (~5 min); the tree is re-split from the
#            restored source afterwards.
# --keep     leave the swapped tree in place (for debugging a failed build;
#            `git checkout src/code_80165340.c linker_scripts/hardcoded_syms.txt`
#            undoes it, followed by a fresh split if --resplit was given)
# --no-pad   do not pad a short function/pool: shows the raw slide
#
# Exit status: 0 if the build linked and nothing outside the function's own
# text and pool differs from the ROM; 1 otherwise.
set -eu

M=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$M/../.." && pwd)
cd "$R"

KEEP=0; PAD=1; RESPLIT=0
for a in "$@"; do
    case "$a" in
        --keep) KEEP=1 ;;
        --no-pad) PAD=0 ;;
        --resplit) RESPLIT=1 ;;
        *) echo "usage: sh $0 [--resplit] [--keep] [--no-pad]"; exit 2 ;;
    esac
done

if ! command -v mips-unknown-linux-gnu-as >/dev/null 2>&1 || ! command -v make >/dev/null 2>&1; then
    [ -n "${LINKED_SH_REENTERED:-}" ] && { echo "linked.sh: no make / mips binutils even inside shell.nix"; exit 2; }
    command -v nix-shell >/dev/null 2>&1 || { echo "linked.sh: need make and mips-unknown-linux-gnu-* on PATH"; exit 2; }
    LINKED_SH_REENTERED=1 exec nix-shell "$R/shell.nix" --run "LINKED_SH_REENTERED=1 sh '$M/linked.sh' $*"
fi

if [ -z "${PYTHON:-}" ]; then
    # The venv sits beside the primary checkout; a worktree finds the primary
    # through git's common dir.
    PRIMARY=$(cd "$(git rev-parse --git-common-dir)/.." && pwd)
    for c in "$R/../.venv/bin/python" "$PRIMARY/../.venv/bin/python"; do
        if [ -x "$c" ]; then PYTHON=$c; break; fi
    done
fi
[ -n "${PYTHON:-}" ] || { echo "linked.sh: set PYTHON (needs rabbitizer)"; exit 2; }

SRC=src/code_80165340.c
HSYM=linker_scripts/hardcoded_syms.txt
O=build/linked
ROM_TEXT=30924        # 0x80171924 - 0x8016A058
ROM_POOL=1612         # 0x801081DC - 0x80107B90

ls -L baserom.z64 tools/sn272/cc1-sn0001 >/dev/null
[ -f asm/nonmatchings/code_80165340/func_8016A058.s ] || { echo "linked.sh: no split here -- run make split first"; exit 2; }
[ -f "$O/src.orig.c" ] && { echo "linked.sh: $O/src.orig.c exists -- a previous run did not restore."; echo "  cp $O/src.orig.c $SRC; cp $O/hardcoded_syms.orig.txt $HSYM; rm $O/src.orig.c"; exit 2; }
mkdir -p "$O/sa"

# ---- 1+2: wire, then the standalone build (bytes.sh, verbatim flags) --------
"$PYTHON" "$M/wire.py"
SA=$O/sa
cpp -nostdinc -Iinclude -I. -I"$M" "$M/func_8016A058.c" -o $SA/x.i
tools/sn272/cc1-sn0001 $SA/x.i -o $SA/x.s -O2 -G0 -quiet 2>$SA/cc1.err
"$PYTHON" tools/fixup_asm.py $SA/x.s $SA/y.s
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o $SA/y.o $SA/y.s 2>$SA/as.err
mips-unknown-linux-gnu-nm -u $SA/y.o | awk '{print $NF}' | sort -u \
  | grep -E '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | sed -E 's/^(.*_)([0-9A-Fa-f]{8})(f?)$/\1\2\3 = 0x\2;/' > $SA/syms.ld
mips-unknown-linux-gnu-nm -u $SA/y.o | awk '{print $NF}' | sort -u \
  | grep -vE '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | awk '{ if ($1=="sqrtf") printf "sqrtf = 0x801C4030;\n"; else printf "%s = 0x80400000;\n", $1 }' >> $SA/syms.ld
{ echo "SECTIONS { .text 0x8016A058 : SUBALIGN(4) { *(.text) } .rodata 0x80107B90 : SUBALIGN(8) { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }"
  cat $SA/syms.ld; } > $SA/link.ld
mips-unknown-linux-gnu-ld -T $SA/link.ld --no-check-sections -o $SA/y.elf $SA/y.o
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $SA/y.elf $SA/text.bin
mips-unknown-linux-gnu-objcopy -O binary --only-section=.rodata $SA/y.elf $SA/rodata.bin
SA_TEXT=$(wc -c < $SA/text.bin); SA_POOL=$(wc -c < $SA/rodata.bin)
TSHORT=$((ROM_TEXT - SA_TEXT)); RSHORT=$((ROM_POOL - SA_POOL))
echo "standalone: text $SA_TEXT bytes (ROM $ROM_TEXT, short by $TSHORT), pool $SA_POOL bytes (ROM $ROM_POOL, short by $RSHORT)"
[ $PAD = 1 ] || { TSHORT=0; RSHORT=0; }
[ $TSHORT -ge 0 ] || TSHORT=0
[ $RSHORT -ge 0 ] || RSHORT=0

# ---- 3+4+5: swap, build with the project's own rule, restore -----------------
cp "$SRC" "$O/src.orig.c"
cp "$HSYM" "$O/hardcoded_syms.orig.txt"
restore() {
    [ -f "$O/src.orig.c" ] || return 0
    if [ $KEEP = 1 ]; then echo "[--keep: $SRC and $HSYM left swapped]"; rm -f "$O/src.orig.c"; return 0; fi
    cp "$O/src.orig.c" "$SRC"; cp "$O/hardcoded_syms.orig.txt" "$HSYM"
    rm -f "$O/src.orig.c" "$O/hardcoded_syms.orig.txt"
    # the swapped object and everything linked from it must not survive
    rm -f build/src/code_80165340.c.o build/glover.elf build/glover.z64 build/glover.map
    echo "[restored $SRC and $HSYM; swapped build products removed]"
    if [ $RESPLIT = 1 ]; then
        # asm/ was generated from the swapped source and has no
        # func_8016A058.s; put the pragma'd split back.
        clean_split || echo "linked.sh: RE-SPLIT OF THE RESTORED TREE FAILED -- run make split by hand"
    fi
}
clean_split() {
    rm -rf asm assets linker_scripts/glover.ld linker_scripts/undefined_syms_auto.txt linker_scripts/undefined_funcs_auto.txt
    find build -mindepth 1 -maxdepth 1 ! -name linked -exec rm -rf {} +
    make PYTHON="$PYTHON" split > "$O/split.log" 2>&1 || { echo "linked.sh: make split failed, see $O/split.log"; return 1; }
    for f in $(grep -rho 'nonmatchings/[^"]*' src | sort -u); do
        [ -f "asm/$f" ] || { echo "linked.sh: MISSING asm/$f after split"; return 1; }
    done
    echo "[split from scratch: ok]"
}
trap restore EXIT
trap 'exit 130' INT TERM

"$PYTHON" "$M/linked_swap.py" "$O/src.orig.c" "$M/func_8016A058.c" "$M/types.h" \
    "$O/code_80165340.swapped.c" "$O/pad_8016A058.s" $TSHORT $RSHORT
cp "$O/code_80165340.swapped.c" "$SRC"
if [ $RESPLIT = 1 ]; then clean_split; fi

LINKED=0
: > "$O/added_syms.txt"
for attempt in 1 2; do
    if make PYTHON="$PYTHON" build/glover.z64 > "$O/make.log" 2>&1; then LINKED=1; break; fi
    # Symbols the C names by address that nothing in the link defines.  ld
    # reports them; they go into hardcoded_syms.txt for this link only.
    grep -o "undefined reference to \`[^']*'" "$O/make.log" | sed "s/.*\`//; s/'//" | sort -u > "$O/undef.txt" || true
    [ -s "$O/undef.txt" ] || break
    if grep -qvE '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' "$O/undef.txt"; then
        echo "linked.sh: undefined symbols that are not address-named, cannot continue:"
        grep -vE '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' "$O/undef.txt" | sed 's/^/    /'
        break
    fi
    [ $attempt = 1 ] || break
    # Only a name in .bss can be supplied this way.  Below 0x801F5680 the
    # address is backed by ROM bytes, so an undefined name there means a
    # literal or function that NOTHING emits any more (a pool symbol the
    # split dropped, say) -- defining it would hide missing bytes.
    INIMG=$(sed -E 's/^.*_([0-9A-Fa-f]{8})f?$/\1 &/' "$O/undef.txt" | awk '{ if (toupper($1) < "801F5680") print $2 }')
    if [ -n "$INIMG" ]; then
        echo "linked.sh: undefined symbols INSIDE the ROM image -- their bytes are emitted by nobody:"
        echo "$INIMG" | sed 's/^/    /'
        echo "  (a rodata symbol here usually means a missing cut or owner in symbol_addrs.txt)"
        break
    fi
    sed -E 's/^(.*_)([0-9A-Fa-f]{8})(f?)$/\1\2\3 = 0x\2;/' "$O/undef.txt" > "$O/added_syms.txt"
    { echo; echo "/* linked.sh: temporary, removed after the link */"; cat "$O/added_syms.txt"; } >> "$HSYM"
done

if [ $LINKED = 0 ]; then
    echo "BUILD FAILED -- see $O/make.log"
    grep -nE "rror|undefined reference|multiple definition" "$O/make.log" | grep -v "used \$at" | head -30
    exit 1
fi
cp build/glover.z64 "$O/linked.z64"; cp build/glover.elf "$O/linked.elf"; cp build/glover.map "$O/linked.map"
cp build/src/code_80165340.s "$O/code_80165340.s"; cp build/src/code_80165340.c.o "$O/code_80165340.c.o"
restore
trap - EXIT

if [ -s "$O/added_syms.txt" ]; then
    echo "symbols the C names that the real link does not define (added for this link only):"
    sed 's/^/    /' "$O/added_syms.txt"
fi

# ---- 6: the comparison -------------------------------------------------------
RC=0
"$PYTHON" "$M/linked_cmp.py" baserom.z64 "$O/linked.z64" "$O/linked.elf" "$SA" $TSHORT $RSHORT || RC=$?
# ./w score's own line (LCS-aligned rows), measured on the LINKED function
# rather than the standalone one.  linked_cmp.py leaves the bytes in lk/y.bin.
if [ -f "$O/lk/y.bin" ]; then
    echo "./w score on the linked function:"
    TMPD="$O/lk" VIEWOUT="$O/linked_asmdiff.html" "$PYTHON" "$M/viewer.py" | tail -1 | sed 's/^/  /'
fi
exit $RC
