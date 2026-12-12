/* Probe: which phase and which order does -O2 use to hand out stack slots?
 *
 * This is the premise the `func_801835F4` `&sp38` exclusion rests on, so it is
 * worth being able to re-run rather than argued about.  MATCHING_GUIDE.md's
 * "stack-slot assignment at -O2 is two-phase" entry had never been separately
 * verified, and a candidate whose scalars happen to be declared in first-use
 * order cannot distinguish the two rules -- both then agree.
 *
 * Run it:
 *     cpp -nostdinc probe_stack_slots.c -o /tmp/p.i
 *     tools/sn272/cc1-sn0001 /tmp/p.i -o /tmp/p.s -O2 -G0 -quiet
 *     grep -E '^[abc]:|\.frame|addu\s+\$[0-9]+,\$sp' /tmp/p.s
 *
 * Measured with cc1-sn0001, args area 16 in all three so vars start at $sp+16:
 *
 *   a:  h = sp+16   v = sp+32   x = sp+48      (vars = 40)
 *   b:  h = sp+16   v = sp+32   x = sp+48      (vars = 40)
 *   c:  h = sp+16   y = sp+32   x = sp+36      (vars = 24)
 *
 * Conclusions:
 *
 *  - a vs b: the scalar `x` is declared FIRST in both, and in `a` its address
 *    is also taken FIRST, yet it still lands ABOVE both arrays.  So the BLK
 *    phase really does run first and declaration order does not promote a
 *    scalar into it.
 *  - c: two scalars declared `x, y` but used `y, x`.  `y` gets the lower slot,
 *    so the scalar phase is FIRST-USE order, not declaration order.
 *  - a: `v` is 12 bytes and sits at vars+16, i.e. the BLK phase rounds each
 *    object's SIZE up to 8 (12 -> 16), it does not merely align the following
 *    offset.  That is why a BLK local's declared size is only recoverable
 *    modulo 8 from a frame: vars+16 for `h` is consistent with s16[5]..s16[8].
 *  - c: `y` at vars+16 and `x` at vars+20 -- the scalar phase aligns to the
 *    object's own mode only, with no rounding to 8.
 */

typedef signed short s16;
typedef int s32;
typedef float f32;

extern void cp(void *, void *, s32);
extern void use(s32, void *, s32);
extern void usef(f32);
extern void *P;

/* scalar declared BEFORE the arrays, and its address taken FIRST */
void a(void)
{
    s32 x;
    s16 h[8];
    f32 v[3];
    cp(&x, P, 4);
    cp(h, P, 16);
    cp(v, P, 12);
    use(x, h, h[0]);
    usef(v[0]);
}

/* same declarations, scalar's address taken LAST */
void b(void)
{
    s32 x;
    s16 h[8];
    f32 v[3];
    cp(h, P, 16);
    cp(v, P, 12);
    cp(&x, P, 4);
    use(x, h, h[0]);
    usef(v[0]);
}

/* two scalars declared in one order, first used in the other */
void c(void)
{
    s32 x;
    s32 y;
    s16 h[8];
    cp(h, P, 16);
    cp(&y, P, 4);
    cp(&x, P, 4);
    use(x, h, y);
}
