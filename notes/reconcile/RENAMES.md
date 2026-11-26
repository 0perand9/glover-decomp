# Renames and retypes of what is already in the shared headers

From main @ e9ae25a on, `include/structs.h`, `include/functions.h` and
`include/variables.h` are an interface other branches build against. Adding
to them needs no entry here. Changing the spelling or the type of something
that was already on `main` does, in the commit that makes the change, so
that a branch written against the old spelling can be fixed mechanically.

"Effect on other code" says what a file written against the old spelling
has to do; "nothing" means it still compiles to the same bytes unchanged.

| where | old | new | commit | reason | effect on other code |
|---|---|---|---|---|---|
| `Actor.unkE0` (structs.h) | `void *unkE0` | `struct ObjPlane *unkE0` | (this commit: "code_8015C350.c and code_80155B90.c onto Actor") | the member is the actor's plane array, which the ROM names ("Obj_Planes", `numPolys * 0x78` bytes); code_80155B90.c indexes it, which `void *` cannot express | nothing for a file that only stores, passes or tests the pointer. A file that looks inside one defines its element type under the tag: `typedef struct ObjPlane { ... } Poly;` |
