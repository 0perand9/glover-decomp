/* func_801308A4 (src/code_8012C5E0.c) -- 736/736 AND NOT LANDED: blocked on a
 * member's type in include/structs.h, which this file may not change.
 *
 * WITH THE HEADERS AS THEY ARE (main @ f63dc15): 730/736. The six words are
 * the six reads of enemy 0's ActStats.unk00, which the ROM makes with `lb`:
 *
 *   0x80130A74  lb $v0,0x0($v0)      if (o->actor.unkD4->unk00 != 0)
 *   0x80130C70  lb $v0,0x0($v0)      if (... == 0) after the decrement
 *   0x80130EFC  lb $v0,0x0($v0)
 *   0x80131000  lb $v1,0x0($v0)      == 2 / == 1
 *   0x80131054  lb $v0,0x0($v0)      == 2 inside the loop
 *   0x80131124  lb $v0,0x0($v0)
 *
 * and the shared `ActStats` has `u8 unk00` (from src/code_80191120.c, whose
 * one use is `D_802996E8[0].unkD4->unk00--`, an lbu/sb either way). The
 * decrement here (0x80130C54) is `lbu` / `addiu -1` / `sb` in the ROM, which
 * an s8 member also gives: only the low byte survives.
 *
 * MEASURED with `s8 unk00` in include/structs.h (not committed): this body
 * in place of its pragma is 736/736 (rcmp.py, relocations resolved), a full
 * `make verify` is byte-for-byte (42.83%), and `make objcheck` reports this
 * object as the only one of 168 that differs from the baseline. So the
 * member is s8 and no other object moves.
 *
 * func_8012D478 reads the same member with `lb` at eleven more sites.
 *
 * What the ROM decided in this body is in the comment that will go with it;
 * in short: `i` is read unassigned at 0x801311B8 when neither loop ran (the
 * ROM does: $s3 is written only at 0x80130F24 and 0x80131020/0x80131030);
 * the collision record of the first loop is `(unk058 + i + 1)->unk00`
 * (`unk058[i + 1]` starts the giv at 0x24 with offset 0x58 where the ROM
 * has 0 and 0x7C: 725/736); the two chained s16 stores are
 * `unk18 = unk1A = ...`; the velocity is zeroed `x = y = z = 0.0f`.
 *
 * The declarations it needs are in src/code_8012C5E0.c at 560b38e + this
 * commit (Unk300, NmeAi, Hit, ActCol, Chunk, Box, Cut, Unk5AC, Camera).
 */

