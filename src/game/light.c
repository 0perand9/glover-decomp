#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "actor.h"
#include "anim.h"
#include "camera.h"
#include "draw.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "objbank.h"
#include "platform.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "PR/gbi.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80297C30,
 * 0x80299208), in the order include/variables.h declares them (address
 * order; COMM_IN_ORDER keeps it). Every gap is the global ladder's: the
 * four bytes at 0x80297C34 put the light slots (8-aligned SDK Lights) on 8
 * (notes/DATA_HIGH_EXTENTS.md). */
s32 D_80297C30;
Light gLightBuf[100][2];
u8 gAmbientR;
u8 gAmbientG;
u8 gAmbientB;
Texture *gRibbonTex;
Lights D_802988C0;
Vec3f gRibbonPoints[14];
Ribbon gRibbons[50];
Lights gLights;

/* THIS OBJECT'S INITIALISED GLOBAL: its .data, the one word at 0x801EFD50
 * (glover.yaml; notes/DATA_HIGH_EXTENTS.md). The next free entry of
 * gLightBuf, 0..99 (lightsEmit). include/variables.h declares it. */
s32 gLightBufCount = 0;

/* One entry of either registry. The list links are the first two words, so
 * (LightNode *)&list is itself a usable sentinel node. */


/* The SDK light records the RSP consumes (PR/gbi.h). gLightBuf is 0xC80
 * bytes, exactly 100 slots of two lights (one per viewport, indexed by
 * gFrameIndex); the next symbol, gAmbientR, starts right after it. */

/* Same layout the byte-exact draw.c and screen.c recovered.
 * The `enable` flag at +3 is what splat calls D_801ED403; spelling it as the
 * member is what the ROM's schedule requires -- a struct reference conflicts
 * with the display-list stores made through a Gfx *, so the load cannot float
 * above them the way a bare scalar's would. */




/* ribbonDraw's vertex cursor (advanced by 2n+2 per ribbon), point-chain
 * scratch (n <= 13, 14 slots) and the angle the sideways offset is rotated by. */
extern Vtx *gVtxHead;


extern Gfx *gDisplayListHead;
extern Fog gFog;


extern s32 sprintf(void *buf, void *fmt, ...);
extern void texLoad(Texture *arg0);
extern void ribbonDraw(Vec3f *pos, Vec3f *dir, u8 arg2, u8 arg3, u8 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8);

f32 sqrtf(f32 x);

void lightTurn(LightNode *n);
void lightFadeStep(LightNode *n);

/* The head of this object's .rodata run (rcsid run 36, ROM 0xA4F0..0xA590):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. Until
 * this was done the pair was a GLOBAL_ASM pragma for D_801094F0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void lightsInit(void) {
    LightNode *sentinel = &gLights.list.sentinel;

    gLights.list.sentinel.prev = sentinel;
    sentinel->next = sentinel;
    gLights.list.count = 0;
}

void func_80188FB4(void) {
    LightNode *sentinel = &D_802988C0.list.sentinel;

    D_802988C0.list.sentinel.prev = sentinel;
    sentinel->next = sentinel;
    D_802988C0.list.count = 0;
}

void lightAdd(LightNode *n) {
    LightNode *head = gLights.list.sentinel.next;

    if (gLights.list.count < 7 && n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = gLights.list.count;
        gLights.list.count = gLights.list.count + 1;
    }
}

/* Declared inline, and genuinely inlined into lightsUpdate below: that call
 * site has this whole body open-coded, down to spilling the parameter to its
 * own stack slot for jfree. A non-static "__inline" still emits the
 * out-of-line copy the rest of the game calls. */
__inline void lightFree(LightNode *n) {
    if (n->next != NULL) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        gLights.list.count = gLights.list.count - 1;
        n->next = NULL;
    }
    jfree(&n);
}

void func_80189098(LightNode *n) {
    LightNode *head = D_802988C0.list.sentinel.next;

    if (n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = D_802988C0.list.count;
        D_802988C0.list.count = D_802988C0.list.count + 1;
    }
}

/* Initialise one entry: the two colour triples arrive as u8 components and are
 * converted to float, the three UV copies all start at the same value. */
