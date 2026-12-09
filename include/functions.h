#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/* Prototypes of the game's own functions, each written once.
 *
 * A function is here when it is defined in C and some other file calls it.
 * The prototype is the definition's own first line: where a caller used to
 * declare it differently, the caller was changed, and the change was accepted
 * only if the caller's object came out byte-identical (make objcheck).
 *
 * A prototype wrapped in `#ifndef LOCAL_PROTOTYPE_<name>` has callers that are
 * byte-exact only with a different declaration. Those files define the macro
 * and keep their own declaration, marked PROTOTYPE EXCEPTION, with the
 * measurement; notes/reconcile/EXCEPTIONS.md lists them all. That means the
 * original caller saw another declaration or none, and it is recorded rather
 * than forced.
 *
 * Kept in address order, one section per defining file. Every prototype is on
 * ONE line: tools/asm_processor.py takes a wrapped one for a definition.
 * Maintained with notes/reconcile/proto.py.
 */

#include "common.h"
#include "structs.h"

/* not defined in C */
/* as src/code_8014A5C0.c (code_8011C7F0.c) */
/* Still assembly (code_801B6370.c). Read off the body: $a0 is compared as a signed word (slti 0x17 at 0x801B67E0); $a1 and $a2 are copied whole, three words each, to +0x34 and +0x58 of the record (0x801B6894, 0x801B67C8); $a3 and the word at 0x38($sp) are kept whole; the result is an element of D_802A2000[] (index * 0x120) or 0. Twelve files declared it, with five return types. */
Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);

/* src/code_8010C920.c */
s32 func_8010D4DC(char *name, s32 mode);
s32 func_8010D5FC(s32 fd);
s32 func_8010D728(s32 fd, u8 *buf, u32 len);

/* src/code_8010E0D0.c */
void func_8010E6AC(void);
/* As src/code_8010E0D0.c defines it. (code_8019A990.c) */
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);
void func_8010F94C(void);
void func_8010F9C0(MenuInput *arg0);
void func_8010FC84(void);

/* src/code_8011AB30.c */
void func_8011AB30(void);
void func_8011BB3C(void);
void func_8011BBD0(void);
void func_8011BCB8(void);
void func_8011BD60(void);
void func_8011BDE0(void);
void func_8011C36C(void);

/* src/code_8011C7F0.c */
void func_8011C810(void);
void func_8011CCF0(void);
void func_8011D88C(s32 level);
void func_8011E51C(void);
void func_8011EAB8(void);
void func_8011F9F4(void);
void func_8011FB8C(void);
void func_8011FD80(void);
/* Takes the level index as an ordinary int: the two callers below both load
 * the byte with a sign-extending `lb` and pass it with no mask, so the
 * parameter cannot be narrower than the sign-extended value. (code_8011C7F0.c) */
void func_8011FF40(s32 level);
void func_80120A90(void);
void func_80120D18(void);
void func_80121FCC(void);
void func_80121FF4(void);
void func_80122D68(void);
void func_80122D90(void);
void func_80122F9C(void);
void func_80123514(void);
void func_801246AC(Plat *o);
s32 func_80124FF8(void);
void func_80125040(void);
void func_80125294(void);
void func_8012643C(void);
void func_8012860C(void);
void func_80128DF8(s32 arg0, s32 arg1, s32 arg2);
s32 func_80128F0C(void);
void func_8012A738(u8 r, u8 g, u8 b);

/* src/code_8012C2B0.c */
void func_8012C2B0(u8 *dst, u8 c, s32 n);
s32 func_8012C3BC(u8 *src, u8 *dst);

/* src/code_8012C5E0.c */
void func_8012C5E0(void);
void func_80132648(void);

/* src/code_80132940.c */
void func_80132990(void);
void func_80132A30(void);
void func_80132A9C(void);
void func_80132B08(void);
void func_80132B5C(void);
void func_80132BB0(void);
void func_80132C04(void);
void func_80132C58(void);
void func_80132CAC(void);
void func_80132D00(void);
void func_80132D54(void);
void func_80132DA8(void);
void func_80132DFC(s16 arg0);
void func_80132FF4(void);
void func_8013305C(void);
void func_801330C4(void);
void func_8013312C(void);
void func_80133194(void);
void func_801331FC(void);
void func_80133264(void);
void func_80133350(void);
void func_801333D0(void);
void func_801334F0(void);
void func_801335A8(u8 arg0);
void func_801336E8(void);

