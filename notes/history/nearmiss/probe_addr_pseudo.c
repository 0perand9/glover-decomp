/* Probe: when does the address of a stack local become a pseudo, and so get
 * CSE'd across a call?  Used to close func_80184FC0 at 199/203.
 *
 *   cpp -nostdinc -Iinclude -I. notes/history/nearmiss/probe_addr_pseudo.c -o x.i
 *   tools/sn272/cc1-sn0001 x.i -o x.s -O2 -G0 -quiet
 *
 * pA -- Vec3f is the SECOND BLK local (frame-vars offset 8). Its address is
 *       `(plus (reg 69) 8)`, force_operand allocates a pseudo, and cse merges
 *       the second reference:  addu $17,$sp,24 / move $4,$17 / move $5,$17.
 *       THREE instructions for two uses.
 * pB -- Vec3f is the FIRST BLK local (frame-vars offset 0). Its address is the
 *       bare virtual-stack-vars REG, force_operand returns it unchanged, no
 *       pseudo is ever created, and each use instantiates its own address:
 *       addu $4,$sp,16 ... addu $5,$sp,16.  TWO instructions.
 *
 * Both uses sit in one cse basic block with a conditional branch and a call
 * between them, so this isolates the pseudo, not the block structure. pB is
 * the ROM's shape at 0x80185280/0x801852CC; pA is what any spelling of
 * func_80184FC0 can produce, because that function's frame forces the Vec3f
 * to be the second BLK local.
 */
#include "common.h"
typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;
extern void memcpy(void *d, void *s, s32 n);
extern void snk(s16 a, Vec3f *v, s16 b, s16 c);

/* A: two &v uses, v is the 2nd BLK local, conditional branch between */
s32 pA(u8 **pp) {
    u16 h[2];
    Vec3f v;
    s16 q[3];
    memcpy(&q[0], *pp, 2); *pp += 2;
    memcpy(&v, *pp, 0xC);  *pp += 0xC;
    h[0] = 1;
    if (q[0] != 7 && q[0] != 9) {
        snk(q[0], &v, q[1], q[2]);
    }
    return 1;
}

/* B: v is the 1st BLK local */
s32 pB(u8 **pp) {
    Vec3f v;
    u16 h[2];
    s16 q[3];
    memcpy(&q[0], *pp, 2); *pp += 2;
    memcpy(&v, *pp, 0xC);  *pp += 0xC;
    h[0] = 1;
    if (q[0] != 7 && q[0] != 9) {
        snk(q[0], &v, q[1], q[2]);
    }
    return 1;
}