void lightSet(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate) {
    n->cur.x = r;
    n->cur.y = g;
    n->cur.z = b;
    n->tgt.x = r2;
    n->tgt.y = g2;
    n->tgt.z = b2;
    n->rate = rate;
    n->angle[0] = u;
    n->angleTo[0] = u;
    n->angle[1] = v;
    n->angleTo[1] = v;
    n->angleRest[0] = u;
    n->angleRest[1] = v;
    lightTurn(n);
    n->unk09 = 0;
}

void lightFill(Light *t, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2) {
    t->l.col[0] = r;
    t->l.col[1] = g;
    t->l.col[2] = b;
    t->l.pad1 = 0;
    t->l.colc[0] = r;
    t->l.colc[1] = g;
    t->l.colc[2] = b;
    t->l.pad2 = 0;
    t->l.pad3 = 0;
    t->l.dir[0] = r2;
    t->l.dir[1] = g2;
    t->l.dir[2] = b2;
}

void lightsSetAmbient(Lights *t, u8 r, u8 g, u8 b) {
    t->a.l.col[0] = r;
    t->a.l.col[1] = g;
    t->a.l.col[2] = b;
    t->a.l.pad1 = 0;
    t->a.l.colc[0] = r;
    t->a.l.colc[1] = g;
    t->a.l.colc[2] = b;
    t->a.l.pad2 = 0;
    gAmbientR = r;
    gAmbientG = g;
    gAmbientB = b;
}

/* Emits this frame's lights. Each live registry entry becomes one 12-byte
 * Light in the gLightBuf buffer plus a gSPLight referring to it, and the
 * ambient at &gLights closes the list. gLightBufCount is the global light
 * counter, capped at 100 slots. The arg0->unk28 & 0x10000 arm skips entries
 * flagged unk09 == 2 and so emits count - unk5A lights, which is the count
 * lightsUpdate maintains in unk5A.
 *
 * Three spellings the ROM's codegen pins down:
 *
 * - gLightBufCount and gFrameIndex are read into locals *before* the six float
 *   conversions. The ROM's two loads sit in the loop body's first basic block
 *   while the shift-and-add forming the light address sits in the join block
 *   after the last conversion, and a single &gLightBuf[gLightBufCount][...]
 *   cannot straddle a basic-block boundary (fixuns_truncsfsi2 is a
 *   define_expand with real labels, so each conversion ends a block).
 *
 * - the light address adds the array base *last*, (idx*32 + sub*16) + base.
 *   &gLightBuf[idx][sub] folds the other way, to idx*32 + (sub*16 + base),
 *   and costs 42 words. The gSPLight argument below is written with the array
 *   form precisely because the ROM emits that second association there.
 *
 * - every local is function-scope, which is what stops sched1 from promoting
 *   the "l =" insn. With a block-scope Light *l the pseudo has a single set,
 *   adjust_priority plants it immediately before its first use, and the
 *   0x03000010 constant is pushed to the head of the block ahead of the
 *   address -- which then takes $a3 away from idx and rotates four more
 *   registers. */
