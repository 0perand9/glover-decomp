# src/game/messages.c: matching notes

The measurements and history that used to stand in src/game/messages.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (run 15's object, and why the tables are as they are)

```text
RUN 15'S OBJECT: the game's text. It has no code.

This file holds every message the game draws and the strings they point
at: rcsid run 15, ROM 0x2FD0..0x6902 of .rodata (vram 0x80101FD0..
0x80105902: the "$Revision:" pair, then 14,606 bytes of strings), and
vram 0x801EAB30..0x801EC740 of .data (ROM 0xEBB30..0xED740: 0x1C10 bytes,
the tables of pointers to them). Nothing else is in it.

WHY IT IS A FILE. Rodata has three "$Revision:" pairs between
levelcode.c's run 12 and anim.c's run 16, and only two objects
with text there (audioinit.c, savegame.c) to own them, so the link
had a third object with no .text (notes/code_80133E60_GLOBALS.md). Run 13
is audioinit.c's bare pair; run 14 is savegame.c's pair and "GVR8",
the string its gSaveSignature points at; run 15 is this. The file name
follows the code_XXXXXXXX convention with the only address the object
has of its own, the start of its .data; what the original file was called
the ROM does not say.

WHY THE .data AND THE STRINGS ARE ONE OBJECT. No instruction anywhere
references a byte of run 15. What references it is 1,208 words in .data,
every one of them in [0x801EAB30, 0x801EC740) -- and every word in that
range is either such a pointer, a small integer beside one (the TipLine
tables' codes), or zero. cc1 writes the strings of a file-scope
initialiser into the .rdata of the file that holds the initialiser, so
the tables and the strings are one file's. The .data begins on a 16-byte
boundary right behind savegame.c's last word (gSaveSignature, its "GVR8"
pointer) and ends exactly where input.c's begins.

WHERE ONE TABLE ENDS AND THE NEXT BEGINS: THE ORDER OF THE STRINGS. cc1
emits the strings of one initialiser in REVERSE (its last element's
string at the lowest address; landload.c measured it on a five-entry
table), one initialiser after another in definition order, and an
identical string only once per file. So in .data order a table's strings
DESCEND, and a new table starts exactly where a pointer goes ABOVE every
string seen so far (unless its first string is a repeat, which can only
hide a boundary inside a run of repeats, never invent one). Applied to
the ROM that rule gives the nineteen tables below, and with them -- and
only with them -- this file compiles to the run's 14,642 bytes and the
0x1C10 bytes of .data exactly. Built the other way, one definition per
name the code used (D_801EAB84, D_801EABF0, D_801EAC38, D_801EAD44 and the
rest), the strings come out in a different order from 0x801020B4 on.
Those names are rows of the tables they lie in, and the files that used
them now spell the row (byte-identical; in three functions the spelling
also replaces a padding local the frame had needed, see each).

The 14 bytes behind the last string (0x80105902..0x80105910, 7110 0300
7310 0300 7510 1200 0900) are not this file's: they are not zero, no
.align supplies them, and they are carried as glover.yaml's
main_rdata1b_r15z, like the debris behind every other run.

notes/code_801EAB30_DATA.md has the extents, the reference table and the
measurements.
```
