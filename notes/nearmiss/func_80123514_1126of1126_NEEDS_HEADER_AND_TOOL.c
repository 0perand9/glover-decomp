/*
 * func_80123514 (src/code_8011C7F0.c), 1126 of 1126 -- BYTE-EXACT, NOT LANDED.
 *
 * The body below is every word of the ROM's function (relocations resolved,
 * notes/code_8010E0D0/rcmp.py), but only with TWO one-line changes to files
 * this branch may not edit. Neither is a codegen device; each is a fact the
 * ROM shows. With both applied the function drops into the .c in place of
 * its pragma (the declarations in front of it included) and nothing else in
 * the object changes (45 functions FULL either way).
 *
 * 1. include/structs.h: `Unk801E7530.unk11` is `s8`, not `u8`.
 *      The ROM reads it with `lb` four times in this function:
 *        0x80123588  lb $a0,%lo(D_801E7541)   func_80128DF8(unk11, 1, 1)
 *        0x801237F4  lb $a0,%lo(D_801E7541)   the same call
 *        0x80123B48  lb $a0,%lo(D_801E7541)   the level-table index
 *        0x801244C8  lb $v0,%lo(D_801E7541)   `!= 0xF && != 0x18`
 *      and the switch on it sign-extends from eight bits (lbu, addiu -1,
 *      sll 24, sra 24 at 0x80123A80), as func_8011FF40's switch on the s8
 *      unk01 does. The header has `u8 unk11; (8011C7F0)`: this file named
 *      it, from two functions that only store to it (func_80128DF8,
 *      func_801246AC). No other file in src/ touches the member
 *      (`grep -rn "unk11" src | grep D_801E7530`), so the retype cannot
 *      change another object.
 *      Measured with `u8`: 1124 words for 1126, 1116/1126 LCS.
 *
 * 2. tools/fixup_asm.py: SYMBASE does not match a NEGATIVE symbol offset.
 *      cc1 emits, for
 *          D_801E7390[D_801E7530[0].unk03].unk02[D_801E7530[0].unk11 - 16]
 *      (0x80123B68; the index runs 16..20, so the folded constant is
 *      2 - 16):
 *          lbu  $3,D_801E7390-14($2)
 *      SYMBASE's offset group is `(?:\s*\+\s*[0-9A-Fa-fx]+)?`, so the line is
 *      not rewritten, and GNU as expands it with the DESTINATION as scratch:
 *          lui $v1,%hi / addu $v1,$v1,$v0 / lbu $v1,%lo($v1)
 *      The ROM has $at there, as at every other `sym+off($reg)`:
 *          80123B68  lui  $at,0x801E
 *          80123B6C  addu $at,$at,$v0
 *          80123B70  lbu  $v1,0x7382($at)
 *      With `[+-]` in the group (the patch at the end of this file) the
 *      three words match. The tree has ONE other line of that shape in its
 *      168 .raw.s files, `lw $2,D_801F6128-4($2)` in func_8010F520
 *      (code_8010E0D0), and the rule skips it both ways because its
 *      destination is its base (`treg != breg`); so the patch changes no
 *      .fixed.s in the tree as it stands (that file's was built both ways
 *      and compared).
 *      Measured with the header fixed and the tool as it is: 1123/1126,
 *      the three words above.
 *    No C spelling avoids it: the constant is folded into the symbol by
 *    cc1 whatever the index expression, and the ROM's %lo is 0x7382, i.e.
 *    the folded form.
 *
 * WHAT THE ROM DECIDED IN THE BODY (for the comment when it lands)
 *  - Which member's address is formed in a register tells the first
 *    statement of each case. cse1 anchors every D_801E7530 member address
 *    of an extended block on the FIRST one it meets; cse2 turns the others
 *    back into constants and leaves the anchor a register if it is used
 *    twice. So: cases 6..11, 12 and 13's tail open with `unk00 = ...` (all
 *    symbolic in the ROM; opened with `unk02 = unk01` the function is
 *    1073/1126, &unk02 in $a2 seven times); cases 2, 3 and 14 open with a
 *    test of unk01 (&unk01 in $a1 / $s0 / $a1).
 *  - the next level's `unk01` in cases 3 and 13 is an if/else with a store
 *    in each arm (one `sb` behind the join, `li $v0,7` in the branch's
 *    slot); as `unk01 = c ? 7 : slot.unk13` the address is formed ahead of
 *    the test and stored in both arms.
 *  - in cases 6..12 the position is copied BEFORE `D_801EFD00 = unk02` is
 *    written; the other way round cross-jumping merges all six cases
 *    (1010 words).
 *  - cases 6..11 are six written-out copies differing in one constant.
 *  - the switch's arms are in the order 22, 21, 16..19 (falling into) 20,
 *    24, 15, 14, 1, 2, 3, 4, 5, 12, 13, 6..11: the order of the blocks.
 *  - D_80290198 is D_80290188[4] (`la` + lw/sw 0($v1) for the `++`).
 *
 * func_80147000: one call, an integer constant.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The declarations and the body exactly as they go into src/code_8011C7F0.c
 * in place of the pragma (they use that file's own types: Plat, World,
 * SaveSlot, Level, LevelBest). Not compilable on its own. */