void lightsEmit(Actor *arg0) {
    LightNode *n;
    s32 num;
    Light *l;
    s32 idx;
    s32 sub;
    u8 r;
    u8 g;
    u8 b;
    u8 dx;
    u8 dy;
    u8 dz;

    num = 1;
    if (gLightBufCount >= 100) {
        return;
    }
    if (arg0->flags & 0x10000) {
        { Gfx *g = gDisplayListHead; g->w0 = 0xBC000002; g->w1 = (gLights.list.count - gLights.list.unk5A + 1) * 32 - 0x80000000; gDisplayListHead = g + 1; }
        for (n = gLights.list.sentinel.next; n != &gLights.list.sentinel; n = n->next) {
            if (n->unk09 != 2) {
                idx = gLightBufCount;
                sub = gFrameIndex;
                r = n->cur.x;
                g = n->cur.y;
                b = n->cur.z;
                dx = n->dir.x;
                dy = n->dir.y;
                dz = n->dir.z;
                l = (Light *)((u8 *)gLightBuf + (idx * 32 + sub * 16));

                l->l.col[0] = r;
                l->l.col[1] = g;
                l->l.col[2] = b;
                l->l.pad1 = 0;
                l->l.colc[0] = r;
                l->l.colc[1] = g;
                l->l.colc[2] = b;
                l->l.pad2 = 0;
                l->l.pad3 = 0;
                l->l.dir[0] = dx;
                l->l.dir[1] = dy;
                l->l.dir[2] = dz;
                { Gfx *g2 = gDisplayListHead++; g2->w0 = 0x03000010 | (((0x86 + (num - 1) * 2) & 0xFF) << 16); g2->w1 = (u32)&gLightBuf[gLightBufCount][gFrameIndex]; }
                num++;
                gLightBufCount = gLightBufCount + 1;
                if (gLightBufCount >= 100) {
                    return;
                }
            }
        }
    } else {
        { Gfx *g = gDisplayListHead; g->w0 = 0xBC000002; g->w1 = (gLights.list.count + 1) * 32 - 0x80000000; gDisplayListHead = g + 1; }
        for (n = gLights.list.sentinel.next; n != &gLights.list.sentinel; n = n->next) {
            idx = gLightBufCount;
            sub = gFrameIndex;
            r = n->cur.x;
            g = n->cur.y;
            b = n->cur.z;
            dx = n->dir.x;
            dy = n->dir.y;
            dz = n->dir.z;
            l = (Light *)((u8 *)gLightBuf + (idx * 32 + sub * 16));

            l->l.col[0] = r;
            l->l.col[1] = g;
            l->l.col[2] = b;
            l->l.pad1 = 0;
            l->l.colc[0] = r;
            l->l.colc[1] = g;
            l->l.colc[2] = b;
            l->l.pad2 = 0;
            l->l.pad3 = 0;
            l->l.dir[0] = dx;
            l->l.dir[1] = dy;
            l->l.dir[2] = dz;
            { Gfx *g2 = gDisplayListHead++; g2->w0 = 0x03000010 | (((0x86 + (num - 1) * 2) & 0xFF) << 16); g2->w1 = (u32)&gLightBuf[gLightBufCount][gFrameIndex]; }
            num++;
            gLightBufCount = gLightBufCount + 1;
            if (gLightBufCount >= 100) {
                return;
            }
        }
    }
    { Gfx *g = gDisplayListHead; g->w0 = 0x03000010 | (((0x84 + num * 2) & 0xFF) << 16); g->w1 = (u32)&gLights; gDisplayListHead = g + 1; }
    D_80297C30 = arg0->flags;
}

/* Per-frame update over the whole registry: age each entry out, drop the ones
 * whose colour has faded to nothing, and re-evaluate the rest. */
void lightsUpdate(void) {
    LightNode *n;
    LightNode *next;

    gLights.list.unk5A = 0;
    for (n = gLights.list.sentinel.next; n != &gLights.list.sentinel; n = next) {
        next = n->next;
        if (n->life > 0) {
            n->life = n->life - 1;
            if (n->life == 0) {
                n->tgt.x = n->tgt.y = n->tgt.z = 0.0f;
            }
        } else if (n->life == 0) {
            if (sqrtf(n->cur.x * n->cur.x + n->cur.y * n->cur.y + n->cur.z * n->cur.z) < 1.0f) {
                lightFree(n);
                continue;
            }
        }
        if (n->unk09 == 2) {
            gLights.list.unk5A = gLights.list.unk5A + 1;
        }
        lightTurn(n);
        lightFadeStep(n);
    }
}

/* Per-frame turn of one light: add the two spin rates to the angle pair
 * (uv), step each angle towards its target (duv) by at most unk54 either way,
 * wrap it, and rebuild the light's direction as (0, 0, 127) rotated by the
 * two angles.
 *
 * The clamp is `angle += cond ? a : b`, one statement per sign of the
 * difference, and the ROM says so: fold distributes the `+` over the ?: with
 * the left operand in a SAVE_EXPR, which is the one construct that loads
 * n->uv[i] ONCE ahead of the inner branch (0x80189984, 0x801899A4, each
 * between the compare and its bc1) and then adds in both arms (0x80189994 /
 * 0x801899B8, and the `+ -unk54` arm folded to the sub.s at 0x801899B4). The
 * same statement accounts for the pointer: the lvalue's address is taken
 * before the right-hand side is expanded, once per outer arm, and after
 * loop.c reduces it that is the `addu $v0,$s1,$zero` in the two branch delay
 * slots (0x8018998C, 0x801899AC) feeding the single cross-jumped store at
 * 0x801899BC. Written as four `n->uv[i] = t + ...` assignments under nested
 * ifs it is 82 instructions against the ROM's 84, with three loads; with an
 * explicit `f32 *u` it gets a second induction variable
 * (notes/nearmiss/README_code_80188F90.md has both). */
