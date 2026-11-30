# func_801A29F0 (src/code_8019A990.c, 1473 instructions) -- decoded head, NOT compiled

Read off the ROM for 0x801A29F0..0x801A34D4 (the first 700 of 1473
instructions). Nothing here has been built; it is a start for whoever takes
the function, in this file's current types (`Unk300` = `{ Actor actor; NmeAi
ai; SfxSlot unk2C8[2]; }`). The rest of the function is a 26-way switch
(table at 0x8010AE50, three distinct arms: 0x801A3BFC, 0x801A3D78 and the
default 0x801A40C0) and was not read.

`notes/reconcile/BLOCKERS.md` has this function's member spellings; the
actor at 0x8028FBD8 + 0x3C0 is `D_8028FBD8.unk3C0` in the shared `Unk5AC`.

Frame 0x80; `$s3` is the parameter; a `Vec3f` at 0x28($sp); `$f20/$f21` holds
the double 1.570796327 across three calls and `$f22` a saved heading.

## Storage this function names that the file has no declaration for yet

| address | what the code does with it |
|---|---|
| 0x8029F114, 0x8029F118, 0x8029F11C | three words zeroed / set to 1 on frame 0; 0x8029F118 is a flag tested throughout |
| 0x8029F120 | an `Actor *` cursor into the list at 0x8026A148 (`ActorList`), left on the actor whose `unk20` is 0x3F |
| 0x8029F124 | `Vec3f [2]`, indexed by `D_801F0208` (which flips 0/1 each frame): the enemy's last two positions |
| 0x8029F13C | a countdown (set 0x4E, decremented each frame) |
| 0x801F0204 (f32), 0x801F0208 (s32) | data |
| 0x801F9628 | a pointer (`Cut *` in src/code_8011AB30.c) to a record with POINTERS at +0x10, +0x20 and +0x34, each to something with `s16`s at +2 / +8 |
| 0x8028FBD8 + 0x3C0 | an `Actor` inside `Unk5AC`: its address goes to func_8018C584 and its `unk34` to func_801785E0; `unk2C` (+0x3EC) takes the enemy, `unkBC` (+0x47C) a scale; +0x50C is a float |
| 0x801EFC80 | `s8 D_801EFC80[]` (variables.h): elements 0..2 set to 2,0,1 round a call and back to 1,2,0 |

## The head, as C

```c
if (D_802004E0 == 0) {
    D_8029F118 = 1;
    D_8029F11C = 0;
    D_8029F114 = 0;
    if (D_801E7530[0].unk01 == 0x12) {
        for (D_8029F120 = D_8026A148.head.unk00; D_8029F120 != &D_8026A148.head; D_8029F120 = D_8029F120->unk00) {
            if (D_8029F120->unk20 == 0x3F) break;
        }
    }
    if (D_801E7530[0].unk01 == 0x26) {
        o->ai.unk19E = 5;
        o->ai.unk1A0 = 0.2f;                       /* the same $a2 is func_8018C584's third argument */
        func_8018C584(&D_8028FBD8.<actor at 0x3C0>, 0, 0.2f);
        <actor>.unk34.x = <actor>.unk34.y = <actor>.unk34.z = 0.0f;
        func_801785E0(&o->unk2C8[1], 0x138, 0x3C, &<actor>.unk34, 0xCD);
        <actor>.unk2C = &o->actor;
        <actor>.unkBC.x = 0.15f; <actor>.unkBC.y = 0.05f; <actor>.unkBC.z = 0.15f;
        D_8028FBD8.<0x50C> = D_801ED680;
    }
    if (D_801E7530[0].unk01 == 0x28) {
        D_8029F13C = 0;
        o->actor.unk78.x = o->actor.unk84.x = 1.5707964f;
        func_801785E0(&o->unk2C8[0], 0x156, 0x28, &o->actor.unk34, 0x50);
    } else if (D_801E7530[0].unk01 == 0x27) {
        func_801785E0(&o->unk2C8[1], 0x156, 0x28, &o->actor.unk34, 0x50);
    }
}
if (D_801E7530[0].unk01 == 0x27) {
    sp28.x = 0.0f; sp28.z = 0.0f; sp28.y = -7.0f;   /* stores 0x28, 0x30, 0x2C */
    VADD(&sp28, &o->actor.unk58, &sp28);
    func_801A5EDC(o, &sp28);
    if (o->actor.unkDC->unk02 != 4 && o->ai.unk170 == 5) {
        func_80133998(o, 4, 0, 0, 1.5f);
    }
}
if (D_801E7530[0].unk01 == 0x28) {
    D_8029F124[D_801F0208] = o->actor.unk34;
    D_8028F9C8.unk1B4 = 0;
    D_801F0208 = 1 - D_801F0208;
    if (D_801F9628->unk10->unk08 != 0) D_8029F118 = 0;
    if (D_801F9628->unk20->unk02 > 0)  D_8029F118 = 1;
    if (D_8029F118 == 0) {
        D_801EFC80[0] = 2; D_801EFC80[1] = 0; D_801EFC80[2] = 1;
        o->actor.unk78.x = func_801496C8(o->actor.unk78.x - D_801F0204 - 1.570796327);
        yaw = o->actor.unk78.y;                                  /* $f22 */
        o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
        o->actor.unk78.y = 0.0f; o->actor.unk84.y = 0.0f;
        o->actor.unk28 &= ~0x4000;
        func_80160610(&o->actor, 15.0f, 15.0f);
        o->actor.unk28 |= 0x4000;
        o->actor.unk78.x = func_801496C8(o->actor.unk78.x + 1.570796327);
        o->actor.unk84.y = o->actor.unk78.y = func_801496C8(yaw + (D_801F0204 + D_801F0204));
        func_8015C350(&o->actor.unk9C, &o->actor.unk78.x);
        D_801EFC80[0] = 1; D_801EFC80[1] = 2; D_801EFC80[2] = 0;
    } else if (D_802996E8[0].actor.unkD4->unk00 == 0) {
        o->actor.unk28 |= 0x4000;
    } else {
        o->actor.unk28 &= ~0x4000;
    }
    if (D_801E7530[0].unk12 != 0) {
        if (D_801F9628->unk34->unk02 != 0 && 270.0f < o->actor.unk34.y && D_8029F13C == 0) {
            func_80178704(&o->unk2C8[0]);
            D_8029F13C = 0x4E;
        }
        if (D_8029F13C != 0) {
            D_8029F13C--;
            if (D_8029F13C > 0x32) {
                /* every fourth frame sound 0x94, two frames later 0x95, at
                 * D_802996E8[0]'s position ...  (0x801A2EE0 on: not read further) */
            }
        }
    }
}
```

Levels 0x26, 0x27 and 0x28 are told apart throughout, so the one function
serves three stages; `func_801A5EDC` (two particles from the enemy's sides)
is its exhaust on level 0x27.

## 0x801A2EC0..0x801A34D4, as C (same caveats: read, not built)

```c
        /* inside `if (D_801E7530[0].unk12 != 0)` on level 0x28 */
        if (D_8029F13C != 0) {
            n = D_8029F13C--;                                  /* $a3 keeps the old value */
            if (D_8029F13C > 0x32) {
                /* sounds 0x94 / 0x95 on frames 0 and 2 of every four, at record 0 */
                if ((D_802004E0 & 3) == 0)      func_80178134(0x94, &D_802996E8[0].actor.unk34, 0xC8, (s16)(0xDC - (n - 0x3A) * 5));
                else if (D_802004E0 % 4 == 2)   func_80178134(0x95, &D_802996E8[0].actor.unk34, 0xC8, (s16)(0xDC - (n - 0x3A) * 5));
            } else {
                if ((u32)D_8029F13C >= 0x1E || (u32)(n - 0x16) < 10) {      /* sltiu pair at 0x801A2F48 */
                    D_802996E8[0].actor.unk34.x += func_80147000(0x15) - 10;
                    D_802996E8[0].actor.unk34.y += func_80147000(0x15) - 10;
                    D_802996E8[0].actor.unk34.z += func_80147000(0x15) - 10;
                }
                if (D_8029F13C == 0x32 || D_8029F13C == 0x1E) {
                    func_80178134(0x152, &D_802996E8[0].actor.unk34, 0xC8, 0x50);
                } else if (D_8029F13C == 10) {
                    func_801785E0(&D_802996E8[0].unk2C8[0], 0x153, 0xA0, &D_802996E8[0].actor.unk34, 0x50);
                }
            }
        }
        if (D_802996E8[0].actor.unkD4->unk00 == 0) {
            if (o->unk2C8[0].handle == 0 && 4000.0f < o->actor.unk34.y) {
                func_801785E0(&o->unk2C8[0], 0x147, 0x64, &o->actor.unk34, 0x64);
            }
            if (-5000.0f < o->actor.unk34.y) {
                VSUB(&sp28, &D_8029F124[1 - D_801F0208], &D_8029F124[D_801F0208]);
                func_801A41B4(&o->actor.unk34, &sp28, 6, 3.0f, 2.0f);
            } else {
                func_80162B60(&o->actor);
                func_80148C3C(&o->actor.unk9C, &o->actor.unkAC);
                func_80162B60(&o->actor);
                o->actor.unkAC.w = 1.2f;
                o->actor.unk34 = D_802996E8[0].actor.unk34;
                o->actor.unk34.y += 100.0f;
                D_802902D8.unk26 = 100;
            }
        } else if (-5000.0f < o->actor.unk34.y) {
            func_801A5EDC(o, &D_801ED3C4);
        }
    }
}   /* end of the level-0x28 block; 0x801A31D8 is common again */

