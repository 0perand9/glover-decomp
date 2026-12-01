/*
 * func_801A69F8 (src/code_801A6820.c) -- 61/61 under try_match (-O2 -G0,
 * gas -O1), NOT committed.
 *
 * WHY IT NEEDS A RULING: the body reads three Ptcl members that
 * include/structs.h still has as padding, and include/ is off limits to this
 * branch. The byte-exact candidate reached them through casts into the pad
 * arrays:
 *     *(s32 *)it->pad08          (+0x08, lw, compared for equality)
 *     it->pad31[0] & 2           (+0x31, lbu/andi)
 *     *(s16 *)&it->pad40[2]      (+0x42, lh, compared signed)
 * which is not plausible source. A TU-private copy of Ptcl would be a second
 * layout of a shared type. So the function waits for the header to name them.
 *
 * WHAT THE HEADER NEEDS (Ptcl, include/structs.h):
 *     0x08  s32 unk08;   (32-bit, only compared with another record's: type
 *                        otherwise unpinned -- could be a pointer)
 *     0x31  u8  unk31;   (flag bits: 0x2 here; func_801A6844 also tests 0x4
 *                        and 0x10 and stores it from an s32 argument)
 *     0x42  s16 unk42;   (signed: `slt` against an s32 running max)
 * func_801A6844 additionally writes +0x40 (s16, trunc of an f32 arg) and
 * +0x88 (s16), so the same header change also unblocks that one.
 *
 * With those names the body below is the byte-exact one, spelled properly.
 * It inserts p after the first record with the same unk08 (or at the head),
 * and once more than 40 are linked retires (func_801A6FC0) the flag-2 record
 * with the largest unk42 -- or p itself if there is none.
 */

void func_801A6FC0(Ptcl *o);

void func_801A69F8(Ptcl *p) {
    Ptcl *it;
    s32 best;

    best = 0;
    for (it = D_8029F170.sentinel.prev; it != &D_8029F170.sentinel; it = it->prev) {
        if (it->unk08 == p->unk08) {
            break;
        }
    }
    if (it == &D_8029F170.sentinel) {
        it = D_8029F170.sentinel.prev;
    }
    if (p->prev == NULL) {
        D_8029F170.count++;
        p->prev = it;
        p->next = it->next;
        it->next->prev = p;
        it->next = p;
        if (D_8029F170.count > 40) {
            for (it = D_8029F170.sentinel.prev; it != &D_8029F170.sentinel; it = it->prev) {
                if ((it->unk31 & 2) && best < it->unk42) {
                    best = it->unk42;
                    p = it;
                }
            }
            func_801A6FC0(p);
        }
    }
}