void lightTurn(LightNode *n) {
    Vec3f v;
    f32 d;
    s32 i;

    n->angle[0] += n->spinX;
    n->angle[1] += n->spinY;
    for (i = 0; i < 2; i++) {
        d = angleDiff(n->angleTo[i], n->angle[i]);
        if (0.0f < d) {
            n->angle[i] += (d < n->turnStep) ? d : n->turnStep;
        } else {
            n->angle[i] += (d < -n->turnStep) ? -n->turnStep : d;
        }
        n->angle[i] = angleWrap(n->angle[i]);
    }
    v.x = v.y = 0.0f;
    v.z = 127.0f;
    vec3RotateAxis(&v, &v, n->angle[0], 0);
    vec3RotateY(&v, &v, n->angle[1]);
    n->dir.x = v.x;
    n->dir.y = v.y;
    n->dir.z = v.z;
}

/* Step cur toward tgt by rate along the unit vector between them, clamping
 * each component at zero. */
void lightFadeStep(LightNode *n) {
    Vec3f d;

    d.x = n->tgt.x - n->cur.x;
    d.y = n->tgt.y - n->cur.y;
    d.z = n->tgt.z - n->cur.z;
    vec3Normalize(&d);
    d.x = d.x * n->rate;
    d.y = d.y * n->rate;
    d.z = d.z * n->rate;
    n->cur.x = n->cur.x + d.x;
    n->cur.y = n->cur.y + d.y;
    n->cur.z = n->cur.z + d.z;
    if (n->cur.x < 0.0f) {
        n->cur.x = 0.0f;
    }
    if (n->cur.y < 0.0f) {
        n->cur.y = 0.0f;
    }
    if (n->cur.z < 0.0f) {
        n->cur.z = 0.0f;
    }
}

void lightSetDir(Lights *g, s32 id, f32 u, f32 v, f32 w) {
    LightNode *n;

    for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
        if (n->id == id) {
            n->angleTo[0] = u;
            n->angleTo[1] = v;
            n->turnStep = w;
            debugPrint(sprintf(gDebugBuf, "new light direction %f %f\n", u, v));
            return;
        }
    }
}

void lightTurnBy(Lights *g, s32 id, f32 du, f32 dv) {
    LightNode *n;

    for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
        if (n->id == id) {
            n->angleTo[0] += du;
            n->angle[0] += du;
            n->angleTo[1] += dv;
            n->angle[1] += dv;
            n->angleTo[0] = angleWrap(n->angleTo[0]);
            n->angle[0] = angleWrap(n->angle[0]);
            n->angleTo[1] = angleWrap(n->angleTo[1]);
            n->angle[1] = angleWrap(n->angle[1]);
            return;
        }
    }
}

/* Emit the deferred effect requests. The whole display-list preamble is issued
 * once, on the first live slot found, which is what the `started` flag is for;
 * each live slot then ages by one frame. */