if (o->actor.unkDC->unk02 == 4 && o->unk2C8[0].handle == 0) {
    func_801785E0(&o->unk2C8[0], 0x1C, 0x64, &o->actor.unk34, 0x14);
    D_8029F114 = 1;
}
if (D_8029F114 != 0 && o->unk2C8[0].unk04 != 0) {
    if (150.0f < o->actor.unkDC->unk4C || o->actor.unkDC->unk02 != 4) {
        o->unk2C8[0].unk04 -= 2;
    }
}
if (o->actor.unkDC->unk02 == 6) {                       /* runs to 0x801A3548 */
    if (D_8029F110 == 0) {
        func_80178134(0xB0, &o->actor.unk34, 0x64, 0x80);
        D_8029F110 = 1;
    }
    if (func_801A2944(218.0f, o))                        /* OPEN-CODED here (0x801A32AC): __inline */
        func_80178134(0xA5, &o->actor.unk34, 0x64, 0x8C);
    if (o->actor.unkDC->unk04 == 7) {
        func_8014D61C(0xFF, 0, 0, 0x12C, 0);
        func_80195D50(o);
        if (D_801E7530[0].unk01 == 0x12) {
            /* a bomb: func_80142928(&D_801FA840, "bomb.ndo", 0.0f, 300.0f, 0.0f, 0);
             * func_801B7764(&D_8029F120->unk34, 5, 0x13);
             * func_801B66D4(0xF, &D_8029F120->unk34, &D_801ED3C4, 0, 0);
             * func_801627AC(D_8029F120);
             * D_801FA840 is an Actor (flags at +0x28: |= 4, &= ~1; unkBC = 0.05f x3;
             * func_8015C840(&D_801FA840); its unkD0 gets 20, 0.9, 28, 28, 0.5 at
             * +0x48, +0x18, +0x08, +0x0C, +0x20 and its unkD8->unk58[0].unk18 = 20;
             * unk70 = 0.9f; unk38 (y) = -5000.0f) */
        } else if (D_801E7530[0].unk01 == 0x26) {
            func_80178704(&o->unk2C8[1]);
            D_8028FBD8.unk3C0.unkC8 = NULL;              /* sw $zero at 0x80290060 */
            func_8015CB44(&D_8028FBD8.unk3C0);
        }
        /* -> 0x801A40C0, the switch's default */
    } else {
        /* 0x801A34B0: three func_80147000(0x19) - 12 into sp28 ... not read */
    }
}
```

Two things worth knowing before starting:

* **`func_801A2944` is open-coded at 0x801A32AC** (`c.le.s` / `add.s` /
  `c.lt.s` into a 0/1 in `$v1`), so it is a non-static `__inline`; it is
  defined BELOW this function's first caller in the file but above this one.
* `func_801A41B4`'s call at 0x801A312C passes `(Vec3f *, Vec3f *, 6, 3.0f,
  2.0f)`, agreeing with its definition.
