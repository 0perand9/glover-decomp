/* env.c -- libaudio's envelope mixer, the per-voice pan/volume stage of the
 * synthesis graph. vram 0x801C9300-0x801C9D00, four functions.
 *
 * Written as the SDK's own source rather than as recovered C. The object names
 * itself: alEnvmixerPull and _pullSubFrame both hand the pair ("EX", "env.c")
 * and a line number to the assert handler at 0x801CA030, which is the IRIX
 * assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. The
 * names, signatures and ALEnvMixer layout are the SDK's, cross-checked against
 * decompals/ultralib (SDK 2.0I-2.0L), whose src/audio/env.c carries this exact
 * filename.
 *
 * TWO DIFFERENCES FROM 2.0I, both recorded rather than smoothed over:
 *
 *  1. 2.0I's env.c holds seven functions -- alEnvmixerPull, alEnvmixerParam,
 *     _pullSubFrame, _getRate, _getVol, _frexpf and _ldexpf. This object holds
 *     four. _getRate is not missing: it is at 0x801C9D24, in the object ABOVE
 *     this one, and _pullSubFrame calls across the object boundary to reach it.
 *     The boundary is not a guess -- that function's constants are a log2 table
 *     starting at 0x8010C4F0, which is 16-aligned where every rodata section
 *     start in this region is, while this object's own pool at 0x8010C4D8 is
 *     only 8-aligned and so cannot begin a section. So in Glover's SDK the rate
 *     and volume helpers had not yet been folded into env.c.
 *
 *  2. _frexpf survives here with no caller anywhere in the ROM -- its only user
 *     would have been _getRate/_getVol, which now live elsewhere. gcc 2.7 emits
 *     an unreferenced static, so this is exactly what the source below produces.
 *
 * .rodata run 0x8010C480-0x8010C4F0: the assert pair, alEnvmixerPull's
 * 17-entry jump table at 0x8010C490 -- which is what fixes the AL_FILTER_*
 * numbering at 0..16 with no gaps -- then _frexpf's 1.0/0.5/0.5 pool. The two
 * big functions are still assembly, so the run still comes from the data
 * segment and this file emits none of it.
 */
#include "synthInternals.h"
#include <assert.h>

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/alEnvmixerPull.s")

/* Param handler. AL_FILTER_SET_SOURCE rebinds the upstream filter;
 * AL_FILTER_ADD_UPDATE appends a parameter message to the pending list;
 * AL_FILTER_RESET and AL_FILTER_START latch state and then also pass the
 * request upstream, as does every unrecognised paramID.
 *
 * The two views of the same pointer are load-bearing, not cosmetic: `filter`
 * reaches this object both as an ALFilter -- the generic header every filter
 * in the graph shares -- and as the concrete ALEnvMixer. cse canonicalises
 * every reference along the dispatch path onto `f`, so `e` keeps its own
 * pseudo at exactly one site: the `e->ctrlTail = param` after the if/else
 * merge label, which cse's path from the entry block cannot reach. `f`
 * coalesces with the incoming $a0 and `e` lands in $v1, and its entry copy is
 * what reorg drops into the first dispatch branch's delay slot -- the ROM's
 * `addu $v1, $a0, $zero` plus `sw $a2, 0x40($v1)`. Written with one view the
 * function is exactly one instruction shorter. */
s32 alEnvmixerParam(void *filter, s32 paramID, void *param)
{
    ALEnvMixer *e = (ALEnvMixer *)filter;
    ALFilter   *f = (ALFilter *)filter;

    switch (paramID) {
        case AL_FILTER_SET_SOURCE:
            f->source = (ALFilter *)param;
            break;
        case AL_FILTER_ADD_UPDATE:
            if (e->ctrlTail != NULL) {
                e->ctrlTail->next = (ALParam *)param;
            } else {
                e->ctrlList = (ALParam *)param;
            }
            e->ctrlTail = (ALParam *)param;
            break;
        case AL_FILTER_RESET:
            e->first = 1;
            e->motion = AL_STOPPED;
            e->volume = 1;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        case AL_FILTER_START:
            e->motion = AL_PLAYING;
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
        default:
            if (f->source != NULL) {
                (*f->source->setParam)(f->source, paramID, param);
            }
            break;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/_pullSubFrame.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/env/_frexpf.s")
