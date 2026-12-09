/* func_801C3C34 (src/code_801C3710.c): loads one effect setting into the
 * buffers func_801C3AFC allocated. 185/185 under IDO 7.1 -O2 -mips2; held
 * only because IDO pools CONVERT (a double) into this object's .rodata at
 * 0x8010C200, which is still a blob. Needs, from the same file:
 *
 *   #define RANGE   2.0
 *   #define CONVERT 173123.404906676
 *
 * One u16 index serves both loops: the ROM keeps the clear loop's counter
 * and the section loop's in the same $s2 and re-zeroes it between them.
 */

void func_801C3C34(s32 *params) {
    u16 i;
    u16 j;
    ALDelay *d;
    ALFx *r = &D_802AD370.synth->auxBus->fx[0];

    j = 0;
    r->section_count = params[j++];
    r->length = params[j++];

    r->delay = D_802AD370.delay;
    r->base = D_802AD370.base;
    r->input = r->base;

    for (i = 0; i < r->length; i++) {
        r->base[i] = 0;
    }

    for (i = 0; i < r->section_count; i++) {
        d = &r->delay[i];

        d->input = params[j++];
        d->output = params[j++];
        d->fbcoef = params[j++];
        d->ffcoef = params[j++];
        d->gain = params[j++];

        if (params[j]) {
            d->rsinc = ((((f32)params[j++]) / 1000) * RANGE) / D_802AD370.synth->outputRate;
            d->rsgain = (((f32)params[j++]) / CONVERT) * (d->output - d->input);
            d->rsval = 1.0;
            d->rsdelta = 0;
            d->rs = D_802AD370.rs;
            d->rs->state = D_802AD370.rsState;
            d->rs->delta = 0;
            d->rs->first = 1;
        } else {
            d->rs = NULL;
            j += 2;
        }

        if (params[j]) {
            d->lp = D_802AD370.lp;
            d->lp->fstate = D_802AD370.lpState;
            d->lp->fc = params[j++];
            _init_lpfilter(d->lp);
        } else {
            d->lp = NULL;
            j++;
        }
    }
}
