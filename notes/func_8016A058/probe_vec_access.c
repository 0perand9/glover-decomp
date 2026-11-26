/* probe_vec_access.c -- three spellings of "d = ob->pos - S.pos" inside a
 * call-free loop with conditional arms, to show which one the ROM's
 * 0x80170A3C..0x80170DC0 shape comes from.  Standalone; compile with
 *
 *   cpp -nostdinc probe_vec_access.c -o p.i
 *   tools/sn272/cc1-sn0001 p.i -o p.s -O2 -G0 -quiet -da
 *
 * and read p.s (and p.i.loop for loop.c's movable decisions).  Measured
 * 2026-11-26 with cc1-sn0001:
 *
 *   fA  direct members      la $4,S+52 hoisted; in-loop 0($4) 4($4) 8($4)
 *   fB  inline function     x, y AND z hoisted as values (S+52, S+56, S+60)
 *   fC  pointer temporaries la $4,S+52 hoisted, in-loop x at 0($4);
 *                           y and z hoisted as VALUES, loaded absolutely
 *
 * The ROM is fC, register for register: $a3 = &pos, in-loop
 * "lwc1 $f2, 0($a3)", $f4/$f6 = y/z loaded "lui $at / lwc1 %lo($at)" in the
 * pre-header.  See HANDOFF.md, "The vector-access mechanism".
 */
typedef float f32; typedef int s32;
typedef struct { f32 x, y, z; } Vec3;
typedef struct { char pad[0x34]; Vec3 pos; char pad2[0x18]; Vec3 vel; } Scene;
typedef struct Ob { struct Ob *next; char pad[0x14]; s32 kind; char pad2[0x98]; Vec3 pos; } Ob;
extern Scene S;
extern Ob L;
extern s32 K;

/* A: direct member spelling */
void fA(void) {
    Vec3 d; Ob *ob;
    for (ob = L.next; ob != &L; ob = ob->next) {
        if (ob->kind == K) {
            d.x = ob->pos.x - S.pos.x; d.y = ob->pos.y - S.pos.y; d.z = ob->pos.z - S.pos.z;
            break;
        }
        if (ob->kind == 7) {
            d.x = ob->pos.x - S.pos.x; d.y = ob->pos.y - S.pos.y; d.z = ob->pos.z - S.pos.z;
        } else if (ob->kind == 9) {
            d.x = ob->pos.x - S.pos.x; d.y = ob->pos.y - S.pos.y; d.z = ob->pos.z - S.pos.z;
        }
    }
    use(&d);
}

/* B: inline helper taking pointers */
static __inline void vsub(Vec3 *r, Vec3 *a, Vec3 *b) {
    r->x = a->x - b->x; r->y = a->y - b->y; r->z = a->z - b->z;
}
void fB(void) {
    Vec3 d; Ob *ob;
    for (ob = L.next; ob != &L; ob = ob->next) {
        if (ob->kind == K) { vsub(&d, &ob->pos, &S.pos); break; }
        if (ob->kind == 7) { vsub(&d, &ob->pos, &S.pos); }
        else if (ob->kind == 9) { vsub(&d, &ob->pos, &S.pos); }
    }
    use(&d);
}

/* C: macro with pointer temporaries */
#define VSUB(r,a,b) { Vec3 *_r = (r), *_a = (a), *_b = (b); _r->x = _a->x - _b->x; _r->y = _a->y - _b->y; _r->z = _a->z - _b->z; }
void fC(void) {
    Vec3 d; Ob *ob;
    for (ob = L.next; ob != &L; ob = ob->next) {
        if (ob->kind == K) { VSUB(&d, &ob->pos, &S.pos); break; }
        if (ob->kind == 7) { VSUB(&d, &ob->pos, &S.pos); }
        else if (ob->kind == 9) { VSUB(&d, &ob->pos, &S.pos); }
    }
    use(&d);
}
