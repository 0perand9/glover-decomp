/* CLOSED 2026-10-30 by the inline-helper/EXPAND_SUM landing -- see code_80182090.c. Original state:
 * src/code_80182090.c, the level/object script parser. Opcodes 0x85 (GaribGp
 * allocation), 0x86 (one Garib) and 0x87 (a spawner call).
 *
 * Measure with:
 *   SEGSCORE=1 bash tools/try_match.sh \
 *       notes/history/nearmiss/func_80184FC0_199of203.c func_80184FC0 '-O2 -G0'
 *
 * This supersedes func_80184FC0_from_abandoned_branch.c, which was never
 * scored against the current carve and which reached 203/203 only through an
 * inadmissible "cse barrier" (a branch on an uninitialised local). That
 * construct is gone from this file; the residual below is what the honest
 * source leaves.
 *
 * THE RESIDUAL IS ONE INSTRUCTION, and it is the whole 4-word deficit:
 * in case 0x87 the ROM computes &sp18 twice,
 *
 *     addiu $a0, $sp, 0x18        <- memcpy destination
 *     ... jal memcpy ... guard ... beqz ...
 *     jal   func_8018DD54
 *     addiu $a1, $sp, 0x18        <- delay slot
 *
 * where we get one computation shared through a callee-saved register:
 *
 *     addiu $s0, $sp, 0x18
 *     addu  $a0, $s0, $zero
 *     ...
 *     addu  $a1, $s0, $zero
 *
 * Same registers everywhere else; the extra `addiu $s0` also shifts the two
 * branch offsets at 0x80185210 and 0x80185234, which is the other 2 words.
 *
 * MECHANISM, and why no admissible spelling reaches it.
 * expand_expr's ADDR_EXPR case (gcc-2.7.2.3 expr.c:6336) ends in
 * `op0 = force_operand (XEXP (op0, 0), target)` with target == NULL_RTX. For a
 * local at frame-vars offset 0 the address is the bare virtual-stack-vars REG,
 * force_operand returns it unchanged and NO pseudo is ever created, so each use
 * instantiates its own `addiu $reg,$sp,off` and cse has nothing to share. For
 * any later local the address is `(plus (reg 69) off)`, force_operand allocates
 * a pseudo, and cse merges the second reference intra-block unconditionally
 * (only a CODE_LABEL ends a cse block, and there is none between the two uses).
 * Measured both halves in one file: notes/history/nearmiss/probe_addr_pseudo.c --
 * `pA` (Vec3f as the 2nd BLK local) gives our three-instruction shape, `pB`
 * (Vec3f as the 1st) gives the ROM's two `addiu` exactly.
 *
 * So the ROM's shape requires the Vec3f to sit at frame-vars offset 0, and the
 * ROM's own frame forbids it. Vars start at 0x10 (no call takes more than four
 * argument words, so outgoing args are the o32 minimum 0x10) and the saves at
 * 0x40/0x44/0x48 close the vars area at 0x40. The four BLK objects are then
 * pinned by the addresses the ROM touches: the 4-byte record at 0x10 (memcpy
 * of 4, then `lhu 0x10`/`lhu 0x12`), the Vec3f at 0x18, the sprintf buffer at
 * 0x28, and the three s16 at 0x38. BLK slots go in declaration order, so the
 * Vec3f is the SECOND BLK local and its address is necessarily a pseudo.
 *
 * The escapes that were checked and closed:
 *  - The 12 bytes at 0x18 are a BLKmode struct, not three f32 scalars: the
 *    copy into the Garib is `lw/lw/lw/sw/sw/sw` (integer), which is
 *    `movstrsi`; three f32 assignments would be `lwc1`/`swc1`.
 *  - The record at 0x10 cannot be an address-taken scalar (or a pair of them):
 *    the scalar phase of stack-slot assignment runs after the whole BLK phase,
 *    so a scalar can never take the lowest vars slot while BLK objects exist.
 *  - The guard must be `sp38[0] != 7 && sp38[0] != 9` as one `if`: the ROM's
 *    xori/sltu/xori/sltu/and is fold collapsing TRUTH_ANDIF into TRUTH_AND,
 *    which nested `if`s cannot produce, and the branch sense (`beqz` on the
 *    AND, to the epilogue) rules out the `||`/`else` spellings. The
 *    early-return form `if (==7 || ==9) return 1;` was built: 206 insns,
 *    195/203.
 *  - No label can be introduced between the two uses without inventing
 *    control flow, and cse-skip-blocks does not help: cse_main reprocesses the
 *    same block with the branch NOT_TAKEN afterwards (cse.c:8354), so the
 *    fall-through path is always cse'd with the table from the block head.
 *    Independent confirmation that the table does reach the call block in the
 *    ROM: `sp38[0]` is loaded once for the guard and reused as func_8018DD54's
 *    first argument in $a0, in the ROM and in this build alike.
 *
 * Facts recovered here that the TU should keep:
 *  - `g->unk20->unk0E` is u16, not s16: the ROM reads it with `lhu`. (Not a
 *    WidgetDesc field -- Garib+0x20 is Widget+0x08, the sprite-table entry
 *    func_8014B7F0 stores there, so code_8014A5C0's `s16 unk0E` in WidgetDesc
 *    is untouched and uncontradicted.)
 *  - `g->unk0D` is s8: it is stored from a u8 (`lbu` of GaribGp+0xD1) and read
 *    back with `lb` for the `!= 0` test, which an unsigned field cannot give.
 *  - `D_801EFD94` is `D_801EFD64[3]`; the stride is 0x10 (`sll $v0,$v1,4`),
 *    i.e. WidgetDesc, and the else arm indexes the same base with a variable.
 *    NOTE the two spellings assemble identically -- `%lo(D_801EFD64+0x30)` and
 *    `%lo(D_801EFD94)` are the same bytes -- so the array form is chosen for
 *    self-consistency with the indexed arm, not recovered from the codegen.
 *  - The frame proves the 4-byte record at 0x10 is BLK, but a BLK size is only
 *    recoverable modulo 8, so `u16 sp10[2]` through `u16 sp10[4]` are
 *    indistinguishable. Likewise `char sp28[0x10]` is 9..16 bytes and
 *    `s16 sp38[3]` is 5..8 bytes if they are arrays at all.
 */
