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
/* Still assembly (asm/main2z.s); read off its body. An actor: unkDC is loaded off arg0 (lw 0xDC, 0x801339B4). arg2 and arg3 are u8: the body masks both (andi 0xFF at 0x801339CC and 0x80133A2C). arg4 is f32: lwc1 0x38($sp) at 0x801339B8. Eight files declared it, six with s32 for the two bytes and one with s32 for the float; every caller is byte-identical with this. */
void func_80133998(Actor *arg0, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
/* Still assembly; an actor (lw 0xDC off it at 0x80133B9C). Two files declared the parameter as the 0x300-byte record that opens with one. */
void func_80133B9C(Actor *o);
/* Still assembly (code_801AE510.c). f32: the body moves $a2 to $f14 (0x801B3A28). s8, s8: func_801B3BB8, in the same file, narrows its first argument at the call (sll/sra 24 at 0x801B3C68); with s32 there that caller's object is four bytes short. One file had (s8, s8, s32), the other (s32, s32, f32). */
void func_801B39DC(s8 arg0, s8 arg1, f32 arg2);

/* src/code_8010E0D0.c */
void func_8010E6AC(void);
void func_8010F94C(void);
void func_8010F9C0(s32 *arg0);
void func_8010FC84(void);

/* src/code_8011AB30.c */
void func_8011BCB8(void);
void func_8011BD60(void);

/* src/code_8011C7F0.c */
void func_8011C810(void);
void func_8011CCF0(void);
void func_8011E51C(void);
void func_8011F9F4(void);
void func_8011FB8C(void);
void func_8011FD80(void);
void func_80120A90(void);
void func_80121FCC(void);
void func_80122D68(void);
void func_80122D90(void);
void func_80122F9C(void);
s32 func_80124FF8(void);
void func_80125040(void);
void func_80125294(void);
void func_80128DF8(s32 arg0, s32 arg1, s32 arg2);
void func_8012A738(u8 r, u8 g, u8 b);

/* src/code_8012C2B0.c */
void func_8012C2B0(u8 *dst, u8 c, s32 n);
s32 func_8012C3BC(u8 *src, u8 *dst);

/* src/code_8012C5E0.c */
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

/* src/code_80133E60.c */
s32 func_80133E60(void);
void func_8013407C(s32 pad);
void func_80135568(s32 pad);
void func_801364D0(void);
void func_801366E8(void);
s32 func_8013990C(u8 pad);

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
void func_801431AC(void);
void func_801437E4(Actor *a);
void func_80144AF8(Actor *a, f32 sx, f32 sz);

/* src/code_80145680.c */
void func_80145680(u8 arg0);
void func_801456DC(void);
void func_801458E8(void);
void func_80145D88(void);
void func_80145E30(void);
void func_80145EAC(void);

/* src/code_80147000.c */
s32 func_80147000(s32 n);
void func_80147094(Vec3f *dst, Vec3f *a, Vec3f *b);
void func_801470F8(Vec3f *dst, Vec3f *src);
f32 func_80147114(f32 x);
void func_801473BC(void);
void func_801488C0(Quat *dst, Quat *a, Quat *b);
void func_80148C3C(Quat *dst, Quat *src);
void func_80148CC8(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
void func_80148D0C(Vec3f *a, Vec3f *b, f32 s);
void func_80148D50(Vec3f *a, Vec3f *b, f32 s);
f32 func_80148DB0(Vec3f *a, Vec3f *b);
f32 func_80148E48(Vec3f *a, Vec3f *b);
f32 func_80148EBC(Vec3f *a, Vec3f *b);
void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
void func_8014915C(Vec3f *dst, Vec3f *src, f32 angle, s8 axis);
void func_801492D4(Vec3f *v);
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
void func_8014AD0C(void);
void func_8014B03C(void);
void func_8014B360(void);
void func_8014CF98(void);
void func_8014D3AC(void);
void func_8014D4D0(void);
void func_8014D548(void);
s32 func_8014D5E0(void);
void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, s16 arg4);
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3);
void func_8014ED2C(void);
void func_8014F38C(void);

/* src/code_8014F400.c */
void func_8014F400(void);
void func_8014F510(s32 arg0);
void func_8014FCF8(void * *out, s32 key, s32 verbose);
void func_8014FE88(void);

