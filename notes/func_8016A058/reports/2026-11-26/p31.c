/* p31.c -- sec31's push-apart block (ROM 0x8016DB34..0x8016DD40) in isolation.
 * A = D_8029F978, B = D_802902D8, C = D_8028FA00 (Aud), E = D_802900E0.
 *
 *   ./show.sh p31.c [-DPTR] [-DSTORE='...'] [-DPOST='DZ DX DY'] [-DPRE=...]
 *
 * prints the address forms cse1 leaves in the block after the skipped if-block
 * and counts absolute / reg+offset member references in the final asm.
 *   -DPTR            y members through f32 pointers (the old pya/pyb spelling)
 *   -DSTORE='...'    body of the skipped if-block
 *   -DPOST='..'      statement order of the recomputation after the if-block
 *
 * Measured with cc1-sn0001 (z = unk034.z, 6 references in all):
 *   STORE = member stores (default)   post order x,y,z -> z at 4($reg) everywhere
 *                                     y,x,z / y,z,x    -> x and z at k($reg)
 *                                     x,z,y / z,x,y    -> x and z absolute
 *   STORE = scalar stores             no reload at all, x and z absolute
 *   STORE = h();                      same as member stores
 *   -DPTR                             x and z absolute in every order
 *
 * WHY (trace with the instrumented cse.c in ../gccdbg, CSEDBG=1): cse1 handles
 * the code after the if-block's join label three times -- twice on paths that
 * go AROUND the block, then once more as a block of its own.  In that last
 * scan the y access's fresh address pseudo (already rewritten to a copy of the
 * anchor, REG_EQUAL const) gives the anchor a known constant, so a later
 * (plus anchor 4) is folded to the constant by find_best_addr and then
 * replaced by the cheapest equivalent in the table -- the z address pseudo of
 * the first block, whose (plus anchor 4) form is not in this scan's table.
 * That keeps the old pseudo alive, and in cse2 its presence stops every
 * (plus anchor 4) from being refolded.  A sibling read BEFORE the anchor
 * access cannot be folded (the anchor's constant is not known yet) and stays
 * (plus anchor k), which cse2 turns back into an absolute address.
 */
typedef float f32; typedef int s32; typedef short s16; typedef unsigned char u8;
typedef struct { f32 x, y, z; } Vec3;
typedef struct { char pad[0x34]; Vec3 unk034; char pad2[0x18]; Vec3 unk058; char pad3[0x10]; f32 unk074; } Scene;
typedef struct Aud { Vec3 pos; u8 pad00C[0x130]; f32 unk13C; s16 unk140; } Aud;
extern Scene A, B;
extern Aud C;
extern f32 *E;
extern f32 FB3C; extern s16 FB40;
f32 sqrtf(f32);
s32 g(void);
void h(void);

#ifndef STORE
#define STORE C.unk140 = 2; C.unk13C = 0.0f;
#endif
#ifdef PTR
#define AY (*pa)
#define BY (*pb)
#elif defined(PTRS)
#define AY (((Vec3 *)pa)->x)
#define BY (((Vec3 *)pb)->x)
#else
#define AY A.unk034.y
#define BY B.unk034.y
#endif
#define DX sp28.x = B.unk034.x - A.unk034.x;
#define DY sp28.y = BY - AY;
#define DZ sp28.z = B.unk034.z - A.unk034.z;
#ifndef PRE
#define PRE DX DZ DY
#endif
#ifndef POST
#define POST DX DY DZ
#endif
void f(void) {
    Vec3 sp28; f32 k, kd; f32 *pa, *pb;
    h2(&sp28);
    if (g() == 0) { h(); return; }
#if defined(PTR) || defined(PTRS)
    pa = &A.unk034.y; pb = &B.unk034.y;
#endif
    if (AY - BY < 6.0e1f) {
        PRE
        if (sp28.x * sp28.x + sp28.z * sp28.z < 2.5e2f) {
            k = (6.0e1f - (AY - BY)) / 1.2e2f;
            sp28.x = sp28.x * k;
            sp28.y = sp28.y * k;
            sp28.z = sp28.z * k;
            A.unk034.x = A.unk034.x + sp28.x;
            A.unk034.z = A.unk034.z + sp28.z;
            sp28.y = sp28.y + sp28.y;
            AY = AY + sp28.y;
            sp28.y = 0.0f;
            B.unk034.x = B.unk034.x - sp28.x;
            B.unk034.z = B.unk034.z - sp28.z;
            BY = BY - sp28.y;
            if (E[0x4F] <= 0.001) {
                STORE
            }
            POST
            kd = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
            if (kd < A.unk074) {
                kd = kd / A.unk074;
                A.unk058.x = A.unk058.x * kd;
                A.unk058.y = A.unk058.y * kd;
                A.unk058.z = A.unk058.z * kd;
            }
        }
    }
}