/* src/code_80133900.c */
void func_80133900(Actor *actor);
/* An actor: unkDC is loaded off it (lw 0xDC, 0x801339B4). loop and queue are u8: the body masks both (andi 0xFF at 0x801339CC and 0x80133A2C). speed is f32: lwc1 0x38($sp) at 0x801339B8. Eight files declared it, six with s32 for the two bytes and one with s32 for the float; every caller is byte-identical with this. */
void func_80133998(Actor *actor, s32 seg, u8 loop, u8 queue, f32 speed);
void func_80133B90(Actor *actor, f32 speed);
/* An actor (lw 0xDC off it at 0x80133B9C). Two files declared the parameter as the 0x300-byte record that opens with one. */
void func_80133B9C(Actor *actor);
void func_80133BD0(Actor *actor);
s32 func_80133E24(Actor *actor, f32 frame);

/* src/code_80133E60.c */
s32 func_80133E60(void);
void func_8013407C(s32 pad);
void func_80135568(s32 pad);
void func_801364D0(void);
void func_801366E8(void);
s32 func_8013990C(u8 pad);
s32 func_801399EC(u8 pad);

/* src/code_80139D70.c */
void func_80139D70(s32 arg0);
void func_80139D94(s32 arg0);
void func_8013A1F4(void);
void func_8013A284(void);
void func_8013A6B0(void);
void func_8013A874(void);
void func_8013CEEC(void);
void func_8013D624(s32 arg0, s32 arg1);

/* src/code_8013FBC0.c */
void func_8013FBC0(u8 *ptr, s32 n);
void func_8013FC38(u8 *base, u32 size);
void *func_8013FCDC(s32 size, s32 clear, char *name);
void func_80141720(void * *p);
void func_80141874(void);
s32 func_80141C2C(u8 *start, u8 *end);
void func_80141DD8(u8 *dst, u8 *start, u8 *end);

/* src/code_801425D0.c */
void func_80142700(Actor *actor, s32 flags);
void func_80142928(Actor *actor, u8 *name, f32 x, f32 y, f32 z, s32 arg5);
void func_80142A10(void);
void func_801431AC(void);
void func_801437E4(Actor *a);
void func_80144AF8(Actor *a, f32 sx, f32 sz);

/* src/code_80145680.c */
void func_80145680(u8 arg0);
void func_801456DC(void);
void func_801458E8(void);
s16 func_80145928(u8 *str, f32 scale, f32 arg2);
void func_80145D88(void);
void func_80145E30(void);
void func_80145EAC(void);

