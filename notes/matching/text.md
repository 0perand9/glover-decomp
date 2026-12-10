# src/game/text.c: matching notes

The measurements and history that used to stand in src/game/text.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## The #ident pair

```text
The head of this object's .rodata run (run 21): the unreferenced
"$Revision:" pair every source file in this ROM emits, as the two `#ident`
lines it came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```
