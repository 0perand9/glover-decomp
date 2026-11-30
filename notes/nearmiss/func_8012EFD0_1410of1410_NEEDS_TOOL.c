/* func_8012EFD0 (src/code_8012C5E0.c) -- EVERY INSTRUCTION RIGHT, ONE WORD
 * SHORT, AND NOT LANDED: the missing word is a nop the period ASSEMBLER put
 * in, which tools/fixup_asm.py does not reproduce, and an agent may not edit
 * tools/.
 *
 * WITH THE TOOL AS IT IS: 1409 instructions built for 1410; aligned
 * (notes/code_80133E60/cmp0.py) every one of the 1409 is the ROM's, and the
 * one ROM word with no partner is
 *
 *     8012F6B8  mul.d  $f0,$f0,$f2      D_801E7530[0].unk0C * 0.5
 *     8012F6BC  nop                      <-- not built
 *     8012F6C0  mult   $a0,$v1          D_802004E0 % 5
 *
 * cc1 emits `mul.d` directly followed by `mult` (out.raw.s: "mul.d
 * $f0,$f0,$f2" / "mult $4,$3"); neither is a load, so the nop is not cc1's
 * "#nop". It is the same kind of pad fixup_asm's rule 7 writes between two
 * FP multiplies, here between an FP multiply and an INTEGER multiply.
 *
 * THE ROM, counted over the game's .text (0x8010C920..0x801BB6A0):
 *     mul.s/mul.d directly followed by mult/multu     0 sites
 *     mul.s/mul.d, nop, mult/multu                    1 site: this one
 *     mult/multu directly followed by mul.s/mul.d     4 sites (0x80113728,
 *         0x80113908, 0x80113AEC, 0x80113CD0), none padded
 * So one site, and it is padded; the reverse order is not.
 *
 * THE PROPOSED RULE is notes/fixup_asm-fmul-imult-hazard.patch (three
 * lines: an FP multiply followed immediately by mult/multu gets the pad).
 * MEASURED with it applied, not committed:
 *   - this body in place of its pragma: 1410/1410 (rcmp.py);
 *   - `make objcheck`: 1 of 168 objects differs from the baseline, this
 *     one (so the rule changes no other object in the tree);
 *   - from a clean split, `make verify`: OK byte-for-byte, coverage 44.87%.
 *
 * NOTHING IN THE C IS IN DOUBT ON ACCOUNT OF THIS: no spelling can supply a
 * nop between two instructions cc1 emits adjacent. (Putting another
 * statement between the two would be a different function.)
 *
 * What the ROM decided in the body (this goes with it when it lands):
 *  - the enemy is reached two ways, and they are two variables: `a`, the
 *    actor ($s5, live across the whole function, what func_80133E24 and
 *    func_801A2944 take), and `o`, the same address as an Unk300, used for
 *    the calls that take one and for the sound slot. With one variable the
 *    slot's address comes out as a constant (0x802999B0) where the ROM
 *    forms the record's base in $t1 and adds 0x2C8 (0x8012FA04, 0x8012FB44,
 *    0x801303B0), and the function is 6 instructions short.
 *    Every other access to the enemy's own state is D_802996E8[0].member
 *    by absolute address, as the ROM has it.
 *  - `p->id > 0` belongs to the outer condition and the two arms test
 *    `< 5` and `< 9`: written as two range tests each arm is one
 *    addiu/sltiu.
 *  - the two arms are written out in full (the ROM has both, merged by
 *    cross-jumping from the func_8017DBD8 call on, 0x8012F36C).
 *  - `if (unk178 >= 10) unk0C = 0x7D; else unk0C = 0xCD;` and not ?: (the
 *    ROM stores in the join and reloads through a second register).
 *  - `d` is one float for the two nearest-object searches, the 35.0f and
 *    the 111.0f / 70.0f limit: all are in $f20 with `best` in $f22.
 *  - the first random number (func_80147000(60)) is kept in `i` ($s0);
 *    in a variable of its own it takes $s2.
 *  - `k` is a u8 (andi 0xFF on the counter at 0x8012F564 and on the random
 *    number at 0x801300D4); the three bolts test it with three separate
 *    `if`s, not else-if (each falls into the next test).
 *  - VEC_SCALE_XZ(&sp28, 0.1) is a CHOICE: byte-identical with direct
 *    members.
 *  - func_80147000 is called 21 times, always with an integer constant.
 *
 * linker_scripts/symbol_addrs.txt already carries the two symbols it needs
 * that no assembly names (D_801FA758, D_801E76FB).
 */