/* src/code_80147000.c */
s32 func_80147000(s32 n);
void func_8014707C(void);
void func_80147094(Vec3f *dst, Vec3f *a, Vec3f *b);
void func_801470F8(Vec3f *dst, Vec3f *src);
f32 func_80147114(f32 x);
void func_801473BC(void);
void func_801488C0(Quat *dst, Quat *a, Quat *b);
void func_80148C3C(Quat *dst, Quat *src);
void func_80148CC8(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
void func_80148D0C(Vec3f *a, Vec3f *b, f32 s);
void func_80148D50(Vec3f *a, Vec3f *b, f32 s);
void func_80148D80(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
f32 func_80148DB0(Vec3f *a, Vec3f *b);
f32 func_80148E48(Vec3f *a, Vec3f *b);
f32 func_80148EBC(Vec3f *a, Vec3f *b);
s32 func_80148F10(Box *b, Vec3f *p);
s32 func_80148FA8(Box *b, Vec3f *p, f32 extra);
s32 func_80149044(Box *b, Vec3f *p);
void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
void func_8014915C(Vec3f *dst, Vec3f *src, f32 angle, s8 axis);
void func_801492D4(Vec3f *v);
void func_801492FC(Vec3f *v);
void func_80149318(Vec3f *dst, Vec3f *src);
void func_8014932C(Vec3f *a, Vec3f *b);
void func_80149350(Vec3f *a, Vec3f *b);
void func_80149374(Vec3f *dst, Vec3f *a, Vec3f *b);
void func_80149398(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void func_801493EC(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb);
void func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b);
f32 func_8014944C(f32 a, f32 b);
f32 func_801494CC(f32 a, f32 b);
void func_80149568(Vec3f *v);
void func_80149604(Vec3f *v);
f32 func_801496C8(f32 a);
f32 func_80149724(f32 period, f32 offset, s32 t);
void func_80149750(void);
void func_80149834(MtxF *m);
void func_801498CC(void);
void func_801499A0(Vec3f *dst, Vec3f *src, Quat *q);

/* src/code_8014A5C0.c */
void func_8014A9D8(void);
void func_8014A9FC(void);
void func_8014ABEC(void);
void func_8014AC1C(Spr *node, Spr *after);
void func_8014ACB4(Spr *node);
void func_8014AD0C(void);
void func_8014B03C(void);
void func_8014B360(void);
/* The third argument is UNSIGNED, on two callers' evidence: func_801B66D4
 * loads it from an s16 member with `lhu $a2,0xE6($s0)` (0x801B6948) and
 * func_801A96A8 with `lhu` at 0x801AA464; for an s16 parameter both loads
 * are `lh`. Every other caller passes a literal 0. The definition only
 * stores it (sh), so its own code is the same either way. */
void func_8014B7F0(Spr *self, WidgetDesc *desc, u16 arg2);
Spr *func_8014BB90(void);
void func_8014BE1C(Spr *arg0);
void func_8014CF98(void);
void func_8014D3AC(void);
void func_8014D4D0(void);
void func_8014D548(void);
s32 func_8014D5E0(void);
void func_8014D61C(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
void func_8014E760(void);
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3);
/* Returns the slot it claimed, or NULL when all 40 are busy. (code_8014A5C0.c) */
SprSlot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force);
void func_8014ED2C(void);
void func_8014ED9C(SprSlot *p);
void func_8014F38C(void);

/* src/code_8014F400.c */
void func_8014F400(void);
void func_8014F510(s32 arg0);
void func_8014FCF8(void * *out, s32 key, s32 verbose);
void func_8014FE88(void);

/* src/code_80150110.c */
s32 func_80150110(s32 arg0, s32 arg1);
void func_80150EA4(s32 arg0);
void func_80151FD0(ActSkel **out, s32 key, u8 *name, s32 verbose);
void func_80152330(void * *out, s32 arg1);
s32 func_80152498(s32 count);
s32 func_801526C4(s32 count);
void func_80155A44(s32 arg0);
void func_80155AE4(s32 arg0);

/* src/code_80155B90.c */
/* Defined in code_80155B90.c on a view of its own; what it is handed here is
 * Glover's actor. (code_801A8E30.c) */
void func_80155B90(Actor *obj, Vec3f *arg1, f32 arg2);
void func_8015C1D4(Actor *obj);

/* src/code_8015C350.c */
void func_8015C350(Quat *arg0, f32 *arg1);
s32 func_8015C4C8(void);
void func_8015C758(void);
void func_8015C7C4(Actor *arg0);
void func_8015C840(Actor *arg0);
void func_8015C924(Actor *arg0);
void func_8015CB44(Actor *arg0);
void func_8015CC70(f32 *arg0, f32 *arg1);
void func_80160228(Actor *arg0, s32 arg1);
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2);
void func_80160610(Actor *arg0, f32 arg1, f32 arg2);
void func_80160728(Actor *arg0, f32 arg1);
void func_80160830(Actor *arg0, f32 arg1);
void func_80160920(Actor *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4);
void func_80160B6C(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3);
s32 func_80160E00(Actor *arg0, Actor *arg1, f32 arg2);
s32 func_80160E80(Actor *arg0, Vec3f *arg1, f32 arg2);
void func_801625F0(Actor *arg0, s32 arg1);
void func_801627AC(Actor *arg0);
void func_801628F4(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
void func_80162B60(Actor *arg0);

/* src/code_80162BE0.c */
void func_80162BE0(void);
/* Seven arguments, and the first three really are f32 reaching $a0-$a2 by
 * `lw`: plain o32 passes only the first two FP arguments in $f12/$f14. The
 * other call site, func_8011AB30, pins the tail (&D_801ED3C4, 0xA, 0). (code_8011C7F0.c) */
void func_80162EAC(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4, s32 arg5, s32 arg6);
void func_801648E0(void);
void func_80165140(Vec3f *arg0);
void func_80165230(void);

/* src/code_80165340.c */
void func_80167604(s32 state);
void func_80171924(void);
void func_80173CE8(s16 arg0);
void func_80173F6C(s16 arg0);
void func_80174058(s16 arg0);
void func_801743A8(s32 arg0, s16 arg1);
void func_80175388(f32 *a, f32 b);
void func_801758D0(s32 arg0);
void func_801764A8(void);
void func_80176AFC(void);

/* src/code_801779C0.c */
void func_801779F0(void);
void func_80177A14(u8 arg0);
s32 func_80178134(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);
void func_801785E0(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
void func_80178704(SfxSlot *s);
void func_80178760(SfxSlot *s);
void func_80178A58(s32 arg0, s32 arg1, s32 arg2);
void func_80178E04(void);
void func_80178E98(void);
s32 func_801793DC(s32 arg0, u8 arg1, u8 arg2, u8 arg3);
void func_80179524(void);

/* src/code_80179810.c */
void func_80179810(void);
void func_80179EAC(void);
void func_80179ECC(Plat *n);
void func_80179F5C(Plat *o, s32 arg1);
void func_8017CF00(Plat *o);
void func_8017D21C(Plat *o, f32 arg1);
void func_8017D7B8(Plat *o);
/* The parameter is s32 here, and that is forced rather than chosen.
 * src/code_80182090.c declares this callee `func_8017DBA0(s16)`, but
 * func_8011C8F4 passes an ordinary int loop counter with a bare
 * `addu $a0,$s0,$zero` and no truncation -- the s16 spelling makes cc1 insert
 * `sll 16 / sra 16` and the function comes out one instruction long (129/129
 * with s32, 51/129 with s16). The sibling is not contradicted: both of its
 * call sites pass a value loaded out of s16 storage, which emits the same
 * `lh` into $a0 whichever width the prototype has, so its own bytes do not
 * prove s16. (code_8011C7F0.c) */
Plat *func_8017DBA0(s32 id);
Plat *func_8017DBD8(Plat *n, s32 id);
void func_8017E49C(void);

/* src/code_8017F25C.c */
void *func_8017F698(void *arg0);

/* src/code_801802E0.c */
void func_801802E0(void);

/* src/code_80180A80.c */
void func_80180A80(void);
void func_80181A40(u8 *buf, u32 count, u32 stride);

/* src/code_80182090.c */
void func_80182090(s32 arg0);
void func_80182EB4(Plat *actor, u8 arg1);
void func_80182F0C(Actor *actor, u8 arg1);
void func_80182F64(Plat *plat, f32 x, f32 y, f32 z, s32 arg4);
void func_8018315C(Plat *actor, Vec3f *pos, f32 arg2);
void func_801831FC(void *dst, u8 **pp, s32 n);
void func_80183240(Actor *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5);

/* src/code_80188F90.c */
void func_80188F90(void);
void func_80188FB4(void);
void func_801891E4(Lights *t, u8 r, u8 g, u8 b);
void func_80189224(Actor *arg0);
void func_8018978C(void);
void func_80189BE8(Lights *g, s32 id, f32 du, f32 dv);
void func_80189C9C(void);
void func_80189E78(Vec3f *pos, Vec3f *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6, s16 arg7, f32 arg8, f32 arg9);

/* src/code_8018A9D0.c */
void func_8018A9D0(void);

/* src/code_8018B310.c */
void func_8018B3B8(void);
void func_8018B3D8(void);
void func_8018B47C(GaribRing *l);
void func_8018B48C(GaribGp *o, Garib *n);
void func_8018C55C(void);
void func_8018DD18(void);

/* src/code_8018E380.c */
void func_8018E5F0(void);
void func_8018E610(Spike *n);

/* src/code_8018E660.c */
void func_8018E660(DLink *n, CondList *l);
void func_8018E698(DLink *n, ActionList *l);
void func_8018E6F8(void);
Puzzle *func_8018E738(void);

/* src/code_80191120.c */
void func_80191260(void);
void func_80191548(Unk300 *o, s32 idx);
void func_80191640(s32 arg0, f32 x, f32 y, f32 z, s32 arg4, f32 arg5);
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);
void func_8019321C(Unk300 *o);
s32 func_80193298(Unk300 *o, Vec3f *pos, f32 dist, s32 flags);
/* Both as src/code_80191120.c defines them: one frame of moving towards
 * `v`, returning whether the enemy has arrived inside `f`. (code_8019A990.c) */
s32 func_801936CC(Unk300 *o, Vec3f *pos, f32 dist, s32 flags);
void func_80193988(Unk300 *o);
s32 func_80193B14(Unk300 *o, Vec3f *pos);
void func_80193D60(Unk300 *o);
s32 func_80193FC8(Unk300 *o, s32 flags);
s32 func_8019418C(Unk300 *o);
s32 func_80194354(Unk300 *o);
void func_80194548(Unk300 *o);
void func_80194754(Unk300 *o);
s32 func_801948C8(Unk300 *o);
void func_80194CC8(Unk300 *o);
void func_80194D30(Unk300 *o, Vec3f *pos, s32 arg2, s32 flags);
void func_80194FE8(void);
void func_80195D50(Unk300 *o);
void func_801963AC(void);
void func_801964B0(void);
void func_80196610(Unk300 *o);
void func_801971A8(Vec3f *pos);

/* src/code_80197360.c */
void func_801975A8(void *stream);
void func_8019764C(void *stream);
void func_801976F0(void *stream);
/* The FIFTH argument is an f32, and func_8019B658 proves it: the ROM passes a
 * pooled float constant there (lwc1 of the 1.3f at 0x8010A8D0 / swc1 0x10($sp)).  Callers
 * that pass zero show `sw $zero,0x10($sp)` instead, which is not evidence of
 * an integer parameter -- gcc 2.7's movsf stores a CONST_DOUBLE 0.0 straight
 * to memory with `sw $0`.  src/code_80182090.c, src/code_80191120.c and
 * src/code_8014A5C0.c all declare arg4 as s32 and match because all of their
 * call sites pass 0; they should adopt f32. (code_8019A990.c) */
void func_80197794(Unk300 *o, s16 i, s32 arg2);
void func_8019787C(Unk300 *o);
void func_801982F0(Unk300 *o);
void func_80198C20(Unk300 *o);
void func_8019A47C(Unk300 *o);

/* src/code_8019A990.c */
void func_8019A990(Unk300 *o);
void func_8019B078(Unk300 *o);
void func_8019B3DC(Unk300 *o);
void func_8019B658(Unk300 *o);
void func_8019B7AC(Unk300 *o);
void func_8019B968(Unk300 *o);
void func_8019BF64(Unk300 *o);
void func_8019C020(Unk300 *o);
void func_8019C52C(Unk300 *o);
void func_8019D294(Unk300 *o);
void func_8019D58C(Unk300 *o);
void func_8019DB7C(Unk300 *o);
void func_8019DCE4(Unk300 *o);
void func_8019DEE8(Unk300 *o);
void func_8019E248(Unk300 *o);
void func_8019E538(Unk300 *o);
void func_8019E7E8(Unk300 *o);
void func_8019F0B8(Unk300 *o);
void func_8019F9F4(Unk300 *o);
/* Defined lower in this file.  A prototype in scope is load-bearing: it takes
 * two trailing f32s, so default promotions would change the call. (code_8019A990.c) */
void func_801A02A0(Vec3f *pos, s32 n, f32 a, f32 b);
void func_801A0444(Unk300 *o);
void func_801A1558(Unk300 *o);
void func_801A21B8(Unk300 *o);
/* Forward declaration for a function defined LOWER in this file than its
 * first caller.  It is load-bearing, not tidiness: without a prototype in
 * scope cc1 applies the default argument promotions, so the f32 goes out as a
 * double (cvt.d.s $f12,$f12) and the pointer lands in $a2 instead of $a1.
 * try_match cannot see this, because in a standalone candidate the callee is
 * an extern with a prototype -- it took a linked `make verify` to find. (code_8019A990.c) */
s32 func_801A2944(f32 x, Unk300 *o);
void func_801A297C(Unk300 *o);
void func_801A29F0(Unk300 *o);
void func_801A40F4(Unk300 *o);
void func_801A41B4(Vec3f *arg0, Vec3f *arg1, s16 arg2, f32 arg3, f32 arg4);
void func_801A446C(Unk300 *o);
void func_801A44F8(Unk300 *o);
void func_801A6170(Unk300 *o);
s32 func_801A67E4(void);

/* src/code_801A6820.c */
void func_801A6820(void);
s32 func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, Src *arg5, s32 arg6, s32 arg7);
void func_801A69F8(Ptcl *p);
void func_801A8794(void);