void ribbonsDraw(void) {
    s32 i;
    s32 started;

    started = 0;
    for (i = 0; i < 50; i++) {
        if (gRibbons[i].life != 0) {
            if (started == 0) {
                { Gfx *g = gDisplayListHead; g->w0 = 0xB6000000; g->w1 = 0x00020000; gDisplayListHead = g + 1; }
                if (gFog.enable != 0) {
                    { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0xC8104B50; }
                    { Gfx *g = gDisplayListHead++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
                } else {
                    { Gfx *g = gDisplayListHead++; g->w0 = 0xB900031D; g->w1 = 0x00504B50; }
                    { Gfx *g = gDisplayListHead++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
                }
                texLoad(gRibbonTex);
                started = 1;
            }
            ribbonDraw(&gRibbons[i].pos, &gRibbons[i].dir,
                          gRibbons[i].r, gRibbons[i].g,
                          gRibbons[i].b, gRibbons[i].segs,
                          gRibbons[i].flags, gRibbons[i].jitter,
                          gRibbons[i].width);
            gRibbons[i].life--;
        }
    }
}

/* ribbonQueue -- queue a ribbon request (pos -> dir) in the first free slot
 * of gRibbons[50], unless the segment midpoint is too far from the camera.
 * 118/118, byte-exact. Only caller: src/game/bullet.c.
 *
 * ROM map (vram):
 *   80189E78..80189EF4  prologue (arg4/arg5 lbu, arg6/arg7 lhu -- hence u8
 *                       and a 16-bit type in the definition; arg7's lhu does
 *                       NOT make it unsigned: it is only ever stored to the
 *                       16-bit unk1E, and with `s16 arg7` cc1 emits the same
 *                       lhu. Its sign is decided by the caller
 *                       buzzerUpdate in src/game/worldobj.c, which loads
 *                       the argument with lh, so s16. arg6 is stored to
 *                       unk1C the same way and nothing decides its sign;
 *                       u16 is kept), vec3Combine(&mid, pos, 0.5f,
 *                       dir, 0.5f); the two 0.5f are one pool entry
 *                       (D_80109540) -- identical f32 literals in one function
 *                       share a constant-pool slot.
 *   80189EF8..80189F04  vec3DistSq(&mid, &D_8028F914)
 *   80189F08..80189F2C  (f32)(gViewFar * gViewFar), c.lt.s, early return
 *   80189F30..80189F58  free-slot scan, unk1C (+0x1C) == 0, stride 0x28
 *   80189F5C            i == 50 -> return
 *   80189F64..80189F68  lui/addiu gRibbons into $a0 -- the standalone base
 *                       load that only `tbl = gRibbons` produces (see 2.)
 *   80189F6C..80189F8C  i*40 expansion, row = $v0 + $a0, .pos 3-word copy
 *   80189F90..80189FAC  addiu $a0,$a0,0xC (gRibbons+12 rewritten against the
 *                       live base), .dir 3-word copy
 *   80189FB0..8018A00C  unk18..unk1B sb, unk1E sh, unk20/unk24 swc1, unk1C sh
 *                       (symbol+%lo form: each store is its own gRibbons[i]
 *                       reference, not through tbl)
 *
 * Two spellings are forced by the ROM and are not free choices:
 *
 *  1. The guard is written call-first:
 *         if (vec3DistSq(...) > (f32)(gViewFar * gViewFar))
 *     With the int->float conversion spelled first its cvt.s.w result is live
 *     across the call, takes callee-saved $f20, pushes arg8/arg9 up to
 *     $f22/$f24, adds a second swc1/lwc1 save pair and grows the frame by 8.
 *     Measured: that alternate is not length-exact.
 *
 *  2. `tbl` holds the table base and the .pos copy goes through it. This is
 *     the POSITIVE reconstruction of a pointer local, proven by the
 *     scalar-pointer-holding-address law (one load / one base register for
 *     consecutive writes exactly when the write goes through a scalar pointer
 *     variable that holds the address), the same law that closed spDraw at
 *     813/813:
 *       - The ROM materialises the table base (lui/addiu gRibbons) into a
 *         register as a STANDALONE instruction before the i*40 expansion. An
 *         array reference can never do that: expand_expr's both_summands puts
 *         the MULT first in the address rtx ("put a multiplication first"),
 *         and force_operand expands operand 0 before forcing operand 1, so a
 *         plain gRibbons[i] always emits the symbol's lui/addiu immediately
 *         before the addu. A base register born early IS the trace of a
 *         pointer variable assigned the array.
 *       - Measured alternates (this pass, SEGSCORE, -O2 -G0):
 *         all ten stores on gRibbons[i] (no tbl) .......... 104/118
 *         `tbl = gRibbons;` assigned but unused ............ 104/118
 *           (flow deletes the dead local -- it must be USED)
 *         .pos AND .dir through tbl[i] ...................... 116 insns
 *           (cse shares one row address and reaches .dir at +0xC off
 *            it; the ROM's separate addiu $a0,$a0,0xC + addu is gone)
 *         every store through tbl[i] ........................ 100 insns
 *           (the eight scalar stores lose their symbol+%lo form)
 *         this spelling ..................................... 118/118
 *       Only the .dir copy on the symbol gives gRibbons+12 as a distinct
 *       constant, which cse then rewrites against the live base register
 *       as the ROM's `addiu $a0,$a0,0xC` (80189F90). The eight scalar
 *       stores keep the lui/addu $at/%lo form (80189FB0..) that only a
 *       symbol reference produces.
 *     cc1 -da `.sched` confirms sched1 reproduces generation order here
 *     (rank_for_schedule tie -> INSN_LUID), so the residual was a
 *     generation-order fact that only the pointer local supplies.
 *
 * unk1C is written LAST (8018A00C): ribbonsDraw treats a non-zero unk1C
 * as "slot live", so this sh is the publish store; moving it changes the
 * store order the ROM pins (all ten stores conflict through one symbol). */
void ribbonQueue(Vec3f *pos, Vec3f *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6, s16 arg7, f32 arg8, f32 arg9) {
    Vec3f mid;
    Ribbon *tbl;
    s32 i;

    vec3Combine(&mid, pos, 0.5f, dir, 0.5f);
    if (vec3DistSq(&mid, &gCamEye.pos) > (f32)(gViewFar * gViewFar)) {
        return;
    }
    for (i = 0; i < 50; i++) {
        if (gRibbons[i].life == 0) {
            break;
        }
    }
    if (i == 50) {
        return;
    }
    tbl = gRibbons;           /* standalone base-register load (see 2.) */
    tbl[i].pos = *pos;          /* row copy through the pointer local       */
    gRibbons[i].dir = *dir;   /* symbol form: gRibbons+12 -> addiu 0xC  */
    gRibbons[i].r = arg2;
    gRibbons[i].g = arg3;
    gRibbons[i].b = arg4;
    gRibbons[i].segs = arg5;
    gRibbons[i].flags = arg7;
    gRibbons[i].jitter = arg8;
    gRibbons[i].width = arg9;
    gRibbons[i].life = arg6; /* publish last: non-zero = slot live       */
}

/* ribbonDraw -- draw one deferred request as a two-vertex-wide jagged
 * ribbon. 606/606, byte-exact. Only caller: ribbonsDraw (once per live slot).
 *
 * Emits gDPSetPrimColor(r,g,b,0xFF), builds a chain of n+1 points from *pos to
 * *dir in gRibbonPoints[14], jitters the interior points by a random amount
 * scaled by the segment length, converts each point plus a sideways offset
 * (rotated by the angle D_8028F95C) into a pair of Vtx in *gVtxHead,
 * then emits gSPVertex(2n+2) and n pairs of G_TRI2 (0xB1) words.
 *
 * ROM map (vram; call-bounded segments as SEGSCORE splits them):
 *   8018A050..8018A1A8  prologue, PrimColor (0xFA000000), step = 1.0f / n
 *                       (D_80109544), chain ends, delta * step
 *   8018A1AC..8018A1FC  loop 1: dst/q element pointers (point chain)
 *   8018A200..8018A238  sqrtf (inline sqrt.s, NaN path calls func_801C4030)
 *   8018A23C..8018A270  step = |delta| * 1.4 * scale (double D_80109548)
 *   8018A274..8018A598  loop 2: jitter, flags & 4 / & 8 / else, nine
 *                       randInt calls (2147483648.0f = the (u32) cast's
 *                       fix-up constant), i == 1 || i == n-1 halving by 0.5
 *   8018A59C..8018A85C  loop 3: the Vtx pairs; first vertex 8018A5E8..8018A690,
 *                       width table 8018A694..8018A754, vec3RotateY at
 *                       8018A778, second vertex 8018A780..8018A850
 *   8018A860..8018A8B4  gSPVertex (0x04000000 | ...), gVtxHead += i * 2
 *   8018A8B8..end       loop 4: two G_TRI2 words per segment
 *
 * The closing fact (this pass): the six coordinate stores are written
 * `= (s32)<float>`. Without the cast the function is 593/606 at exact length,
 * and the 13 words are one phenomenon at two sites (8018A5E8, 8018A7C0): the
 * Vtx element address `addu $a0,$s0,$v0` lands after the trunc.w.s/mfc1
 * instead of before it, which also renames the converted value $v0 -> $v1.
 * Read off cc1 -dS (x.i.sched), basic block of the first vertex:
 *   - Assigning a float straight to an s16 field expands fix_truncsfsi2 with
 *     destination (subreg:SI (reg:HI n) 0). sched.c's birthing_insn_p only
 *     recognises (set (reg ...)) -- a SUBREG destination is never a birth, so
 *     that insn keeps its plain priority.
 *   - The address insn (set (reg:SI A) (plus s0 base)) IS a birth (single
 *     set, live below), so adjust_priority raises it to max_priority =
 *     LAUNCH_PRIORITY when it becomes ready; scheduling bottom-up, it is taken
 *     first and planted directly above the sh -- our wrong order.
 *   - With `(s32)` the conversion is (set (reg:SI t) (fix:SI ...)) and the sh
 *     stores (subreg:HI t). Now the fix is a birth too, both ready insns tie
 *     at LAUNCH_PRIORITY, and rank_for_schedule's tie-breaks take the
 *     conversion first: the ROM's lw / lwc1 / addu / trunc / mfc1 / sh.
 * The cast is applied uniformly to all six coordinates (x/y/z of both
 * vertices) -- one consistent spelling, not a per-site patch. Measured: the
 * cast on x alone (both vertices) is also 606/606, because y/z already come
 * out in ROM order (their address is the cse-shared $a0, no new birth);
 * neither form changes any other word. The uniform form is the one landed
 * since it is the natural source (an (s32) of a float into a short field,
 * e.g. through an int-typed macro) and has no unexplained asymmetry.
 *
 * Everything else, each by measurement (carried from the 593/606 near-miss):
 *  - all three point-chain loops use element pointers, not array subscripts;
 *    the first loop needs its own pair (`dst`, `q`) because a pointer live
 *    after the loop is not loop.c-`replaceable` and costs an inserted
 *    move-insn (+2 words, and 449 -> 582 LCS across the three loops).
 *  - `step` and the jitter amplitude are ONE f32 local. Two separate locals
 *    put the reciprocal in caller-saved $f8; the ROM has both in $f20, which
 *    only happens if they are the same pseudo. Worth 38 words.
 *  - the index is cast: `(f32)i * (5.0 / n)`, giving cvt.s.w + cvt.d.s where
 *    a plain `i` gives one cvt.d.w. Three sites; the whole old length error.
 *  - the G_TRI2 word ORs the 0xB1000000 in LAST. Writing it first, as gbi.h's
 *    gSP2Triangles does, leaves the constant in the innermost `or`; fold's
 *    associate wants var-then-con and the ROM agrees. 10 words.
 *  - `1.4`, `0.5`, `3.0`, `5.0`, `10.0` are doubles (cvt.d.s / mul.d /
 *    cvt.s.d) and `1.0f`, `2.0f`, `8.0f` floats; the two undeduplicated
 *    `10.0` pool entries (D_80109570, D_80109578) are two source literals.
 *    Pool order D_80109544..D_80109580 = first-use order in this body.
 *  - the colour stores are four separate gVtxHead[...] array references:
 *    the ROM reloads gVtxHead before each sb (8018A654..8018A690) -- a QImode
 *    store may alias the pointer variable itself, so cse forgets it. A Vtx *
 *    local for the vertex (assigned per vertex) instead grows the function to
 *    611 and spills (measured 531/606 LCS), so the coordinate stores are
 *    array references too.
 *  - colour bytes are the constant 0xFF held in $s3 for the whole loop. */
void ribbonDraw(Vec3f *pos, Vec3f *dir, u8 r, u8 g, u8 b, s16 n, s16 flags, f32 scale, f32 width) {
    Vec3f sp10;
    s32 i;
    f32 step;
    Vec3f *p;
    Vec3f *q;
    Vec3f *dst;

    { Gfx *gp = gDisplayListHead++; gp->w0 = 0xFA000000; gp->w1 = (r << 24) | (g << 16) | (b << 8) | 0xFF; }
    step = 1.0f / n;
    gRibbonPoints[0] = *pos;
    gRibbonPoints[n] = *dir;
    sp10.x = dir->x - pos->x;
    sp10.y = dir->y - pos->y;
    sp10.z = dir->z - pos->z;
    sp10.x = sp10.x * step;
    sp10.y = sp10.y * step;
    sp10.z = sp10.z * step;
    for (i = 1; i < n + 1; i++) {
        dst = &gRibbonPoints[i];
        q = &gRibbonPoints[i - 1];
        dst->x = q->x + sp10.x;
        dst->y = q->y + sp10.y;
        dst->z = q->z + sp10.z;
    }
    step = sqrtf(sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z) * 1.4 * scale;
    for (i = 1; i < n; i++) {
        if (flags & 4) {
            sp10.x = randInt((u32)step) - step / 2.0f;
            sp10.y = randInt((u32)step) - step / 2.0f;
            sp10.z = randInt((u32)step) - step / 2.0f;
        } else if (flags & 8) {
            sp10.x = -randInt((u32)step);
            sp10.y = -randInt((u32)step);
            sp10.z = -randInt((u32)step);
        } else {
            sp10.x = randInt((u32)step);
            sp10.y = randInt((u32)step);
            sp10.z = randInt((u32)step);
        }
        if (i == 1 || i == n - 1) {
            sp10.x = sp10.x * 0.5;
            sp10.y = sp10.y * 0.5;
            sp10.z = sp10.z * 0.5;
        }
        p = &gRibbonPoints[i];
        p->x = p->x + sp10.x;
        p->y = p->y + sp10.y;
        p->z = p->z + sp10.z;
    }
    for (i = 0; i < n + 1; i++) {
        gVtxHead[i * 2].v.ob[0] = (s32)gRibbonPoints[i].x;
        gVtxHead[i * 2].v.ob[1] = (s32)gRibbonPoints[i].y;
        gVtxHead[i * 2].v.ob[2] = (s32)gRibbonPoints[i].z;
        gVtxHead[i * 2].v.flag = 0;
        gVtxHead[i * 2].v.tc[0] = 0;
        gVtxHead[i * 2].v.tc[1] = (i & 1) ? 0x200 : 0;
        gVtxHead[i * 2].v.cn[0] = 0xFF;
        gVtxHead[i * 2].v.cn[1] = 0xFF;
        gVtxHead[i * 2].v.cn[2] = 0xFF;
        gVtxHead[i * 2].v.cn[3] = 0xFF;
        if (flags & 1) {
            sp10.x = (f32)i * (5.0 / n) + 3.0;
        } else if (flags & 2) {
            if (i < n / 2) {
                sp10.x = (f32)i * (10.0 / n) + 3.0;
            } else {
                sp10.x = (f32)(n - i) * (10.0 / n) + 3.0;
            }
        } else {
            sp10.x = 8.0f;
        }
        sp10.x = sp10.x * width;
        sp10.y = 0.0f;
        sp10.z = 0.0f;
        vec3RotateY(&sp10, &sp10, gCamEye.rot.y);
        p = &gRibbonPoints[i];
        sp10.x = sp10.x + p->x;
        sp10.y = sp10.y + p->y;
        sp10.z = sp10.z + p->z;
        gVtxHead[i * 2 + 1].v.ob[0] = (s32)sp10.x;
        gVtxHead[i * 2 + 1].v.ob[1] = (s32)sp10.y;
        gVtxHead[i * 2 + 1].v.ob[2] = (s32)sp10.z;
        gVtxHead[i * 2 + 1].v.flag = 0;
        gVtxHead[i * 2 + 1].v.tc[0] = 0x200;
        gVtxHead[i * 2 + 1].v.tc[1] = (i & 1) ? 0x200 : 0;
        gVtxHead[i * 2 + 1].v.cn[0] = 0xFF;
        gVtxHead[i * 2 + 1].v.cn[1] = 0xFF;
        gVtxHead[i * 2 + 1].v.cn[2] = 0xFF;
        gVtxHead[i * 2 + 1].v.cn[3] = 0xFF;
    }
    { Gfx *gp = gDisplayListHead++;
      gp->w0 = 0x04000000 | ((((i * 2) << 10) | (16 * (i * 2) - 1)) & 0xFFFF);
      gp->w1 = (u32)gVtxHead; }
    gVtxHead += i * 2;
    for (i = 0; i < n; i++) {
        { Gfx *gp = gDisplayListHead++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 2) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 3) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF); }
        { Gfx *gp = gDisplayListHead++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 2) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 3) * 2) & 0xFF); }
    }
}
