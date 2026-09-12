/* sl.c -- libaudio's open/close entry points and its list primitives.
 * vram 0x801CB190-0x801CB23C, four functions, all C here.
 *
 * Boundaries: both seams are real pads -- 8 bytes ending at 0x801CB190 below
 * (save.c sits under it) and 4 bytes at 0x801CB23C above, in a region where
 * functions are only 4-aligned. The three interior starts are all at non-16
 * aligned addresses (0x801CB1BC, 0x801CB1EC, 0x801CB20C), so every one of them
 * is certainly interior and the four functions are certainly one object.
 *
 * The object emits no .rodata, so the file name is the reference
 * decompilations'. The function names are pinned by the call graph rather than
 * by any string: 0x801CB190 is the only writer of the library's single global
 * at 0x801F46D0 and the only caller of alSynNew, 0x801CB1BC is the only caller
 * of alSynDelete and the only place that clears the global, and the two list
 * primitives are called from synthesizer.c's free-list handling.
 *
 * alGlobals itself is left to the data splat. The reference's sl.c defines it
 * (`ALGlobals *alGlobals = 0;`), but a zero-initialised global lands in .bss
 * and the data segment holding 0x801F46D0 is not carved yet, so which object
 * owns that word is not decided here.
 *
 * The list primitives pin ALLink's layout: alLink writes the argument `to`
 * into +0x04 of the new node and `to`'s old successor into +0x00, so +0x00 is
 * next and +0x04 is prev. Both of alLink's reads of `to->next` are in the ROM
 * because `ln` and `to` may alias, so the compiler cannot reuse the first.
 */
#include "synthInternals.h"

void alInit(ALGlobals *g, ALSynConfig *c)
{
    if (!alGlobals) {
        alGlobals = g;
        alSynNew(&alGlobals->drvr, c);
    }
}

void alClose(ALGlobals *glob)
{
    if (alGlobals) {
        alSynDelete(&glob->drvr);
        alGlobals = 0;
    }
}

void alLink(ALLink *ln, ALLink *to)
{
    ln->next = to->next;
    ln->prev = to;
    if (to->next)
        to->next->prev = ln;
    to->next = ln;
}

void alUnlink(ALLink *ln)
{
    if (ln->next)
        ln->next->prev = ln->prev;
    if (ln->prev)
        ln->prev->next = ln->next;
}