/* src/code_801A8E30.c */
void func_801A8E30(void);
void func_801A8E54(Bullet *n);
void func_801A8EF8(Bullet *n);
/* Six files declared it: void *, Actor * or Unk300 * first, s32 for the other two, and one as returning void. The definition homes both s16 as halfwords (sh 0x26($sp), sh 0x2E($sp)). */
Bullet *func_801A9054(Actor *src, s16 kind, s16 arg2);
/* Six files declared (Bullet *, s32, s32); every call from another file passes 0, 0. The second is the actor that fired it (func_801A9054 passes its own), the third an s16 only case 0xE reads. */
void func_801A96A8(Bullet *b, Actor *src, s16 arg2);
/* s16: it sign-extends its argument itself before indexing the 0xC0-byte kind records (sll 16 / sra 16 at 0x801AA5C0). Seven files declared the parameter s32; every call passes a constant, and they build the same either way. */
Bullet *func_801AA5BC(s16 kind);
void func_801AE0CC(Unk300 *o, s16 arg1);
void func_801AE204(s16 arg0);
void func_801AE244(void);
void func_801AE2E8(s16 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3);

/* src/code_801AE510.c */
void func_801AEB0C(void *arg0);
void func_801B101C(s32 arg0);
void func_801B1344(s16 arg0);
void func_801B13CC(void);
f32 func_801B1498(void);
f32 func_801B150C(void);
void func_801B1E48(void);
void func_801B2A1C(void);
void func_801B362C(Actor *a, struct ActSkel *model, s32 n, f32 speed);
void func_801B392C(s32 arg0);
void func_801B39DC(s32 arg0, s32 arg1, f32 arg2);
void func_801B3CA8(void);

/* src/code_801B4010.c */
void func_801B4010(void);
void func_801B4BBC(void);
void func_801B4D90(void);
void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);

/* src/code_801B7B40.c */
void func_801B7B40(void);
void func_801B7C0C(void);
void func_801B87C4(void);
void func_801B8824(void);
void func_801B9140(void);
void func_801B91D0(void);
void func_801B9894(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 flags);
void func_801B9974(Vec3f *pos, s16 arg1, f32 near, f32 far, s16 arg4, s32 flags);
void func_801B9C44(void);
void func_801BA0E0(Vec3f *pos, f32 hitRange, f32 pushRange, Unk300 *skip, f32 arg4, f32 force);
void func_801BAF6C(void);
void func_801BB0A4(void);
void func_801BB128(void);
void func_801BB1DC(void);
void func_801BB554(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6, s8 arg7, u8 arg8, s16 arg9);
void func_801BB5C4(Vec3f *pos, Vec3f *vel, f32 scale);

#endif /* FUNCTIONS_H */