typedef struct ContPad {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} ContPad; /* 0x6 */

extern ContPad D_801FB280[];
extern s32 D_801FAA18;
extern s32 D_801E589C;
extern s32 D_801E58B8;
extern s16 D_801E76D4;
void func_8010D5FC(s32 fd);
s32  func_801A2944(f32 x, Actor *a);
void func_80179524(void);
void func_80125794(void);
void func_80128F74(void);
void func_80129AFC(void);
s32  func_80128D34(void);

void func_80123514(void) {
    if (D_801E7530[0].unk00 < 4 || D_801E7530[0].unk00 > 5) {
        return;
    }
    if (D_801EC7D2 == 0) {
        if (D_801E7466 != 0) {
            if (--D_801E7466 == 0) {
                func_80128DF8(D_801E7530[0].unk11, 1, 1);
            }
        } else if (D_801E7460 != 0) {
            func_801493EC(&D_8029F978.unk34, &D_8029F978.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
            func_801493EC(&D_802902D8.unk34, &D_802902D8.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
            func_80160228(&D_802902D8, 1);
            if (D_802902D8.unkDC->unk02 == 3) {
                if (func_801A2944(1163.0f, &D_802902D8) != 0) {
                    D_802902D8.unkD4->unk04 = 0x29;
                    D_8029F978.unk58.y = 9.0f;
                }
                if (func_801A2944(1177.0f, &D_802902D8) != 0) {
                    func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
                    func_80178134(0xA5, &D_802902D8.unk34, 100, 0x8C);
                    func_801B7764(&D_8029F978.unk34, 5, 0x13);
                    D_8029F978.unk26 = 0;
                    func_801B13CC();
                    D_8029F978.unk34.y = -8000.0f;
                    D_8029F978.unk28 &= ~1;
                }
                if (D_802902D8.unkDC->unk4C > 1275.0f) {
                    VSCALE(&D_802902D8.unkBC, 0.8);
                }
            }
            if (D_801EC7D2 == 0 && (D_802902D8.unkDC->unk04 == 4 || --D_801E7460 == 0 ||
                                    (D_801FB280[D_80202218].button & 0x8000))) {
                func_80128DF8(D_801E7530[0].unk11, 1, 1);
            }
        } else if (D_801E7620 != 0) {
            if (D_801E7530[0].unk58 != NULL) {
                func_801493EC(&D_8029F978.unk34, &D_8029F978.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
                D_8029F978.unk34.y = ((Plat *)D_801E7530[0].unk58)->act.unk34.y + 6.0f + D_8029F978.unk30;
                D_802902D8.unkD4->unk04 = 3;
            }
            if (--D_801E7620 == 40) {
                func_80178134(0x14E, &D_802902D8.unk34, 100, 0x9B);
            }
            if (D_801E7620 == 20) {
                func_80178134(0x14E, &D_802902D8.unk34, 100, 0xB4);
            }
            if (D_801E7620 == 0) {
                func_80128DF8(3, 0, 1);
            }
        } else if (D_802004E0 > D_801E76D4 * 20) {
            D_80290188[4]++;
        }
    }
    if (D_801E7530[0].unk01 == 8) {
        func_80125794();
    } else if (D_801E7530[0].unk01 == 0x2F) {
        func_80128F74();
        func_80179524();
    } else if (D_801E7530[0].unk01 == 0x2E) {
        func_80129AFC();
        func_80179524();
    }
    if (func_8014D5E0() != 0 && (D_801E7530[0].unk54 & 1)) {
        if (D_801EC7F0 == 1) {
            func_8010D5FC(D_801FAA18);
        }
        if (D_80000300 == 0) {
            D_801F94CC = (f32)D_80290188[4] / 16.666666666666668;
        } else {
            D_801F94CC = (f32)D_80290188[4] / 20.0f;
        }
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        switch (D_801E7530[0].unk11) {
        case 22:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 0x2F;
            D_801E7530[0].unk00 = 8;
            break;
        case 21:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 9;
            D_801E7530[0].unk03 = 0;
            D_801E7530[0].unk00 = 8;
            break;
        case 16:
        case 17:
        case 18:
        case 19:
            D_801EFD00 = -1;
        case 20:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = D_801E7390[D_801E7530[0].unk03].unk02[D_801E7530[0].unk11 - 16];
            D_801E7530[0].unk00 = 8;
            break;
        case 24:
            D_801E7530[0].unk00 = 8;
            break;
        case 15:
            D_801E747C = 0;
            D_802004E0 = 0;
            D_801E7530[0].unk00 = 1;
            break;
        case 14:
            if (D_801E7530[0].unk01 == 0x2E) {
                D_801E7530[0].unk00 = 8;
                D_801E7530[0].unk02 = D_801E7530[0].unk01;
                D_801E7530[0].unk01 = 0;
                D_801E7530[0].unk04 = D_801E7530[0].unk03;
                D_801E7530[0].unk03 = 0;
            }
            break;
        case 1:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01++;
            break;
        case 2:
            if (D_801E7530[0].unk01 == 0x26) {
                D_801EC7F0 = 2;
            }
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 8;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01++;
            break;
        case 3:
            if (((D_801EAA44[D_801EAB24].unk04 >> D_801E6910[D_801E7530[0].unk01].unk2C) & 1) == 0) {
                D_801EAA44[D_801EAB24].unk12++;
            }
            D_801E7530[0].unk05[D_801E7530[0].unk03] = 1;
            D_801EFD00 = -1;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            if (func_80128D34() != 0) {
                D_801E7530[0].unk01 = 0x2A;
            } else {
                if (D_80297BEC & 0x1000000) {
                    D_801E7530[0].unk01 = 7;
                } else {
                    D_801E7530[0].unk01 = D_801EAA44[D_801EAB24].unk13;
                }
                D_801E7530[0].unk03 = 0;
            }
            D_801E7530[0].unk00 = 9;
            break;
        case 4:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = D_801E7390[D_801E7530[0].unk03].unk02[4];
            break;
        case 5:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 0x2A;
            break;
        case 12:
            D_801E7530[0].unk00 = 8;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 8;
            D_801E7530[0].unk04 = 0;
            if (D_801EAA44[D_801EAB24].unk12 == 0) {
                D_801EAA44[D_801EAB24].unk12 = 1;
            }
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else {
                D_801EFD00 = -1;
            }
            break;
        case 13:
            if (D_801E7530[0].unk01 == 0x2A) {
                if (D_8029F978.unk2C != &D_802902D8) {
                    if (D_801EFCFC == 0) {
                        D_801EFD00 = 0x2A;
                        D_801EFCD8 = D_8029F978.unk34;
                    }
                } else if (D_801EFCFC == 0) {
                    D_801EFD00 = -1;
                }
            }
            D_801E7530[0].unk00 = 8;
            D_80299398 = 0;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            if (D_80297BEC & 0x1000000) {
                D_801E7530[0].unk01 = 7;
            } else {
                D_801E7530[0].unk01 = D_801EAA44[D_801EAB24].unk13;
            }
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk03 = 0;
            func_8012801C();
            if (D_801E589C != 0) {
                D_801E7530[0].unk00 = 1;
            }
            break;
        case 6:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 1;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 7:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 2;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 8:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 3;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 9:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 4;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 10:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 5;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 11:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 6;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        }
        if (D_801E7530[0].unk01 >= 0x2C && D_801E7530[0].unk01 <= 0x2D) {
            D_801E7530[0].unk00 = 1;
            D_801E58B4 = 1;
            D_801E58B8 = 0;
            D_801EC748 = 0;
        }
        if (D_801E7530[0].unk01 == 0x2B) {
            D_801E7530[0].unk00 = 0xE;
            D_802004E0 = 0;
        }
        if (D_801EAA44[D_801EAB24].unk11 == 2 && D_801E7530[0].unk11 != 0xF && D_801E7530[0].unk11 != 0x18) {
            D_801E747C = 0;
            D_802004E0 = 0;
            if ((D_801E7530[0].unk54 & 2) &&
                D_801F94CC < D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score) {
                D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score = D_801F94CC;
                D_801E7530[0].unk00 = 1;
                D_801E58B4 = 5;
                D_801E58A8 = 0;
                D_802004E0 = 0;
                D_801E747C = 0;
                func_80177A14(0x19);
            } else {
                func_8011FD80();
                D_801E7530[0].unk00 = 0xF;
                func_8011D88C(1);
            }
        }
    }
}

/* ---- the tool change, as a patch (NOT applied on this branch) ----------

diff --git a/tools/fixup_asm.py btools/fixup_asm.py
old mode 100755
new mode 100644
index 9a7879b..8f37f4b
--- a/tools/fixup_asm.py
+++ btools/fixup_asm.py
@@ -128,7 +128,7 @@ def reads_reg(line, reg):
 SYMBASE_SDK_SKIP = ("lw", "lh", "lhu", "lb", "lbu")
 SYMBASE = re.compile(
     r'^(\s*)(lw|sw|lh|lhu|lb|lbu|sh|sb|lwc1|swc1)\s+'
-    r'(\$[a-z0-9]+),\s*([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\((\$[a-z0-9]+)\)\s*$')
+    r'(\$[a-z0-9]+),\s*([A-Za-z_]\w*(?:\s*[+-]\s*[0-9A-Fa-fx]+)?)\((\$[a-z0-9]+)\)\s*$')
 
 # Three-operand div/divu macro. GNU as puts the div itself in the delay slot of
 # the divide-by-zero check; the period assembler emitted the div first and
@@ -148,10 +148,10 @@ DIV = re.compile(r'^(\s*)(div|divu|rem|remu)\s+(\$[a-z0-9]+),\s*(\$[a-z0-9]+),\s
 # not, because that register holds the value being stored, so it uses $at.
 BARESYM_LOAD  = re.compile(
     r'^(\s*)(lw|lh|lhu|lb|lbu)\s+(\$[a-z0-9]+),\s*'
-    r'([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\s*$')
+    r'([A-Za-z_]\w*(?:\s*[+-]\s*[0-9A-Fa-fx]+)?)\s*$')
 BARESYM_STORE = re.compile(
     r'^(\s*)(sw|sh|sb)\s+(\$[a-z0-9]+),\s*'
-    r'([A-Za-z_]\w*(?:\s*\+\s*[0-9A-Fa-fx]+)?)\s*$')
+    r'([A-Za-z_]\w*(?:\s*[+-]\s*[0-9A-Fa-fx]+)?)\s*$')
 
 MOVE = re.compile(r'\bmove\s+(\$[a-z0-9]+),\s*(\$[a-z0-9]+)')
 # cc1 emits the assembler macros "s.d"/"l.d", not sdc1/ldc1. Two operand forms:

*/
