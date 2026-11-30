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
| `Actor.unkE0` (structs.h) | `void *unkE0` | `struct ObjPlane *unkE0` | 3044a0e | the member is the actor's plane array, which the ROM names ("Obj_Planes", `numPolys * 0x78` bytes); code_80155B90.c indexes it, which `void *` cannot express | nothing for a file that only stores, passes or tests the pointer. A file that looks inside one defines its element type under the tag: `typedef struct ObjPlane { ... } Poly;` |
| `struct ActShad`, `struct ActBeh`, `struct ActStats`, `struct ActAnim` (structs.h) | incomplete tags; a file that looked inside one completed it itself: `typedef struct ActStats { ... } Mode;` | complete definitions, with typedef names `ActShad`, `ActBeh`, `ActStats`, `ActAnim` | a2a3a4a | all the files' definitions merged; no member conflicted | a file that completes one of these tags itself no longer compiles (redefinition). Delete its definition and map its members by offset: `retype.py fit FILE LocalName ActStats`. A file that only passes the pointers on is unaffected |
| `ActAnim.unk48` | `s32` in code_801425D0.c's old `Morph` (never in structs.h under that type; listed because code written against that file's view will have it as an integer) | `struct AnimSeg *` | a2a3a4a | func_8016A058 indexes it | a comparison with 0 is unaffected |

## New shared names that a branch may already use locally

Not renames, but a `.c` that defines one of these names itself stops
compiling when it meets the header, so they are listed with the commit that
introduced them. Names introduced before main @ e9ae25a (`Vec3f`, `Quat`,
`Actor`, `Unk801E7530`) are not repeated here.

| name | kind | commit |
|---|---|---|
| `ActorList` | struct, 0xE8 | 3044a0e |
| `struct ObjPlane` | tag | 3044a0e |
| `MtxF` | struct `{ f32 m[4][4]; }` | a2a3a4a |
| `ActShad`, `ActBeh`, `ActStats`, `ActAnim` | structs | a2a3a4a |
| `struct StatsTrig`, `struct AnimSeg` | tags | a2a3a4a |
| `SfxSlot` | struct, 0x1C. `src/code_80179810.c` and `src/code_80197360.c`, both held when it was introduced, define it locally and must drop their definition when they meet the header | the commit that adds this row |

