/*
 * func_801BC240 (src/code_801BB710.c) -- 127/127 in tools/try_match.sh
 * (AS_OPT=-O1, '-O2 -G0'), NOT linkable yet: the 1.0f it passes twice is the
 * literal D_8010C010 in run 50, still inside the uncarved rodata subsegment
 * main_rdata2c2f (glover.yaml). Made C, cc1 pools its own 1.0f into this
 * TU's .rodata and the ROM shifts by 4. Needs run 50 carved first.
 *
 * Context it needs (private to the TU, nothing in include/):
 *   - Entry: src/code_80145680.c's queued text entry (next, prev, text[0x40]
 *     at 8, x at 0x48, y, scaleX at 0x50, scaleY at 0x54, ...); D_801F21A4 is
 *     an Entry * (the scrolling code text), func_801469E4 returns one.
 *   - MIN/MAX as in src/code_8011C7F0.c: ((a) < (b) ? (a) : (b)) and
 *     ((a) > (b) ? (a) : (b)).
 *   - extern u8 D_802AB000[]; extern Entry *D_801F21A4;
 *     extern s32 D_801F21A8, D_801F2638, D_801F2194;
 *     Entry *func_801469E4(s16, s16, u8, u8, u8, u8, f32, f32, u8, void *, u8);
 *     void func_80145CEC(Entry *);
 *
 * Levers, each measured: MAX(1, d) not MAX(d, 1) (81-99 vs 22); the clamp
 * with (x - 160) / 2 written inline, not through a local (which leaves the
 * `move $a3,$a1` out of the bnez slot, 122/127); the alpha MIN(..., 255)
 * inline in the call, not a local clamped by an if (99/127).
 */
void func_801BC240(void) {
    s32 x;

    func_80145680(0);
    x = D_801F21A4->x + func_80145928(D_801F21A4->text, D_801F21A4->scaleX, D_801F21A4->scaleY) / 2;
    if (x > 160) {
        D_801F21A4->x -= MIN(MAX(1, (x - 160) / 2), 50);
    } else {
        if (D_801F21A8++ > D_801F2638) {
            D_801F21A4->x -= (D_801F21A8 - D_801F2638) * 3;
        }
        if (D_801F21A4->x < -480) {
            func_80145CEC(D_801F21A4);
            D_801F21A4 = NULL;
        }
    }
    func_80145680(1);
    func_801469E4(0x70, 200 - D_801F21A8 * 2, 0xFF, 0xFF, 0xFF, MIN(0x1FE - D_801F21A8 * D_801F2194, 255), 1.0f, 1.0f, 1,
                  D_802AB000, 0);
    if ((D_802004E0 & 1) && D_801F21A8 >= 3) {
        func_8014E8B4(func_80147000(60) + 130, 200 - D_801F21A8 * 2, 2, 0);
    }
}