#include "common.h"

typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;

typedef struct WidgetSub {
    /* 0x00 */ s32 *unk00;
    /* 0x04 */ s16  unk04;
    /* 0x06 */ u8   pad06[2];
} WidgetSub;

typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  pad04[1];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  pad07[1];
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} WidgetDesc; /* 0x10 */

typedef struct Garib {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ s8    unk0D;
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ u8    unk18[8];
    /* 0x20 */ WidgetDesc *unk20;
    /* 0x24 */ Vec3f unk24;
    /* 0x30 */ u8    pad30[5];
    /* 0x35 */ u8    unk35;
    /* 0x36 */ u8    unk36;
    /* 0x37 */ u8    unk37;
    /* 0x38 */ u8    pad38[2];
    /* 0x3A */ s8    unk3A;
    /* 0x3B */ s8    unk3B;
    /* 0x3C */ u8    pad3C[0x14];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ u8    pad54[0x5C];
} Garib; /* 0xB0 */

typedef struct GaribGp {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ u8 unk08[0xC8];
    /* 0xD0 */ u8 unkD0;
    /* 0xD1 */ u8 unkD1;
    /* 0xD2 */ u8 unkD2[2];
    /* 0xD4 */ u8 padD4[4];
} GaribGp; /* 0xD8 */

extern s32 sprintf(void *buf, void *fmt, ...);
extern void *memcpy(void *dst, void *src, s32 n);
extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern void func_8018B3FC(GaribGp *g);
extern void func_8018B47C(void *arg0);
extern void func_8018B48C(GaribGp *gp, Garib *g);
extern void func_8014B7F0(void *self, WidgetDesc *desc, s16 arg2);
extern void func_8014AC1C(void *self, s32 arg1);
extern void func_8018DD54(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);

extern GaribGp *D_80297C0C;
extern s32 D_80299478;
extern s32 D_80297BEC;
extern s32 D_80299398;
extern WidgetDesc D_801EFD64[];

s32 func_80184FC0(s16 arg0, u8 **arg1) {
    u16 sp10[2];
    Vec3f sp18;
    char sp28[0x10];
    s16 sp38[3];
    Garib *g;

    if (arg0 == 0x85) {
        sprintf(sp28, "GaribGp%d", D_80299478);
        D_80297C0C = func_8013FCDC(0xD8, 1, sp28);
        func_8018B3FC(D_80297C0C);
        func_8018B47C(&D_80297C0C->unk08[0]);
        D_80297C0C->unkD0 = 1;
        memcpy(&D_80297C0C->unkD2[0], *arg1, 2);
        *arg1 += 2;
        memcpy(&sp38[0], *arg1, 2);
        *arg1 += 2;
        D_80297C0C->unkD1 = sp38[0];
        return 1;
    }
    if (arg0 == 0x86) {
        memcpy(&sp18, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&sp10[0], *arg1, 4);
        *arg1 += 4;
        g = func_8013FCDC(0xB0, 1, "Garib");
        func_8018B48C(D_80297C0C, g);
        g->unk24 = sp18;
        g->unk0E = sp10[0];
        g->unk0F = sp10[1];
        g->unk50 = -1.0f;
        g->unk0D = D_80297C0C->unkD1;
        g->unk14 = g->unk10 = 1.0f;
        if (g->unk0E == 0) {
            if (D_80297BEC & 0x2000) {
                func_8014B7F0(&g->unk18[0], &D_801EFD64[3], 0);
            } else {
                func_8014B7F0(&g->unk18[0], &D_801EFD64[0], 0);
            }
        } else {
            func_8014B7F0(&g->unk18[0], &D_801EFD64[g->unk0E], 0);
        }
        g->unk35 = 0xFF;
        g->unk36 = 0xFF;
        g->unk37 = 0xFF;
        g->unk3A = -g->unk20->unk0C / 2;
        g->unk3B = -g->unk20->unk0E / 2;
        if (g->unk0D != 0) {
            func_8014AC1C(&g->unk18[0], 0);
        }
        if (g->unk0E != 2) {
            D_80299398 += 1;
        }
        return 1;
    }
    if (arg0 == 0x87) {
        memcpy(&sp38[0], *arg1, 2);
        *arg1 += 2;
        memcpy(&sp38[1], *arg1, 2);
        *arg1 += 2;
        memcpy(&sp38[2], *arg1, 2);
        *arg1 += 2;
        memcpy(&sp18, *arg1, 0xC);
        *arg1 += 0xC;
        if (sp38[0] != 7 && sp38[0] != 9) {
            func_8018DD54(sp38[0], &sp18, sp38[1], sp38[2]);
        }
        return 1;
    }
    return 0;
}