/* src/code_80150110.c */
s32 func_80150110(s32 arg0, s32 arg1);
void func_80150EA4(s32 arg0);
void func_80152330(void * *out, s32 arg1);
s32 func_80152498(s32 count);
s32 func_801526C4(s32 count);
void func_80155A44(s32 arg0);
void func_80155AE4(s32 arg0);

/* src/code_8015C350.c */
void func_8015C350(Quat *arg0, f32 *arg1);
s32 func_8015C4C8(void);
void func_8015C758(void);
void func_8015C7C4(Actor *arg0);
void func_8015C840(Actor *arg0);
void func_8015C924(Actor *arg0);
void func_8015CB44(Actor *arg0);
void func_80160228(Actor *arg0, s32 arg1);
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2);
void func_80160610(Actor *arg0, f32 arg1, f32 arg2);
void func_80160728(Actor *arg0, f32 arg1);
s32 func_80160E00(Actor *arg0, Actor *arg1, f32 arg2);
s32 func_80160E80(Actor *arg0, Vec3f *arg1, f32 arg2);
void func_801625F0(Actor *arg0, s32 arg1);
void func_801627AC(Actor *arg0);
void func_801628F4(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
void func_80162B60(Actor *arg0);

/* src/code_80162BE0.c */
void func_80162BE0(void);
void func_80162EAC(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4, s32 arg5, s32 arg6);
void func_801648E0(void);
void func_80165230(void);

/* src/code_801779C0.c */
void func_801779F0(void);
void func_80177A14(u8 arg0);
s32 func_80178134(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);
void func_80178760(SfxSlot *s);
void func_80178E98(void);
s32 func_801793DC(s32 arg0, u8 arg1, u8 arg2, u8 arg3);

/* src/code_80179810.c */
void func_80179810(void);
void func_80179EAC(void);
void func_8017CF00(Plat *o);
void func_8017D21C(Plat *o, f32 arg1);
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
void func_80189224(Actor *arg0);
void func_8018978C(void);
void func_80189C9C(void);
void func_80189E78(Vec3f *pos, Vec3f *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6, s16 arg7, f32 arg8, f32 arg9);

/* src/code_8018A9D0.c */
void func_8018A9D0(void);

/* src/code_8018B310.c */
void func_8018B3B8(void);
void func_8018B3D8(void);
void func_8018C55C(void);

/* src/code_8018E380.c */
void func_8018E5F0(void);

/* src/code_8018E660.c */
void func_8018E6F8(void);

/* src/code_80191120.c */
void func_80191640(s32 arg0, f32 x, f32 y, f32 z, s32 arg4, f32 arg5);
void func_80194FE8(void);
void func_801963AC(void);
void func_801964B0(void);

/* src/code_80197360.c */
void func_801975A8(void *stream);
void func_8019764C(void *stream);
void func_801976F0(void *stream);

/* src/code_8019A990.c */
s32 func_801A67E4(void);

/* src/code_801A6820.c */
void func_801A6820(void);
void func_801A8794(void);

/* src/code_801A8E30.c */
void func_801A8E30(void);
void func_801AE204(s16 arg0);
void func_801AE244(void);
#ifndef LOCAL_PROTOTYPE_func_801AE2E8
void func_801AE2E8(s16 arg0, Vec3f *arg1, u8 *arg2);
#endif

/* src/code_801AE510.c */
void func_801B101C(s32 arg0);
void func_801B1344(s16 arg0);
void func_801B13CC(void);
f32 func_801B150C(void);
void func_801B1E48(void);
void func_801B2A1C(void);
void func_801B3CA8(void);

/* src/code_801B4010.c */
void func_801B4010(void);
void func_801B4BBC(void);
void func_801B4D90(void);

/* src/code_801B7B40.c */
void func_801B7B40(void);
void func_801B7C0C(void);
void func_801B87C4(void);
void func_801B8824(void);
void func_801B9140(void);
void func_801B91D0(void);
void func_801B9974(Vec3f *pos, s16 arg1, f32 near, f32 far, s16 arg4, s32 flags);
void func_801B9C44(void);
void func_801BAF6C(void);
void func_801BB0A4(void);
void func_801BB128(void);
void func_801BB1DC(void);
void func_801BB5C4(Vec3f *pos, Vec3f *vel, f32 scale);

#endif /* FUNCTIONS_H */
