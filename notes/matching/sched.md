# sched.c: matching notes

Moved out of `src/game/sched.c` in refactor step 2 (2026-12-10).

## the #ident pair

The head of this object's .rodata run (run 32): the unreferenced
"$Revision:" pair every source file in this ROM emits, as the two `#ident`
lines it came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.

## Sched

The SDK's OSSched in shape: two message words, the task and event queues,
three threads, the client list and the running tasks. GameCtx is the same
record as schedCreate saw it (merged into Sched 2026-12-12). The threads
are OSThread members (PR/os_thread.h): 0x154 + 4 is the 8-byte alignment
of the first, which is why the record has a hole there.

## .bss

THIS OBJECT'S UNINITIALISED GLOBALS (part): its .bss from 0x80292C10 to
0x80296C30, in the order they are defined here (first declarations;
COMM_IN_ORDER keeps it; include/sched.h declares none of them).
notes/DATA_HIGH_EXTENTS.md has the extent.
 - D_80292C10, a byte, is also the top of the third thread's stack, which
   lies below it; that stack's base, and so its size, is not shown, and it
   is not defined here.
 - D_80292C18 is the 0x14-byte mode record schedTimerLoop copies in and
   out; 8 bytes or more, so on 8 behind the byte.
 - gSchedAudioStack and gSchedEventStack are the second and first threads' stacks,
   0x2000 bytes each: each thread is given the end of its own, which is the
   next variable's address (0x80294C30, 0x80296C30).

## memcpy

Declared here rather than from <string.h>, and deliberately without
const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
calls libc/string.c's out-of-line copy at 0x801D211C instead. A
prototype that conflicts with the builtin is what keeps the call.

## .data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFC90,
0x801EFCA0), DEFINED here in the ROM's order (glover.yaml;
notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
the rules). The order of these lines is the layout; the byte at 0x801EFC93
is cc1's `.align 2` ahead of the array.

A countdown (0x14 when armed), the current interval and the interval it
is reset to, which seven other files set to 2 or 3 (include/sched.h
declares gFrameInterval).

## gSchedFrameMsg

Handed to schedBroadcast as its record. Four bytes by extent.

## gSchedRetraceCount, gSchedTimerCount

Two pairs of frame counters, the second pair for the other mode.

## forward declarations

Forward declarations for functions defined in this file,
generated from the definitions so they cannot drift.

## schedSetRetraceCount: the object's head

This object's head was corrected from 0x8017F25C (12 mod 16, which no
object start in this ROM is) down to 0x8017F200, so schedSetRetraceCount is this
object's FIRST function.  The mechanism is the optimisation level:
schedSetRetraceCount builds an -O0 frame pointer (`addu $fp,$sp,$zero`) and the
function ending at 0x8017F1F8 below it does not, holding $s0-$s3 and
$f20/$f21 across calls instead.  0x03A0F021 occurs 12 times in this object
and not once in 0x8015C350-0x8017F200.  See glover.yaml and
notes/MAIN1D_CARVE.md.

## Statics (refactor step 2)

Used by this file alone and `static`, each measured byte-identical (only the
binding differs): gPreNmiCountdown, gFrameIntervalCur, gSchedFrameMsg,
gSchedRetraceCount, gSchedTimerCount (.data); D_80292C10 and gSchedEventStack
(.bss); schedSetRetraceCount, schedEventThread, schedRemoveClient,
schedBroadcast, schedAudioThread, schedGfxThread, schedWaitFramebuffer,
schedTimerLoop.

Measured NOT neutral, so global (notes/BSS_ALIGNMENT.md):
- `D_80292C18` (0x14 bytes) sits on 8 directly behind the one-byte
  D_80292C10. As a static it aligns to 4: the .bss shrinks by 8 (0x4020 ->
  0x4018), it moves to 0x80292C14 and everything behind it by 4, and
  schedCreate's and schedEventThread's relocations change.
- `gSchedAudioStack` (0x2000 bytes) starts on 8 at 0x80292C30, behind
  D_80292C18's end at 0x80292C2C. As a static it moves to 0x80292C2C and
  schedCreate's stack pointer changes.
So under the alignment rule the ROM shows both as globals.

## Names

The event messages are the SDK sample scheduler's (VIDEO_MSG 666 ..
PRE_NMI_MSG 669) and the event numbers the SDK's (OS_EVENT_SP 4, OS_EVENT_DP 9,
OS_EVENT_PRENMI 14). SC_SWAPBUFFER is the sample's OS_SC_SWAPBUFFER (0x40),
tested before osViSwapBuffer. schedCreate's three constants are a VI field
record's vStart (0x3C << 16 | 0x258) and the Y scale 0.88: D_801F47B8 is
D_801F4790 + 0x28, i.e. the first OSViFieldRegs of an OSViMode (0x50 bytes,
the common registers 0x24 bytes behind the type word), and ModeInfo's unk08 is
the vStart register.