void func_801308A4(void) {
    Unk300 *o = &D_802996E8[0];
    Chunk *c;
    Obj *p;
    s32 i;
    Box box;
    Vec3f sp30;

    if (D_801F9628->unk08 != 0) {
        return;
    }
    D_8028F9C8.unk130 = 1;
    D_8028F9C8.unk134.x = D_802902D8.unk34.x;
    D_8028F9C8.unk134.y = 250.0f;
    D_8028F9C8.unk134.z = 830.0f;
    box.min.x = -316.0f;
    box.min.y = -370.0f;
    box.min.z = -611.0f;
    box.max.x = 690.0f;
    box.max.y = 480.0f;
    box.max.z = 920.0f;
    if (func_80148F10(&box, &D_802902D8.unk34) && D_801EC740 != 0) {
        D_8028F8E0.unk34.x = -250.0f;
        D_8028F8E0.unk34.y = 260.0f;
        D_8028F8E0.unk34.z = -309.0f;
    }
    box.min.x = -320.0f;
    box.min.y = -250.0f;
    box.min.z = 200.0f;
    box.max.x = 630.0f;
    box.max.y = 370.0f;
    box.max.z = 300.0f;
    if (func_80148F10(&box, &D_802902D8.unk34)) {
        if (func_8015C4C8() == 1 || D_802902D8.unkD4->unk04 == 0x14) {
            func_80167604(9);
        }
    }
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30--;
    }
    if (o->actor.unkD4->unk00 != 0) {
        if (D_802902D8.unk34.z < 55.0f && o->ai.unk174 == 0 && D_8028FBD8.unk1E == 0 && o->ai.unk164 == 0) {
            func_8019321C(o);
            func_80197794(o, 0, 0);
        }
        if (o->ai.unk174 != 0 && (D_8028FBD8.unk1E != 0 || D_80290188[21] != 0)) {
            func_801982F0(o);
            o->ai.unk164 = 400;
            func_80197794(o, o->ai.unk170, 0);
        }
        if (o->actor.unk28 & 0x4000000) {
            if (o->actor.unkDC->unk02 != 12 && o->actor.unkDC->unk02 != 3 && VEC_LEN_XZ(&D_8029F978.unk58) > 3.0f && D_8029F978.unkD8->unk058[0].unk18 > 9.0) {
                func_80178134(0x75, &o->actor.unk34, 0x64, 0x46);
                o->ai.instr.unk00 = 4;
                func_80133998(o, 0xC, 0, 0, 0.0f);
                func_80133998(o, 3, 0, 1, 0.0f);
                func_80133998(o, 5, 0, 1, 0.0f);
                o->ai.unk196 = 0x78;
                o->actor.unkD4->unk00--;
                o->actor.unkD4->unk30 = 0x14;
                if (o->actor.unkD4->unk00 == 0) {
                    func_80178134(0x37, &o->actor.unk34, 0x64, 0x80);
                    func_80133998(o, 0xC, 0, 0, 0.0f);
                    func_80133998(o, 2, 0, 1, 0.0f);
                    o->ai.unk194 = 200;
                }
            }
            func_80178134(0xC6, &D_8029F978.unk34, 0x64, 0x80);
            func_801B362C(&D_8029F978, D_8029F460, 8, 5.0f);
            func_8018D39C(0xB);
            D_8029F978.unk34 = D_802902D8.unk34;
            D_8029F978.unk34.y += 100.0f;
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
            func_801B760C(&D_8029F978.unk34);
        }
        if (D_802902D8.unk34.z > 400.0f && o->actor.unkDC->unk02 == 5) {
            VSUB(&sp30, &o->actor.unk34, &D_802902D8.unk34);
            o->actor.unk84.y = func_80147460(sp30.x, sp30.z) + 3.141592654;
            if (o->actor.unkDC->unk4C > 83.0f && o->actor.unkDC->unk4C < 90.0f && D_802004E0 % 5 == 0) {
                c = func_801A9054(o, 0x17, 0);
                c->act.unkBC.x = 0.5f;
                c->act.unkBC.y = 0.5f;
                c->act.unkBC.z = 0.5f;
            }
        }
    } else {
        if (D_8029F978.unk34.z > 480.0f && D_802902D8.unk34.z <= 0.0f && D_8029F978.unk58.z > -2.0f) {
            D_8029F978.unk58.z -= 0.5;
        }
        if (o->actor.unkD4->unk00 == 0 && o->actor.unkDC->unk04 != 0) {
            o->ai.unk194 = 200;
            o->actor.unkD8->unk058[0].flags |= 3;
            for (i = 0; i < 2; i++) {
                if (func_80147000(2) != 0) {
                    c = func_801AA5BC(0x11);
                    c->act.unk34 = (o->actor.unkD8->unk058 + i + 1)->unk00;
                    c->act.unk34.y += 10.0f;
                    c->act.unk58.x = func_80147000(4) - 2;
                    c->act.unk58.z = func_80147000(4) - 2;
                    c->act.unk58.y = 6.0f;
                    func_801A96A8(c, 0, 0);
                    func_801A8E54(c);
                    c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x9C;
                }
            }
        }
    }
    if ((o->actor.unkD4->unk00 == 2 && (D_802004E0 & 1)) || o->actor.unkD4->unk00 == 1) {
        for (i = 0; i < 2; i++) {
            if (i == 1 && o->actor.unkD4->unk00 == 2) {
                continue;
            }
            c = func_801AA5BC(0x11);
            c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
            c->act.unk34.y += 10.0f;
            c->act.unk34.x += i * 10;
            c->act.unk58.x = func_80147000(4) - 2;
            c->act.unk58.z = func_80147000(4) - 2;
            c->act.unk58.y = 6.0f;
            func_801A96A8(c, 0, 0);
            func_801A8E54(c);
            c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x9C;
        }
    }
    if (o->actor.unkD4->unk00 == 0 && o->actor.unkDC->unk04 == 0) {
        if (o->sfx[0].handle == 0 && o->actor.unkDC->unk4C < 207.0f) {
            func_801785E0(&o->sfx[0], 0x24, 0x46, &D_801ED3C4, 0x46);
        }
        c = func_801AA5BC(4);
        c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
        c->act.unk34.y += 10.0f;
        c->act.unk34.x += i * 10;
        c->act.unk58.x = func_80147000(8) - 2;
        c->act.unk58.z = func_80147000(8) - 2;
        c->act.unk58.y = func_80147000(6) + 4;
        func_801A96A8(c, 0, 0);
        func_801A8E54(c);
        c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x100;
        c->sub[0].unk2C = func_80147000(0x38) + 0x100;
        c->sub[0].unk2E = func_80147000(0x38) + 0x100;
        if (func_80133E24(o, 207.0f) != 0) {
            func_80178704(&o->sfx[0]);
            func_80178134(0x6A, &o->actor.unk34, 0x82, 0x80);
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
            func_8014D61C(0xC8, 0x32, 0x32, 0xC8, -0x1E);
            p = func_8017DBD8(&D_802904D0.sentinel, 0x14);
            p->unk38->stops[0]->pos.x = 0.0f;
            p->act.unk34.x = 0.0f;
            p->unk38->unk50 = 5;
            for (i = 0; i < 20; i++) {
                c = func_801AA5BC(4);
                c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
                c->act.unk58.x = func_80147000(0x28) - 0x14;
                c->act.unk58.y = func_80147000(0x28) - 0x14;
                c->act.unk58.z = func_80147000(0x28) - 0x14;
                func_801A96A8(c, 0, 0);
                func_801A8E54(c);
                c->sub[0].unk2C = func_80147000(0x100) + 0xD4;
                c->sub[0].unk2E = func_80147000(0x38) + 0x100;
                c->sub[1].unk2C = func_80147000(0x100) + 0xD4;
                c->sub[1].unk2E = func_80147000(0x38) + 0x100;
            }
        }
    }
}
