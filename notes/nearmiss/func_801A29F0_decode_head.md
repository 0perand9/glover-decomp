# func_801A29F0 (src/code_8019A990.c, 1473 instructions) -- decoded head, NOT compiled

Read off the ROM for 0x801A29F0..0x801A2F24 (the first 340 of 1473
instructions). Nothing here has been built; it is a start for whoever takes
the function, in this file's current types (`Unk300` = `{ Actor actor; NmeAi
ai; SfxSlot unk2C8[2]; }`). The rest of the function is a 26-way switch
(table at 0x8010AE50, three distinct arms: 0x801A3BFC, 0x801A3D78 and the
default 0x801A40C0) and was not read.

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
