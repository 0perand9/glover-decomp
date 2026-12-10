# jalloc.c: matching notes

Moved out of `src/game/jalloc.c` in refactor step 2 (2026-12-10).

## the #ident pair

The head of this object's .rodata run (run 19): the unreferenced
"$Revision:" pair every source file in this ROM emits, as the two `#ident`
lines it came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.

## the object

RUN 19'S OBJECT, WHOLE: vram [0x8013FBC0, 0x801425C8), 13 functions, 10760
bytes. Previously the whole of asm/main1b, with no translation unit.

Shape: NOT a model loader, as this header used to say. It is the game's
heap allocator -- it calls itself "Jalloc" in its own messages -- plus the
two ROM readers that sit on top of it. jallocInit gives it a heap,
jalloc allocates (static blocks from the top of the heap down via
jallocStatic, dynamic blocks from the base up via jallocDynamic),
jfree frees, jallocDump prints the block list, and
DMAGetSize / DMAMemory size and load a ROM file through the PI,
decompressing it if it carries the "FLA2" magic. Other files had already
named three of these from their call sites: src/game/texbank.c and
src/game/collide.c declare `jalloc(s32 size, s32 count, u8 *tag)`
returning a pointer, and src/game/texbank.c declares
`DMAGetSize(void *start, void *end)` and
`DMAMemory(s32, void *, void *)`. Two of those guesses do not survive
the bodies: jalloc's second argument is a clear flag (1 zeroes the
block), not a count, and DMAMemory's first is the destination pointer.
Neither changes a byte at a call site.