void func_8012EFD0(void) {
    Obj *p = D_802902D8.unkD8->unk178[0];
    Actor *a = &D_802996E8[0].actor;
    Unk300 *o = D_802996E8;
    Widget *w;
    s32 i;
    s32 n;
    s32 r;
    u8 k;
    f32 d;
    f32 best;
    Vec3f sp28;
    Vec3f sp38;
    void *sp48;

    if (D_802004E0 == 0) {
        D_801E76FD = 0;
        n = 0;
        func_8014FCF8(&sp48, func_80139CA0("frankhands.bmp"), 1);
        for (w = D_802892D8.prev; w != &D_802892D8; w = w->prev) {
            if (w->unk08 == sp48) {
                D_801FA928[n] = w;
                n++;
            }
            if (n == 2) {
                break;
            }
        }
        func_80178A58(0x3F, 0x32, 0x80);
        D_801FA758.unk28 |= 4;
        func_80142928(&D_801FA758, "elecplat.ndo", 0.0f, -900.0f, 0.0f, 0x15);
        func_80133998(&D_801FA758, 0, 1, 0, 1.4f);
        D_801E76F8 = 0;
        D_801FA758.unkBC.x = 0.13f;
        D_801FA758.unkBC.y = 0.24f;
        D_801FA758.unkBC.z = 0.13f;
        func_8015C840(&D_801FA758);
        func_8019321C(o);
        D_802996E8[0].ai.unk170 = 2;
    }
    if (D_801F9628->unk08 == 0) {
        D_8028F9C8.unk100 = &D_801FA930;
        D_801FA930.x = D_802902D8.unk34.x / 5.0f;
        D_801FA930.y = D_802902D8.unk34.y;
        D_801FA930.z = D_802902D8.unk34.z / 5.0f;
    }
    D_8028F9C8.unk160 = 400.0f;
    D_8028F9C8.unk15C = 100.0f;
    if (D_802902D8.unk34.y > -100.0f) {
        D_801FA930.y += (D_802902D8.unk34.y - -100.0f) * 2.0f;
    }
    D_8028F9C8.unk14C = 1;
    D_8028F9C8.unk150 = func_80147460(D_802902D8.unk34.x, D_802902D8.unk34.z);
    D_8028F9C8.unk154 = 0.7f;
    if (p != NULL && D_802902D8.unkD8->unk189 == 0 && D_802902D8.unkD4->unk04 == 0x13 && D_8028FBD8.unk12 == 1 && p->unk38->unk57 < 4 && p->id > 0) {
        if (p->id < 5) {
            p->unk38->unk50 = 1;
            p->unk38->unk54 = 1;
            D_801FA6A8 = p->act.unk34;
            D_801FA6A8.y = -365.0f;
            p = func_8017DBD8(&D_802904D0.sentinel, p->id + 4);
            p->unk38->unk54 = -1;
            p->unk38->unk50 = 1;
            D_801FA6B4 = p->act.unk34;
            D_801FA6B4.y = -365.0f;
            func_80189E78(&D_801FA6B4, &D_801FA6A8, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            func_80178134(0x3E, &a->unk34, 0x82, 0x80);
            D_801E7708 = 5;
        } else if (p->id < 9) {
            p->unk38->unk50 = 1;
            p->unk38->unk54 = 1;
            D_801FA6A8 = p->act.unk34;
            D_801FA6A8.y = -365.0f;
            p = func_8017DBD8(&D_802904D0.sentinel, p->id - 4);
            p->unk38->unk54 = -1;
            p->unk38->unk50 = 1;
            D_801FA6B4 = p->act.unk34;
            D_801FA6B4.y = -365.0f;
            func_80189E78(&D_801FA6B4, &D_801FA6A8, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            func_80178134(0x3E, &a->unk34, 0x82, 0x80);
            D_801E7708 = 5;
        }
    }
    if (D_801E7708 != 0) {
        D_801E7708--;
        if (a->unkDC->unk02 != 4 && a->unkDC->unk02 != 0 && a->unkDC->unk02 != 3 && a->unkDC->unk02 != 9 && a->unkDC->unk02 != 12 && a->unkDC->unk02 != 10 && a->unkDC->unk02 != 11) {
            func_80149428(&sp28, &D_801FA6A8, &D_801FA6B4);
            VEC_SCALE_XZ(&sp28, 0.1);
            func_80149318(&sp38, &D_801FA6B4);
            for (k = 0; k < 10; k++) {
                if (func_80148DB0(&sp38, &a->unk34) < a->unkD8->unk058[0].unk18 * 2.0f) {
                    a->unk58.x = a->unk58.y = a->unk58.z = 0.0f;
                    a->unk84.y = a->unk78.y;
                    func_80196610(o);
                    func_80178134(0x42, &a->unk34, 0x6E, 0x80);
                }
                func_8014932C(&sp38, &sp28);
            }
        }
    }
    if (D_802996E8[0].ai.unk174 != 0) {
        D_802996E8[0].ai.unk171 = 4;
    }
    if (a->unkDC->unk02 == 4 && D_802996E8[0].ai.unk1D0[0] == 0) {
        if (D_801E7700 == 0 && func_80147000(20) == 0) {
            D_801E7700 = func_80178134(0x3E, &a->unk34, 0x82, 0x80);
        }
        best = 10000.0f;
        for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
            if (p->id >= 1 && p->id <= 8) {
                d = func_80148DB0(&D_802902D8.unk34, &p->act.unk34);
                if (d < best) {
                    best = d;
                    D_801FA6A4 = p;
                }
            }
        }
        D_801E7530[0].unk0C = 0;
        D_801E7530[0].unk0E = 0;
        if (D_802996E8[0].ai.unk178 >= 10) {
            D_801E7530[0].unk0C = 0x7D;
        } else {
            D_801E7530[0].unk0C = 0xCD;
        }
        D_801E7530[0].unk0C = D_801E7530[0].unk0C * 0.5;
        if (D_802004E0 % 5 == 0) {
            if (D_801E7704 == 0) {
                D_801E7704 = 1;
                func_801793DC(0xF8, func_80147000(20) + 150, 0x80, func_80147000(26) + 140);
            }
            D_801E7530[0].unk0C = 0xCD;
            sp28.x = sp28.z = 0.0f;
            sp28.y = 400.0f;
            if (func_80147000(10) & 1) {
                func_8012A738(0xF5, 0xF5, 0xFF);
            } else {
                func_8012A738(0, 0, 0);
            }
            for (i = 0; i < 2; i++) {
                sp38 = a->unk34;
                sp38.y += func_80147000(50);
                func_80189E78(&sp38, &sp28, 0xCD, 0xCD, 0xFF, 10, 1, 5, 1.0f, 2.0f);
            }
        }
    } else {
        D_801E7700 = 0;
        D_801E7704 = 0;
    }
    if (D_802996E8[0].ai.instr.unk00 == 9) {
        if (D_802996E8[0].ai.unk174 != 0) {
            D_802996E8[0].ai.instr.unk00 = 1;
            D_802996E8[0].ai.instr.unk04 = D_801FA6A4->act.unk34;
        }
        if (D_802996E8[0].ai.instr.unk00 == 9 && D_802996E8[0].ai.unk174 == 0) {
            D_802996E8[0].ai.instr.unk00 = 1;
            best = 10000.0f;
            for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
                if (p->id >= 1 && p->id <= 8) {
                    d = func_80148DB0(&D_802902D8.unk34, &p->act.unk34);
                    if (d < best) {
                        best = d;
                        D_801FA6A4 = p;
                    }
                }
            }
            D_802996E8[0].ai.instr.unk04 = D_801FA6A4->act.unk34;
        }
    }
    if (D_802996E8[0].ai.instr.unk00 == 1 && D_802996E8[0].ai.unk174 == 0 && a->unkD8->unk178[2] != NULL) {
        func_80197794(D_802996E8, 6, 0);
        func_8019787C(D_802996E8);
    }
    if (D_801E76F8 > 0) {
        D_801E76F8--;
        if (D_801E76F8 == 0) {
            for (i = 1; i < 9; i++) {
                D_801FA6A4 = func_8017DBD8(&D_802904D0.sentinel, i);
                D_801FA6A4->unk14 &= ~0x4000;
                D_801FA758.unk34.x = 0.0f;
                D_801FA758.unk34.y = -900.0f;
                D_801FA758.unk34.z = 0.0f;
            }
            func_80178704(&o->sfx[0]);
        }
    }
    if (D_8028FBD8.unk4D0 != NULL && (D_8028FBD8.unk4D0->unk14 & 0x4000)) {
        func_801743A8(1, 1);
    }
    if (D_802996E8[0].ai.instr.unk00 == 4 && D_802996E8[0].ai.unk178 == 1) {
        func_80178134(0x42, &a->unk34, 0x78, 0x80);
    }
    if (a->unkDC->unk02 == 0 && o->ai.unk1D0[0] == 0) {
        func_80189E78(&D_801FA928[0]->unk0C, &D_801FA928[1]->unk0C, 0x96, 0xB4, 0xFA, 8, 1, 2, 1.0f, 1.0f);
        if ((D_802004E0 & 1) && D_801E76F8 == 0 && func_80148DB0(&D_801FA6A4->act.unk34, &D_802996E8[0].actor.unk34) < 150.0f) {
            if (o->sfx[0].handle == 0) {
                func_801785E0(&o->sfx[0], 0x3C, 0x64, &D_801FA6A4->act.unk34, 0x80);
            }
            D_801FA758.unk34 = D_801FA6A4->act.unk34;
            D_801FA758.unk9C = D_801FA6A4->act.unk9C;
            D_801E76F8 = 0x140;
            D_801FA6A4->unk14 |= 0x4000;
        }
    }
    if (a->unkDC->unk02 == 4 || a->unkDC->unk02 == 9 || a->unkDC->unk02 == 12 || a->unkDC->unk02 == 0) {
        i = func_80147000(60);
        if (i < 3 && (D_802004E0 & 3)) {
            if (i == 0) {
                func_80178134(0x3D, &a->unk34, 0x3C, 0x80);
            } else if (i == 1) {
                func_80178134(0x3E, &a->unk34, 0x3C, 0x80);
            } else if (i == 2) {
                func_80178134(0x37, &a->unk34, 0x3C, 0x80);
            }
        }
        a->unk28 |= 0x100000;
        a->unkD8->unk058[2].unk1C = 35.0f;
        a->unkD8->unk058[3].unk1C = 35.0f;
        if (D_8029F978.unkD8->unk178[0] == NULL) {
            d = 35.0f;
            if (func_80148DB0(&a->unk34, &D_802902D8.unk34) < d) {
                D_801E76FA++;
                func_80189E78(&D_801FA928[func_80147000(10) % 2]->unk0C, &D_802902D8.unk34, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (D_801E76FA == 8) {
                    func_801743A8(0, 1);
                    D_801E76FA = 0;
                }
            } else {
                D_801E76FA = 0;
            }
            d = 111.0f;
            if (D_801E76FC != 0) {
                d = 70.0f;
            }
            if (func_80148DB0(&a->unk34, &D_8029F978.unk34) < d) {
                D_801E76FB++;
                func_80189E78(&D_801FA928[func_80147000(10) % 2]->unk0C, &D_8029F978.unk34, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (D_801E76FB == 8) {
                    func_801B0DDC();
                    D_801E76FB = 0;
                }
            } else {
                D_801E76FB = 0;
            }
        }
    } else {
        a->unk28 &= ~0x100000;
        a->unkD8->unk058[2].unk1C = 17.0f;
        a->unkD8->unk058[3].unk1C = 17.0f;
    }
    if (a->unkDC->unk02 == 1 && func_801A2944(229.0f, a) != 0) {
        func_801B9974(&a->unk34, 0xF, 2000.0f, 1000.0f, 1, 3);
        func_80178134(0x36, &a->unk34, 0x78, 0x80);
        if (D_802902D8.unkD8->unk188 != 0) {
            D_802902D8.unk58.y = 10.0f;
            D_802902D8.unk58.x = func_80147000(8) - 4;
            D_802902D8.unk58.z = func_80147000(8) - 4;
        }
        if (D_8029F978.unkD8->unk188 != 0) {
            D_8029F978.unk58.y = 10.0f;
            D_8029F978.unk58.x = func_80147000(8) - 4;
            D_8029F978.unk58.z = func_80147000(8) - 4;
        }
    }
    if (func_8017DBD8(&D_802904D0.sentinel, 0x14)->unk38->unk57 == 1) {
        if (D_801E76FD == 0) {
            D_802996E8[0].ai.unk194 = 15000;
            func_80133998(D_802996E8, 0xA, 0, 0, 0.0f);
            func_80133998(D_802996E8, 0xB, 1, 1, 0.0f);
            D_801E76FD = 100;
            func_801785E0(&o->sfx[0], 0x3C, 0xA0, &D_802902D8.unk34, 0x80);
        }
        if (D_801E76FD > 30) {
            for (i = 1; i < 9; i++) {
                p = func_8017DBD8(&D_802904D0.sentinel, i);
                sp28 = p->act.unk34;
                sp28.y += p->unk08.y;
                k = func_80147000(12);
                if (k != 0) {
                    r = func_80147000(35) - 36;
                    if (k == 1) {
                        func_80189E78(&sp28, &D_802996E8[0].actor.unkD8->unk058[1].unk00, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 2) {
                        func_80189E78(&sp28, &D_801FA928[0]->unk0C, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 3) {
                        func_80189E78(&sp28, &D_801FA928[1]->unk0C, 2, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (D_802004E0 & 1) {
                        func_8014D61C(0x78, 0x78, 0xFF, 0xAA, -30);
                    } else {
                        func_8014D61C(0, 0, 0, 0x78, -30);
                    }
                    if (func_80147000(100) == 1) {
                        func_80178134(0x3D, &sp28, 0x78, 0x80);
                    }
                }
            }
        }
    }
    if (D_801E76FD > 1) {
        D_801E76FD--;
        if (D_801E76FD == 20) {
            D_802996E8[0].actor.unk58.x = D_802996E8[0].actor.unk58.y = D_802996E8[0].actor.unk58.z = 0.0f;
            D_802996E8[0].actor.unkDC->unk08 = 0;
            func_80133998(D_802996E8, 2, 0, 1, 0.0f);
            D_802996E8[0].actor.unk28 &= ~0x19;
            D_802996E8[0].actor.unkD8->unk058[1].flags |= 4;
            D_802996E8[0].actor.unkD8->unk058[2].flags |= 8;
            D_802996E8[0].actor.unkD8->unk058[3].flags |= 8;
            func_80178134(0x43, &D_802902D8.unk34, 0xC8, 0x80);
            func_8017DBD8(&D_802904D0.sentinel, 0x1E)->unk38->unk50 = 1;
        }
        if (D_801E76FD == 10) {
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
        }
        if (D_801E76FD >= 25 && D_801E76FD <= 27) {
            func_8014D61C(0, 0, 0, 0xFF, -30);
        }
        if (D_801E76FD >= 21 && D_801E76FD <= 24) {
            func_8014D61C(0xB4, 0xB4, 0xFF, 0xFF, -30);
        }
        func_80178704(&o->sfx[0]);
    }
    p = func_8017DBD8(&D_802904D0.sentinel, 0x15);
    if (p->unk38->unk57 == 1 && p->unk38->unk50 == 2) {
        func_801305D8(1, 0);
        func_801305D8(2, 1);
        func_801305D8(3, 2);
        func_801305D8(4, 3);
        func_801305D8(5, 4);
        func_801305D8(6, 3);
        func_801305D8(7, 2);
        func_801305D8(8, 1);
    }
    for (i = 1; i < 9; i++) {
        p = func_8017DBD8(&D_802904D0.sentinel, i);
        if (p->act.unk74 != 0.0f && (D_802004E0 & 3) == 0 && func_80147000(10) < 5) {
            func_80149318(&sp28, &p->act.unk34);
            sp28.y = -390.0f;
            func_801B70F8(&sp28, 2, 0.0f, 4.0f);
        }
    }
    if (func_80133E24(a, 15.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 34.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 59.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 89.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 106.0f)) {
        func_80178134(0x41, &a->unk34, 0x64, 0x80);
    }
}
