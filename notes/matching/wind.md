# wind.c: matching notes

Moved out of src/game/wind.c by the comment pass (2026-12-10): the carve's
evidence and the measurements behind the spellings. The source keeps what each
thing does.

## The object: carve, seams, optimisation level

wind.c -- vram 0x8018A9D0-0x8018B310, 5 functions, 2368 bytes.

Object 1 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA.  This object owns rcsid run 37, ROM 0xA590..0xA600
(vram 0x80109590..0x80109600).  notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and
0x801095B4 is referenced by platFanUpdate -- the first
rodata-referencing function of this text range.  Reference closure over the
fourteen runs is exact in BOTH directions: across all 437 labels in main1f
not one function references two runs, and the runs' function ranges are
strictly monotonic and non-overlapping.

LOWER SEAM 0x8018A9D0.  FILL -- the 8 bytes at 0x8018A9C8 are the SN object record "@streamb",
  carved as the asm subsegment main1f. Same record family as the
  "_imp_??_" that closes light.c just below.

UPPER SEAM 0x8018B310.  FILL -- one word 0x5C8B0200 at 0x8018B30C. Opcode 0x17 is BGTZL, which
  requires rt == 0, and this has rt = 11, so the word is not an
  instruction; spimdisasm agrees and emits it as a .word carrying its own
  "invalid instruction" comment. check_boundaries.py: FILL, proof.

WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
the first library rodata, and there are exactly fourteen object starts in
0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
Nothing is left over on either side.  A fifteenth game object hiding in
here would have to emit no stamp, and no stampless game object has ever
been demonstrated in this ROM.

-O2, verified for the whole subsegment and not inferred from a neighbour:
there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
uses.

The point of the carve is that these can be decompiled: a function in an
uncarved blob cannot be worked at all, because its object's rodata
ownership and its neighbours are unknown.

## WindList gWindList;

THIS OBJECT'S UNINITIALISED GLOBAL: its .bss, the wind list at
[0x80299210, 0x80299250) (notes/DATA_HIGH_EXTENTS.md; include/wind.h
declares it).

## PlatFan (the description that stood above sqrtf)

Plat+0x48, "Plat_Fan": a direction that turns with the platform's spin,
an on flag, a strength (its sign picks which actors it moves, by flag
0x800 or 0x400) and three factors platFanUpdate reads.

## The .rodata run and its $Revision pair

THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 37, ROM 0xA590..0xA600,
declared as a ".rodata, wind.c" subsegment in glover.yaml.  So a
function here writes its floating constants as ORDINARY C LITERALS and
fixup_asm appends them to that function's pool in first-use order with no
alignment, which is what the period assembler did; never as an extern,
which would make the constant a MEM instead of a CONST_DOUBLE and move it
to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
the rodata runs", has the mechanism.

The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
pair at the head of the run, the one every source file in this ROM emits.
cc1 puts them at the head of .rdata, unlabelled and unaligned
(src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe),
so they have to stay ahead of everything in this file that emits rodata.
Until this was done the pair was two GLOBAL_ASM pragmas (D_80109590 and the
four bytes splat cut off its tail as a float).

## windUpdate

`act` is the ROM's, not a lever: 0x8018B09C copies the walk pointer
($s1) into a second callee-saved register ($s0), and everything after the
flag test but the box loop uses the copy. One pointer for both, the copy
at the top of the body or before the test, and the push as an inline
helper were each built and do not match; the helper also cannot share
the box loop's counter with the emitter's, which the ROM does ($s3).

## windFindNext

matches. The "beql" at 0x8018B2E0 is forced rather than chosen: its delay
slot zeroes the return value, which on the fall-through path would clobber
the sentinel address that the very next instruction copies into $a0, so
reorg has to annul it. (Contrast buildStatMtx, where the ROM's beql is NOT
reachable from C because the slot register is reset by a jal's own delay
slot and cc1 can prove annulling unnecessary.)