THE RCSID PARTITION SAYS "ONE OBJECT" AND LEAVES NOTHING OVER. Every
%hi/%lo pair in .text 0x8013FBB8-0x801425D0, parsed from the ROM rather
than asm/*.s and matched only within three instructions, lands in rodata
run 19 (pair 0x80105D60, literals 0x80105D84..0x80105F20) and in NO other
run -- 26 references, zero exceptions, spanning instructions
0x8013FCAC..0x80142524, the full width of the text. Run 18 is
main.c's and run 20 is draw.c's; both objects are already
declared, so there is no room for anything else.

BOTH SEAMS were already established and nothing new is claimed at either:
the 8-byte SN record at 0x8013FBB8 below (now asm/main1b), and above, the
OPT-LEVEL seam that draw.c's own yaml comment derives -- every
function from 0x8013FBC0 to 0x801425C8 builds an $fp frame and not one
function from 0x801425D0 up does. What is new here is only that the text
between them is a TU.

OPT LEVEL: -O0, and this is the object that measures it: `addu $fp,$sp,$zero`
(0x03A0F021, SN cc1's -O0 frame-pointer setup) occurs exactly 13 times in
the range. The assembler stays at -O1 as for every game TU.

SPLAT MIS-SPLITS THIS OBJECT 13 -> 40. At -O0 gcc gives each loop its own
epilogue block and reaches it with an unconditional `j`, so spimdisasm sees
`j` + delay slot and reads it as the end of a function. 27 of its 40 labels
are such fragments, and a pragma for an epilogue block cannot be
decompiled, so the real extents are declared in
linker_scripts/symbol_addrs.txt. Every merged address was checked three
ways (no jal, no function pointer, preceded by `j` + slot) and THE COUNT IS
CONFIRMED INDEPENDENTLY: the 13 frame setups land one per declared function
start and none inside any fragment.

Two things in there are worth knowing before working the file:

 - jallocCheck is the target of no jal and of no function pointer
   anywhere in the ROM. It is still a real function -- 0x801420C8 is a
   complete epilogue and 0x801420E0 is a prologue with its own frame setup
   -- and it is the standing reminder that "not called" alone never
   identifies a fragment.

 - THERE IS NO JUMP TABLE. This header used to say jallocDump
   dispatches a switch through `jr $reg` at 0x80141A70. That word is
   0x0805064E, `j 0x80141938`, the function's first loop branching back to
   its head; no function here contains a `jr` other than `jr $ra`.

RODATA: the object owns run 19's literals, ROM 0x6D84..0x6F44 (glover.yaml).
They are eighteen strings and nothing else, in order of first use, so every
message below is written as a literal and the functions must stay in text
order. Six are shared -- by two functions or by two call sites in one --
and cc1 emits a repeated literal once, at its first use: that is what puts
"Compressed file found" ahead of DMAGetSize and nowhere near
DMAMemory, and why functions that share one have to land together.

## JallocBlock

One entry of the allocator's block table. 0x14 is not a guess: every index
is multiplied by 0x14, spelled ((i << 2) + i) << 2, and the shuffle loops
copy an entry as five words. `used` is loaded with lbu and stored with sb;
`size` is compared with slt against the s32 request. `name` is the
allocation tag: memcpy'd to +8 and terminated at +8+strlen when shorter
than ten characters. Its length of 11 is the room between +8 and the flag
byte at 0x13, not something an opcode shows -- the copy is not bounded.

## Jalloc

The allocator ("Jalloc" in its own messages): 0x500 block entries followed
by the heap's base and size and four counters. Static blocks fill the table
upwards from entry 0 and dynamic blocks downwards from entry 0x4FF, so
`lastStatic` starts at -1 and `firstDynamic` at 0x500. Every function here
reaches it through a local pointer initialised to &gJalloc, which is why
the members appear in the ROM as plain 0x64xx($reg) displacements.

## gDmaIoMesg, gDmaMesgQ (declared in jalloc.h)

The PI I/O message and the message queue its completion is posted to,
shared with every other file that reads the ROM (texbank.c and
objbank.c declare both the same way).

## gContPads, gPadPort (declared in input.h)

The controller read-back and the active controller's index, for
jallocCheck's wait-for-A. gContPads is the array main.c hands
to osContGetReadData, so this is the SDK's OSContPad (include/PR/os_cont.h);
this object shows the 6-byte stride (index * 6, spelled ((i << 1) + i) << 1)
and the lhu at +0, nothing more.

## memZero

Zero n bytes. The copy of the pointer into a local is the ROM's: the store
goes through 0($fp), not through the spilled argument at 0x10($fp).

## jallocInit

Give the allocator its heap, rounding the size down to a multiple of 16.
The rounding is written with %, on an unsigned size: "size & 0xF" builds
the same andi but is 33/41, with $v0 and $v1 exchanged through the test and
the subtraction.

## jalloc

Allocate `size` bytes, rounded up to a multiple of 16, tagged with `name`;
`clear` == 1 zeroes the block. Here the size is signed -- the remainder is
the bgez / addiu 0xF / sra / sll / subu sequence of a signed % 16 -- and the
round-up is a compound assignment: "size = (size + 0x10) - (size % 16)" is
58/71, because fold() reassociates (VAR + CON) - X into VAR - (X - CON),
while the ROM adds the 0x10 first and then subtracts the remainder.

## jallocStatic

Allocate a static block. Static blocks are carved from the top of the heap
downwards and take table entries upwards from 0.

 - empty table: the block is the top `size` bytes of the heap, entry 0;
 - otherwise look for a free entry that is big enough. If there is none
   (the search ran off the end, i == lastStatic + 1) append one below the
   lowest block, provided the heap has that much left;
 - a free entry that is bigger than needed is split when the table has
   room for another entry: the entries above it shuffle up one and the
   remainder becomes a free entry of its own. With no room the entry keeps
   its old size.

On failure it reports, dumps the block list and hangs.

THE GOTOS ARE THE ROM'S. Five unconditional jumps reach two shared
addresses, 0x80140344 (fail, from 0x8013FF4C and 0x8013FF9C) and
0x80140420 (found, from 0x8013FE88, 0x80140074 and 0x8014033C), and at -O0
nothing redirects a jump. Each structured spelling was built and excluded:
  - neither target is a loop exit reached by `break`: a loop's end label
    is preceded by its back edge, and the instructions ahead of the two
    targets jump forwards (to `found`, and to the epilogue);
  - "if (i < j->firstDynamic) { ... }" with the failure block after it
    tests with a single beqz to the block; the ROM has "bnez over; j fail",
    the shape of "if (c) <jump statement>". Measured: 459 instructions
    for 460;
  - "if (i == j->lastStatic + 1) {...} else {...}" followed by one goto
    sends the jump at 0x80140074 to the jump that ends the else part, not
    past it to `found`. Measured, linked: two bytes differ, the target
    field of that one jump -- a difference tools/try_match.sh cannot see;
  - "if (j->lastStatic == -1) {...} else { <everything down to the
    return NULL> }" in place of the first goto loses the nop at
    0x8013FE90, which the `for` rule only emits straight after a label.
    Measured, linked: 1425 bytes differ.

The empty "while (1)" is literal: 0x801403FC..0x80140410 are j +0x10 /
j +0x10 / j -0x10, cc1's unconditional entry test, its exit jump and the
back edge, with no body between them. The "return NULL" after it is dead
code and is also there, at 0x80140414.

`old` and `k` are unsigned (sltu against the s32 size and index), `i` is
signed (slt). The tag is copied without its terminator and terminated
only when it is shorter than ten characters; strlen is called three times
because the source calls it three times.

## jallocDynamic

Allocate a dynamic block: jallocStatic mirrored. Dynamic blocks are
carved from the base of the heap upwards and take table entries downwards
from 0x4FF, so the first block is at the base itself, an appended block
starts where the lowest-numbered one ends, and a split leaves the
remainder in the entry below. The failure path prints one line less -- it
does not report the heap totals. Same five jumps, same reasoning.

## jfreeStatic

Free a static block: find *p in entries 0..lastStatic, clear the caller's
pointer, and release the entry. Returns 0 if the address is not a static
block, so jfree can tell the two ends apart.

The top entry is simply popped (and the free entry under it with it). Any
other entry is marked free and coalesced with a free neighbour on either
side, each merge closing the gap by shuffling the entries above it down
one. The entry copies are struct assignments -- the ROM moves five words
through $t0-$t3, which is cc1's block move, not member-by-member stores.

Compound assignment and its long form ("x -= y", "x = x - y") compile to
the same bytes at -O0 -- both reload the pointer for the read and again
for the store -- so the ROM does not say which the source used.

## jfreeDynamic

The same for the dynamic end, which grows downwards from entry 0x4FF:
every comparison and every shuffle is jfreeStatic's mirrored. Neither
merge here copies `addr` where jfreeStatic copies it in both, and that is
consistent rather than an omission: static blocks are carved from the top
of the heap downwards, so the surviving entry there has to take its
neighbour's lower address, while dynamic blocks are carved from the base
upwards and the surviving entry already holds the lower one.

## jallocReset

Empty the block table. `i` is unsigned (sltiu) and is declared ahead of the
pointer: it has the lower stack slot, though the pointer's initialiser is
emitted first.

## jallocDump

Print the block list: the static entries upwards from 0, then the dynamic
entries downwards from 0x4FF, then the totals. Called when an allocation
fails. `i` is unsigned here -- both loop tests are sltu -- where the
allocation and free paths index with a signed int (slt).

The lone nop ahead of each loop's initialiser is the parser's: gcc 2.7's
`for` rule calls emit_nop(), which at -O0 emits one when the last insn is a
label, and each of these loops directly follows a jump target.

## DMAGetSize

The size a ROM file [start, end) will occupy once loaded. Reads the first
eight bytes; if they open with "FLA2" the file is compressed and the second
word is its unpacked size, stored little-endian, so it is byte-swapped.
Otherwise the size is just end - start.

`p++` IS AN UNINITIALISED READ AND IT IS THE ROM'S. 0x80141D04..0x80141D10
are lw $v1,0x28($fp) / addiu $v0,$v1,4 / addu $v1,$v0,$zero /
sw $v1,0x28($fp) -- the post-increment of a pointer to a 4-byte type --
and nothing in the function stores to 0x28($fp) before them or reads it
after. It is the remains of a cursor the author stopped using (the size
word is read as hdr[1], straight from 0x34($fp)), and DMAMemory carries
the same four instructions. Without it the function is 103 instructions
for 107 and `v` moves down a slot; "+= 4" on an int or on a byte pointer
is 106, one move short of the post-increment.

hdr sits at 0x30 here but at 0x38 in DMAMemory, four bytes past the end
of that function's five scalars. cc1 puts the array on an 8-byte boundary
by itself, so there is no filler local there and none is needed.

## jallocCheck

Heap consistency check, for each end of the table in turn: every block
must end where its neighbour begins ("crobbed" if not), and the sizes of
the used blocks must add up to the running byte count ("clodged"). On a
failure it reports the frame number and hangs until A is pressed.

Nothing in the ROM calls this -- no jal and no function pointer -- so it is
a debug routine left in the build.

The andi 0xFFFF that follows the andi 0x8000 in each wait loop needs no
cast: a plain "button & 0x8000" on the u16 member produces both.

## Statics (refactor step 2)

jallocStatic, jallocDynamic, jfreeStatic, jfreeDynamic, jallocReset and
jallocCheck are called from this file alone (jallocCheck from nowhere) and are
`static`. Measured: every function's bytes and relocations unchanged; only the
symbols' binding differs. -O0 emits the uncalled static jallocCheck as before.
