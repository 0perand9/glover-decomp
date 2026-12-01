/* func_8018C584 (src/code_8018B310.c) -- BYTE-EXACT under `make verify`
 * (tested in worktree feat/small-8018B310 with the two symbol_addrs lines
 * below; ROM sha1 matched), NOT committed, because it needs a cast that
 * stands in for a header fix.
 *
 * THE RULING NEEDED. The second actor this function tests is at 0x8029F488 =
 * D_8029F468 + 0x20, with its unkC8 at 0x8029F550 and its unk78.y at
 * 0x8029F504, exactly mirroring D_8028FBD8.unk1F8 (0x8028FDD0, unkC8 at
 * 0x8028FE98, unk78.y at 0x8028FE4C). So Unk164 (include/structs.h) has an
 * Actor at +0x20, where the header currently says `u8 unk020[0xE4]` --
 * 0xE4 is sizeof(Actor). The plausible source is plain `D_8029F468.unk020`
 * with that member typed Actor; until include/ is changed, the only spelling
 * available inside the TU is the cast below (a separate `extern Actor
 * D_8029F488` would be a member declared as its own global, forbidden). Once
 * Unk164.unk020 is an Actor, drop OTHER and write D_8029F468.unk020 directly;
 * codegen is identical (the address is a constant either way).
 *
 * RODATA. The two pooled literals are 3.141592654 (0x400921FB54524550; not
 * 3.14159265359), at 0x801096A4 and 0x801096AC, 4-aligned, so they are
 * assembler-pooled C literals. splat had folded the first one's high word
 * into func_8018BFA4's D_801096A0 (really the float 14.0f), so these two
 * lines are needed in linker_scripts/symbol_addrs.txt:
 *
 *   D_801096A0 = 0x801096A0; // type:f32 size:0x4
 *   D_801096A4 = 0x801096A4; // type:f64 size:0x8 function_owner:func_8018C584
 *
 * Externs it needs at the top of the TU (besides the SaveSlot/Meter block
 * already there):
 *
 *   extern u8  *D_801EFD08[];
 *   extern s32  func_80139CA0(u8 *name);
 *   extern void func_80151FD0(struct ActSkel **dst, s32 handle, u8 *name, s32 arg3);
 *
 * Shape matches func_80142928 in src/code_801425D0.c (same
 * func_80151FD0/func_80139CA0 load, func_80142700, D_801ED3D0 into unk9C).
 * The three unkBC stores must be separate statements: the ROM stores BC, C0,
 * C4, and that file notes the chained form gives C4, C0, BC.
 */

#define OTHER ((Actor *)D_8029F468.unk020)

void func_8018C584(Actor *a, s32 idx, f32 scale) {
    if (a->unkC8 == NULL) {
        func_80151FD0(&a->unkC8, func_80139CA0(D_801EFD08[idx]), D_801EFD08[idx], 1);
        func_80142700(a, 0);
        a->unk28 = 0x10004;
        a->unk20 = idx + 1000;
        a->unk9C = D_801ED3D0;
        a->unkBC.x = scale;
        a->unkBC.y = scale;
        a->unkBC.z = scale;
        if (a == &D_8028FBD8.unk1F8 && OTHER->unkC8 != NULL) {
            D_8028FBD8.unk1F8.unk78.y = func_801496C8(OTHER->unk78.y + 3.141592654);
        } else if (a == OTHER && D_8028FBD8.unk1F8.unkC8 != NULL) {
            OTHER->unk78.y = func_801496C8(D_8028FBD8.unk1F8.unk78.y + 3.141592654);
        }
        func_8015C840(a);
    }
}
