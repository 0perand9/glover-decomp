#ifndef VARIABLES_H
#define VARIABLES_H

/* The game's globals, each declared once.
 *
 * A global is here when more than one game file refers to it and every one of
 * those files is byte-identical with this declaration (make objcheck).
 *
 * MEMBER OR GLOBAL OF ITS OWN. An address inside an object is declared as that
 * object's member, never as a symbol of its own: under this compiler the two
 * compile differently as soon as a function touches the object twice (see
 * "The vector-access mechanism" in notes/func_8016A058/HANDOFF.md), so the
 * spelling is a claim the ROM can test. Where a file is byte-exact only with
 * the free-standing spelling, it keeps its own declaration, marked
 * FREE-STANDING EXCEPTION with the measurement, and
 * notes/reconcile/EXCEPTIONS.md lists it.
 *
 * Kept in address order, and for the .bss that order is load-bearing:
 *
 * THE .bss RULE: ALL OF A DEFINING FILE'S UNINITIALISED GLOBALS, OR NONE.
 * A file that DEFINES its uninitialised globals (today src/code_80133E60.c;
 * the Makefile's `COMM_IN_ORDER := 1` lines mark them) gets them placed in
 * .bss in the order it FIRST DECLARES them, headers included: cc1 writes the
 * .comm lines at the end of the file in first-declaration order and the link
 * keeps it (notes/STITCH_FREE.md, "What a header may and may not do";
 * measured there with D_801FAA90 and gSiMesgQ). So an `extern` here for one
 * such global, seen before the file's own definitions, moves that variable
 * to the front of the file's block and the ROM no longer matches. Therefore:
 *
 *   - Either this header declares EVERY uninitialised global the file
 *     defines, private ones too, as one run in address order (which is the
 *     order this header is kept in anyway, and is then information the ROM
 *     gives: the order the original declared them in), or it declares NONE
 *     of them and the files that use one keep a local `extern`.
 *   - "All" is the end state. A file is at "none" only while something
 *     stands in the way, and the reason is written at the table below.
 *   - Initialised globals are not affected: .data follows the definition.
 *
 * notes/reconcile/var.py enforces it (it refuses to add one such global by
 * itself; `var.py bss FILE` adds a file's whole set in one step and
 * `var.py check` verifies the header), and `make objcheck` fails on a
 * violation, since the defining object's .bss symbols move; its message says
 * so.
 *
 *   defining file         state  since
 *   src/code_80133E60.c   all    its fourteen, D_801FA9E0 .. D_801FB280, are
 *                                one run below, in the order the file
 *                                defines them. (It was at "none" while two
 *                                of them had SDK types no game file could
 *                                name; PR/os_cont.h ended that.)
 *   src/code_8014F400.c   all    its four, D_8028F780 .. D_8028F814.
 *   src/code_80150110.c   all    its one, D_8028F828.
 *   src/code_801779C0.c   all    its six, D_802903C0 .. D_80290428.
 *   src/code_80162BE0.c   all    its three, D_8028F8E0 .. D_8028FB98.
 *   src/code_80165340.c   all    its sixteen, D_8028FBA0 .. D_802902D8.
 *   src/code_80179810.c   all    its two, D_80290430 and D_802904D0.
 *   src/code_80180A80.c   all    its eleven, D_802978E8 .. gTexAiRipple.
 *   src/code_80188F90.c   all    its ten, D_80297C30 .. D_802991A0.
 *   src/code_8018A9D0.c   all    its one, D_80299210.
 *   src/code_8018B310.c   all    its four, D_80299290 .. D_802993A0.
 *   src/code_8018E380.c   all    its one, D_80299488.
 *   src/code_8018E660.c   all    its four, D_802994A0 .. D_80299508.
 *   src/code_80191120.c   all    its three, D_802996A8 .. D_802996E8.
 *   src/code_801AE510.c   all    its sixteen, D_8029F430 .. D_8029FA60.
 *   src/code_801B4010.c   all    its one, D_8029FA70.
 *   src/code_801B6370.c   all    its two, D_8029FA80 and D_802A2000.
 *   src/code_801BB710.c   all    its three, gCheatCodeGlyphs .. gCheatCodeShown.
 *   src/code_8012C5E0.c   all    its twenty globals; it defines its .bss
 *                                above its #include of this header, because
 *                                three of the block are static.
 *   src/code_80132940.c   all    its three, D_801FA9A8 .. gSaveChecksums.
 *   src/code_8012ACC0.c   all    its six, gCameoSavedCamFollow .. gCameos.
 *   src/code_8011AB30.c   all    its nine globals; .bss defined above the
 *                                #include (two statics).
 *   src/code_8011C7F0.c   none   .bss defined above the #include (eight
 *                                statics); other files keep local externs.
 *   src/code_80117020.c   none   its four are declared where they are used.
 *   src/code_80118B70.c   none   its one is used by no other file.
 *   src/code_8012C2B0.c   none   its two are used by no other file.
 *   src/code_801326F0.c   none   its one has a type only that file has.
 *
 *   src/code_801B7B40.c   all    its fourteen, D_802AA700 .. D_802AAFD8, one
 *                                run in address order (the extent is in
 *                                notes/DATA_HIGH_EXTENTS.md).
 */

#include "common.h"
#include "structs.h"

extern s32 D_80000300;
extern u8 D_801068B4[];
extern u8 D_801068BC[];
extern u8 D_801068C4[];
extern u8 D_801068CC[];
extern u8 D_801068D4[];
extern u8 D_801068DC[];
extern u8 D_801068EC[];
extern u8 D_801068F4[];
extern u8 D_801068FC[];
extern u8 D_80106D60[];
extern u8 D_80106D78[];
extern u8 D_80106D98[];
extern u8 D_80106DB8[];
extern u8 D_80106DDC[];
extern u8 D_80106DE4[];
extern u8 D_80106DF4[];
extern u8 D_80106E14[];
extern u8 D_80106E20[];
extern u8 D_80106E2C[];
extern u8 D_80106E4C[];
extern u8 D_80106E54[];
extern u8 D_80106E78[];
extern s32 D_801E5894;
extern s32 D_801E5898;
extern s32 D_801E589C;
extern f32 D_801E58A0;
extern s32 D_801E58A4;
extern s32 D_801E58A8;
extern s32 D_801E58B4;
extern s32 D_801E58B8;
extern s32 D_801E64C0;
extern s32 D_801E64C8;

/* The four swing slots' kinds, src/code_8010E0D0.c's array. (code_80110520.c) */
extern s32 D_801E650C[];

extern f32 D_801E6598;
extern s32 D_801E65B0;
extern s32 D_801E65C0;
extern s32 D_801E65C4;
extern s32 D_801E6608;
extern f32 D_801E6614[4];

/* The alpha last sent to the RDP. s16 by the ROM: as u16 func_80143AFC
 * (code_801425D0.c) changes; code_80139D70.c, which had u16, is identical
 * either way. */
extern s16 D_801EC878;

/* func_80142A10's globals. The model handles are ActSkel * because that is what
 * func_80151FD0 loads into (Actor.unkC8 is the same type). (code_801425D0.c) */
extern Kind D_801F0330[];

/* The HUD meters of src/code_8014A5C0.c; [3] is the lives readout. (code_8018B310.c) */
extern Meter D_80284DC0[];

extern ListB D_8028D9C0;
extern ListC gBackdrops;


extern ListJ D_80299250;
/* The default best times, gBestTimes's backup: six-byte records at alignment
 * 2, the layout four files call LevelBest (code_8011C7F0.c's comment has it).
 * A complete type and not `u8[]`, because code decides it: func_80115CE4
 * (code_80114740.c, -O2) copies five records at a time with inline
 * lwl/lwr words and an `lh`/`sh` tail (0x80116B08..0x80116B7C), which cc1
 * emits for memcpy only when BOTH declarations are known to be 2-aligned; a
 * cast does not carry alignment into memcpy and an incomplete tag fixes the
 * declaration's at 1 (both measured: lb/sb tails). LevelBest is in
 * include/structs.h now; code_8011C7F0.c defines the table. The two -O0
 * objects that pass it to memcpy as bytes (code_80132940.c,
 * code_80139D70.c) emit calls either way. */
extern LevelBest gBestTimesDefault[];

extern s16 gExitWalkTimer;
extern s16 D_801E7464;
extern s32 gGameOverTick;
extern s32 gScreenTick;
extern Difficulty gDifficulties[];

/* The game-state record; see GameState in structs.h for what is and is not
 * established about it. */
extern GameState gGameState[];

extern s16 gWarpTimer;
extern s16 D_801E7658;

/* `lh`/`sh` at every reference in the ROM, and a real variable rather than a
 * constant -- it drives a real `mult`. (code_8011C7F0.c) */
extern s16 gSfxVolume;

extern Hit *D_801E76B0;
extern s16 gClockDelay;
extern s16 gTimeUpTimer;

/* The default high-score table, gHiScores's backup: six 8-byte records,
 * code_8011C7F0.c's HiScore. Typed for the same reason as gBestTimesDefault above:
 * func_80115CE4 copies the 0x30 bytes with a word-aligned loop
 * (0x80116AC0..0x80116AEC) and no run-time alignment test. */
extern HiScore gHiScoresDefault[];

/* The 0x1C-byte save slot src/code_80132940.c recovered, with the members
 * src/code_8011C7F0.c added. (code_8010E0D0.c)
 *
 * A save slot, six of them at 0x801EAA44 (src/code_80132940.c recovered it;
 * the two words are src/code_8011C7F0.c's). (code_8012C5E0.c) */
extern SaveSlot gSaveSlots[];

/* s16 in src/code_80132940.c, which indexes the same array with it. (code_8011C7F0.c) */
extern s16 gSaveSlotIndex;

/* Set by eepCheckSignature when the EEPROM's four-byte signature matches. (code_80132940.c) */
extern u8 gSaveSigned;

extern char *D_801EAD20[][3];
extern char *D_801EADB0[][3];
extern char *D_801EADF8[][3];
extern Unk801EAF00 D_801EAF00[];
extern s32 D_801EC740;
extern u8 D_801EC748;
extern u8 D_801EC749;
extern s16 *D_801EC768;
extern f32 D_801EC7A0;
extern u8 D_801EC7A4;
extern u8 D_801EC7A5;
extern u8 D_801EC7A6;
extern u8 D_801EC7A7;
extern u8 D_801EC7A8;
extern Vec3f D_801EC7B0;
extern s32 D_801EC7C8;

/* jalloc's switch between the two ends of the table: allocations made
 * once the frame counter D_802004E0 is running, with D_801EC7CC at 2 or more,
 * are dynamic. Both are s32 in the files that own them. (code_8013FBC0.c) */
extern s32 D_801EC7CC;

extern u8 D_801EC7D0;
extern u8 D_801EC7D2;
extern u8 D_801EC7D3;
extern u8 D_801EC7D8;
extern s16 D_801EC7DA;
extern s16 D_801EC7DC;
extern s16 D_801EC7DE;
extern s16 D_801EC7E0;
extern u8 D_801EC7E2;
extern u8 D_801EC7E3;
extern u8 D_801EC7E6;
extern u8 D_801EC7EB;
extern u8 D_801EC7EC;
extern s32 D_801EC7F0;
extern u8 D_801EC7F4;
extern s32 D_801EC818;
extern s32 D_801EC860;
extern s32 D_801EC86C;
extern u8 D_801EC879;
extern f32 D_801ED3BC;

/* The zero vector (.data, all zeros): passed as the velocity of a particle
 * that starts at rest, and copied whole. Its members are floats:
 * func_8011C870 copies it into D_802978E8's leading vector and then writes
 * that vector's .y with swc1. Seventeen files. */
extern Vec3f D_801ED3C4;

extern Quat D_801ED3D0;

/* An axis and an angle: its vector part is copied whole and passed on its own
 * (see Quat in include/structs.h). Five files. */
extern Quat D_801ED3E0;

extern u8 D_801ED403;
extern u8 gShowPadSprites;
extern s32 D_801ED670;
extern f32 D_801ED680;
extern u8 D_801ED684;
extern Vec3f D_801ED68C[];
extern Vec3f D_801ED6EC[];
extern SurfType D_801ED74C[];

/* The ball's ActBeh (src/code_80191120.c points other actors at elements of
 * the same array). (code_801AE510.c) */
extern ActBeh D_801ED8F0[];

extern Vec3f D_801EE8E4;
extern u8 D_801EEB60;
extern f32 D_801EEB68;
extern s32 D_801EEB70;
extern s32 D_801EEB74;
extern s16 D_801EEB78;
extern f32 D_801EEB84;
extern u8 D_801EEBAC;
extern f32 D_801EEC14[];
extern f32 D_801EEC40;
extern f32 D_801EF444;
extern f32 D_801EF474;
extern s32 D_801EF480;
extern s32 D_801EF484;
extern s8 D_801EFC80[];
extern u8 D_801EFC92;
extern u8 D_801EFCA0;
extern Vec3f D_801EFCCC;
extern Vec3f D_801EFCD8;
extern s32 D_801EFCF8;
extern s32 D_801EFCFC;
extern s32 D_801EFD00;
extern s32 D_801EFD50;

/* What the game's stock sprites animate from: func_8014B7F0 is given an
 * element (three files; one had declared them as pictures). */
extern WidgetDesc D_801EFD64[];

extern s32 D_801EFDC0;
extern Vec3f D_801EFDE8[];
extern f32 D_801F00A0;
extern u8 *D_801F00A8[];
extern s32 D_801F0198;
extern ShadQuad D_801F0238;
extern s16 D_801F19B0;
extern s32 D_801F19B8;
extern s32 D_801F19BC;
extern Rgb D_801F19C0[];
extern f32 D_801F1A6C;
extern f32 D_801F1A94;
extern s16 D_801F1A98[];
extern u8 D_801F20F0;

/* The model the "big ball" switch gives the ball, an index into the names
 * D_801F00A8 and the scales D_801EFDE8. (code_801BB710.c) */
extern u8 gCheatEnemyBall;

extern u8 gCheatCodeLen;
extern s32 gCheatTextTick;
extern CheatNote gCheatNotes[];

/* osClockRate: a u64, divided into cycles * 1000000 to get microseconds. (code_80132940.c) */
extern u64 D_801F43D0;

/* The .bss of src/code_8010E0D0.c, all of it, in address order: that file
 * defines it above its #include of this header (the .bss rule). */
extern LightNode D_801F6040;
extern Backdrop *D_801F6098;
extern f32 D_801F60A0[4];
extern u8 D_801F60B0[0x78];
/* [0..3] are the swing stages. [4] is the word splat labels D_801F6138, and
 * it has to be reached through this array: func_8010F520 loads it as
 * 0x10($s2) off the register holding &D_801F6128[0], which only an address
 * expressed against the same symbol can become -- as a separate
 * `extern s32 D_801F6138` that function is 270 words against 267. Whether the
 * original was a longer array or a struct of {s32[4]; s32} the codegen does
 * not say (both spellings are byte-identical). Nothing shows the word after
 * it, D_801F613C, to belong to the same object, so that one stays a scalar. (code_8010E0D0.c) */
extern s32 D_801F6128[5];
extern s32 D_801F613C;
extern u8 D_801F6140[0x1D0];
extern ObjB D_801F6310;
extern ObjB D_801F6388;
extern s32 D_801F63FC;
extern s32 D_801F6400;
extern u8 D_801F6408[0x28];
extern f32 D_801F6430[4];
extern ObjB D_801F6440[2];
extern s32 D_801F6528;

/* The .bss of src/code_80112830.c, in address order (the .bss rule). */
extern ObjB D_801F69D0[6];
extern s32 D_801F6C88;

/* The .bss of src/code_80114740.c, all of it, in address order (the .bss
 * rule). */
extern s32 D_801F6C90;
extern s32 D_801F6C94;
extern s32 D_801F6C98;
extern s32 D_801F6C9C;
extern s16 D_801F6CA0;
extern s32 D_801F6CA4;
extern s32 D_801F6CA8;
extern s32 D_801F6CAC;
/* 8-byte records whose first word points to text. (code_8012C5E0.c) */
extern s32 D_801F6CB0;
extern f32 D_801F6CB4;
extern f32 D_801F6CB8;
extern f32 D_801F6CBC;
extern s32 D_801F6CC0;
extern s32 D_801F6CC4;
extern ObjB D_801F6CC8[2];
extern s32 D_801F6DB0;

/* The seven globals of src/code_8011AB30.c's .bss, in order. That file
 * defines its .bss above its #include of this header (two of the block are
 * static), so this list cannot reorder it. */
extern Vec3f D_801F7D40;
extern Vec3f D_801F7D58;
extern s32 D_801F7D70;
extern s32 D_801F7D74;
extern f32 D_801F7D78;
extern s32 D_801F7D7C;
extern s32 D_801F7D80;
extern s32 D_801F7D84;
extern s32 D_801F7D88;

/* THE .bss OF src/code_8012ACC0.c, WHOLE AND IN ORDER (the rule at the top
 * of this file): gCameoSavedCamFollow to gCameos. The last is the sequence list and
 * its count, see CameoList (code_8011AB30.c, code_8011C7F0.c, code_8012ACC0.c,
 * code_8012C5E0.c, code_80139D70.c, code_8019A990.c). */
extern Vec3f *gCameoSavedCamFollow;
extern Vec3f *gCameoSavedCamFollowVel;
extern Hit D_801F95C8;
extern Hit D_801F95F0;
extern Vec3f gCameoCamPos;
extern CameoList gCameos;

/* The twenty globals of src/code_8012C5E0.c's .bss, gClockFrames to D_801FA930,
 * in order. That file defines its .bss above its #include of this header
 * (three of the block are static), so this list cannot reorder it. */
extern s16 gClockFrames;
extern Plat *D_801FA6A4;
extern Vec3f D_801FA6A8;
extern Vec3f D_801FA6C0;
extern Vec3f D_801FA6D8;
extern f32 D_801FA6F0[3];
extern s32 D_801FA6FC;
extern Spr D_801FA700;
extern u8 D_801FA738;
extern s32 D_801FA73C;
extern s32 gCheatShowIndex;
extern s32 gCheatShowAlpha;
extern f32 gCheatShowSlide;
extern s32 D_801FA74C;
extern s32 D_801FA750;
extern s16 gClock;
extern Actor D_801FA758;
extern Actor D_801FA840;
extern Spr *D_801FA928[2];
extern Vec3f D_801FA930;

/* THE .bss OF src/code_80132940.c, WHOLE AND IN ORDER (the rule at the top
 * of this file): three lines, D_801FA9A8 to gSaveChecksums. */
extern u8 D_801FA9A8[];

extern u8 gSaveQueue[];
extern s32 gSaveChecksums[];

/* THE .bss OF src/code_80133E60.c, WHOLE AND IN ORDER (the rule at the top of
 * this file): fourteen lines, D_801FA9E0 to D_801FB280. Do not remove one,
 * reorder them, or declare one of them earlier in any header; the file's own
 * definitions carry the evidence for each type. */
extern s32 D_801FA9E0;

extern u16 D_801FA9E4;
extern s32 D_801FA9E8;
extern OSMesgQueue D_801FA9F0;
extern OSContStatus D_801FAA08[4];
extern s32 D_801FAA18;
extern f32 D_801FAA1C;
extern OSMesg D_801FAA20[8];
extern u8 D_801FAA40[0x50];
extern Pad190 D_801FAA90[5];
extern s16 *D_801FB260;
extern OSMesg D_801FB264[1];
extern OSMesgQueue gSiMesgQ;
extern OSContPad D_801FB280[4];

/* end of the .bss of src/code_80133E60.c */
extern s32 D_802004E0;

extern s32 D_80201004;

/* The queue the game's PI reads wait on: osCreateMesgQueue(&gDmaMesgQ,
 * &D_802586EC, 1) in src/code_80139D70.c. Five files; four had it as bytes. */
extern OSMesgQueue gDmaMesgQ;

extern u8 gControllerThread[];

/* u8 in src/code_80139D70.c. (code_8011C7F0.c) */
extern u8 gPadPort;

extern u8 gGraphicsThread[];
extern u8 D_8025D0B0;
extern u8 *D_8025D0C0;
extern u8 gDmaIoMesg[];

/* The shared buffer every file formats its debug output into; the result
 * goes to debugPrint / debugCrash in code_80139D70.c. */
extern u8 gDebugBuf[];

extern Vec3f D_8025D678;

/* A table of actor pointers: func_801431AC walks it after the three lists
 * below (five files). */
extern Actor *D_80269F40[];

/* The three lists of actors (ActorList in include/structs.h has the evidence
 * that each is one object with its count): chained through unk10/unk14,
 * unk08/unk0C and unk00/unk04 in that order. They are NOT contiguous: the
 * second ends at 0x8026A140 and the third starts at 0x8026A148, with two
 * symbols of their own, D_8026A140 and D_8026A144, between. */
extern ActorList D_80269F70;

extern ActorList D_8026A058;
extern ActorList D_8026A148;

/* The matrix stack (see MtxStack above), and the shared debug-print buffer
 * code_8014A5C0.c / code_80180A80.c also declare as u8 gDebugBuf[]. (code_80147000.c) */
extern MtxStack gMtxStack;

extern s32 D_80284E98;

/* The list of sprites (SprList, include/structs.h). Four files. */
extern SprList D_802892D8;

extern s32 D_80289398;
extern Fog D_8028D7E0;
extern Actor gFadePlane;
extern Actor gFadeStar;
extern s32 D_8028F1FC[];
/* code_8014F400.c's .bss, with an unreferenced word between the two
 * tables (see its definitions). */
extern s32 D_8028F780[20];
extern u8 D_8028F7D0[4];
extern Unk8028F7D8 D_8028F7D8[5];
extern Unk8028F7DC D_8028F7DC[];
extern s32 D_8028F814;
extern ObjBank D_8028F828[5];

/* An actor record; code_801779C0.c, the sound layer, uses it as the
 * listener. That it is an actor: 0x8028F8E0 is handed to
 * func_8015D020 next to D_802902D8 and D_8029F978 (code_80139D70.c), so it
 * is the same kind of object, and code_801779C0.c reads its position at
 * +0x34, a heading at +0x7C and the byte at +9 of what +0xD4 points to,
 * exactly as it does for D_802902D8. It ends at 0x8028F9C4; what follows
 * (the camera object) is not declared here yet. */
extern Actor D_8028F8E0;

/* The camera object; see Camera in include/structs.h for its extent and for
 * the open question of its base (0x8028F9C8 or 0x8028F9C4). */
/* The object at 0x8028F9C8 that src/code_80165340.c derives (its `Camera`,
 * `Aud` at +0x38 in src/code_8011AB30.c): a float, an actor record at +4,
 * two pointers to the position and velocity it follows, and the members
 * func_8017E49C sets besides. (code_80179810.c)
 *
 * The object at 0x8028F9C8 (src/code_80165340.c derives its start and calls
 * it Camera; src/code_8011AB30.c bases the same storage at 0x8028FA00).  The
 * two pointers func_80194D30 retargets are what it follows: a position and a
 * velocity. (code_80191120.c) */
extern Camera D_8028F9C8;
/* code_80162BE0.c's last word; code_80133E60.c reads it. */
extern s32 D_8028FB98;

/* Where Glover's left and right shin materials keep their palette words:
 * func_80150110 fills [0] for "GShinL" and [1] for "GShinR", once per
 * material kind (this pair for one, D_802902D0 below for the other), and
 * src/code_8018B310.c writes the skin texture's words through them when a
 * power-up recolours him.
 * AN ARRAY OF TWO AND NOT TWO POINTERS, by the ROM (func_8018C700, case 3):
 * the load of [0] at 0x8018C8EC stands BEHIND the store to
 * D_802902D8.unk28 (0x8018C8E8, through a register). A pointer variable of
 * its own is a scalar at a fixed address, which sched1 moves above a store
 * to a structure member; an array element is not, and stays. Measured: two
 * scalars 801/807 in the best of the 24 orders of that case's four
 * statements, the array 807/807.
 * RULING NEEDED (both pairs): in form this is the contract's "declaring a
 * scalar as an array".  What the ROM shows is that each first pointer is a
 * member of an aggregate, by codegen two scalars cannot give.  What it does
 * not show is the aggregate's extent, that it is exactly the pair: that is
 * read from func_80150110 (left and right of one material) and from
 * D_8028FBB8[2], the two skin textures these words come from.
 * LARGER STRUCT? Checked 2026-12-09 (notes/BLANKET_REVISIT.md), for this
 * pair and D_802902D0: none shown. Every instruction in the ROM that touches
 * either pair addresses it by its own symbol (%hi/%lo of the pair, [1] as
 * +4); nothing reaches it off a neighbour's base or a neighbour off its base.
 * The neighbours (D_8028FBB8[2] here, the Actor D_802902D8 behind D_802902D0)
 * are aggregates already, so their codegen could not tell a larger record
 * from separate globals either. The other materials' words that
 * func_80150168 records (D_8029F438/D_8029F96C for "gball", D_8029F45C/
 * D_8029FA5C for "cball", D_8029F968/D_8029F5D0 for "gbl_bt") sit at no
 * common offset from anything, so they show no per-character record. The
 * pair is the smallest aggregate the ROM requires and the largest its users
 * show. */
/* code_80165340.c's .bss begins: a rotation. */
extern Quat D_8028FBA0;
extern s32 *D_8028FBB0[2];
/* Glover's two skin textures (code_8018B310.c binds into them). */
extern Src *D_8028FBB8[2];
extern Vec3f D_8028FBC0;

extern f32 D_8028FBCC;
extern s32 D_8028FBD0;

/* The 0x5AC-byte object at 0x8028FBD8, whose base and extent
 * src/code_80165340.c derives (func_801758D0 zeroes exactly that); see Unk5AC
 * in include/structs.h. */
extern Unk5AC D_8028FBD8;

/* The 100 bytes behind it, [0x80290188, 0x802901EC).  gameInitNew and
 * gameInitFromSlot (matched, src/code_8011C7F0.c) zero exactly that with
 * memZero(D_80290188, 100), and gameInitFromSlot stores 0x802901E0 as
 * "sw 0x58($s0)" off &D_80290188 (0x8011FCE0).  Every access anywhere is a
 * word, or a byte of one narrowed by a byte store (src/code_80132940.c), so
 * twenty-five s32; an array, as that file declares it -- a struct of words
 * would assemble identically.  [18] is shown to be an element here too: its
 * load keeps its place after case 30's D_801FAA90[i].unk0E8 store in
 * func_8016A058 (a varying in-struct store may alias an in-struct load, not a
 * scalar), landing in $v1 just ahead of the test, so case 6's tail
 * cross-jumps to 0x8016D88C.  [5..19] are fifteen counters walked as one run
 * (src/code_8014A5C0.c, src/code_801A8E30.c, src/code_801AE510.c). */
extern s32 D_80290188[25];
extern Vec3f D_802901F0;
extern s32 D_802901FC;
extern Vec3f D_80290200;
extern Bullet *D_8029020C;
extern Vec3f D_80290210[8];
extern Vec3f D_80290270[8];

/* The second pair of shin palette words (see D_8028FBB0 above).
 * AN ARRAY OF TWO AND NOT TWO POINTERS, by the ROM, at two sites
 * (func_8018D39C 0x8018D698..0x8018D6DC, func_8018C700 0x8018C914..0x8018C958):
 * `if (p[0] != NULL) *p[0] = v; if (p[1] != NULL) *p[1] = v;` loads [0]
 * TWICE, once for the test and once for the store, and [1] once. For a
 * pointer variable of its own both loads are the same (mem (symbol_ref)) and
 * cse makes them one (measured: 605 instructions for the ROM's 607). For an
 * element, expand puts the address in a register for the test and not for
 * the pointer being stored through; cse's find_best_addr folds an address
 * back only when it is not a bare register, so at offset 0 the two loads
 * never meet, while at offset 4 the address is a sum, is folded, and they
 * do. The asymmetry between the two elements is that rule and nothing else
 * produces it. No larger struct is shown (see D_8028FBB0 above): in
 * particular nothing addresses D_802902D8, the actor directly behind, from
 * this pair's base. */
extern s32 *D_802902D0[2];

/* An actor record: Glover, in code_8015C350.c's reading of func_8016225C
 * (the ROM does not name it). BASE: func_8011C36C (code_8011AB30.c)
 * forms 0x802902D8 as "addiu $a0,$s0,-0x34" off &0x8029030C, and 0x8029030C
 * itself as -0x54 off &0x80290360; func_8011BD60 forms 0x8029030C and
 * 0x80290330 as -0x88 and -0x64 off &0x80290394. cse's use_related_value can
 * only relate two addresses that share a symbol base, so these are one
 * object and it starts at or below 0x802902D8. That it starts AT 0x802902D8
 * is from its being passed where an actor is expected. */
extern Actor D_802902D8;

/* code_801779C0.c's .bss, in its order: the sound list (code_801B7B40.c and
 * code_8011C7F0.c walk its sentinel), the music data, an unreferenced word,
 * the bank, the song, a word. */
extern ListR D_802903C0;
extern u8 *D_80290410;
extern u8 D_80290414[4];

/* (code_801326F0.c, code_801779C0.c) */
extern PtrBank D_80290418;

extern Song D_80290420;
extern s32 D_80290428;

/* code_80179810.c's .bss: the rope table and the list of platforms. */
extern Chain D_80290430[10];
/* The list of platforms: see PlatList in include/structs.h for why the count
 * and the sentinel are one object. Two held files still name the sentinel
 * as a symbol of its own, D_802904D4 (notes/reconcile/BLOCKERS.md). */
extern PlatList D_802904D0;

/* code_80180A80.c's .bss, in its order: the title camera, the pictures, a
 * picture record, a picture, three actors, the cheat switches, a picture. */
extern Cam D_802978E8;
extern Blk D_80290300;
/* The spawn cursor at 0x8029FA50 is Actor.unk0D8, NOT a bare `ActCol *` global,
 * and func_801B3EF4 is what proves it (the member-vs-scalar oracle this file
 * uses throughout).  0x8029FA50 == &D_8029F978 + 0xD8, one word past unk0D0
 * (= D_8029FA48).  As a bare scalar pointer its load is a fixed scalar, which
 * gcc 2.7 exempts from the varying-struct stores through it, so cse hoists one
 * load and reuses it -- 35/71.  As Actor.unk0D8 the load carries
 * MEM_IN_STRUCT_P, the f32 stores through the cursor conflict with it, and the
 * pointer is reloaded before every dereference exactly as the ROM does -- 71/71.
 * func_801AEB0C's single use does not discriminate, so nothing contradicts it. (code_801AE510.c) */
extern Src *gTexRestart;
extern Src *gTexBubble;
extern Src *gTexShadow;
extern Src *gTexAiWake;
extern Src *gTexBlastRing;
extern Src gFadeTex[1];
extern Src *gTexGlovePrint;
extern Actor D_80297940[3];
/* The cheat switches that are on, bit n for cheat n (code_801BB710.c).
 * UNSIGNED, and the ROM decides it: cheatThrow tests
 * `gCheatsOn & (1 << n)` by building the mask (`sllv` / `and`, 0x801BBA20
 * and 0x801BC078); on an s32 fold rewrites that as `(gCheatsOn >> n) & 1`
 * (`srav` / `andi 1`). The other twelve files test it against constant masks
 * and are byte-identical either way (measured). */
extern u32 gCheatsOn;
extern Src *gTexAiRipple;
/* code_80188F90.c's .bss, in its order: a counter, the light slots, three
 * bytes, a picture, the scene's lights, ribbon scratch, the requests and the
 * level's lights. */
extern s32 D_80297C30;
extern Light D_80297C38[100][2];
extern u8 D_802988B8;
extern u8 D_802988B9;
extern u8 D_802988BA;
extern Src *D_802988BC;
extern Lights D_802988C0;
extern Vec3f D_80298928[14];
extern Req D_802989D0[50];
extern Lights D_802991A0;

/* The wind list (code_8018A9D0.c defines it). */
extern WindList D_80299210;

/* code_8018B310.c's .bss, in its order: the collectibles, two words, the
 * garibs. */
extern CollectList D_80299290;
extern s32 D_80299394[];
/* A BARE SCALAR here, not D_80299394[1], even though the two are adjacent
 * words and levelEndSave needs the aggregate for its own neighbour. Spelling
 * this store as an array element costs gameInitFromSlot 14 words (104/118):
 * expand_expr sets MEM_IN_STRUCT_P on an ARRAY_REF, which defeats the
 * true_dependence exemption and lets sched1 pull the store above the two `lh`
 * loads. Different symbols at different addresses, so this is not a
 * contradiction -- the same per-TU divergence the file already records for
 * D_801FA9A8. (code_8011C7F0.c) */
extern s32 D_80299398;
extern GaribList D_802993A0;

/* The spikes (code_8018E380.c defines it). */
extern SpikeList D_80299488;

/* code_8018E660.c's .bss, in its order: a position, a word, the puzzles and
 * a hundred words. */
extern Vec3f D_802994A0;
extern s32 D_802994AC;
extern PuzzleList D_802994B0;
extern s32 D_80299508[100];

/* code_80191120.c's .bss, in its order: one byte per enemy model, the
 * model of the current enemy, the enemies. */
extern u8 D_802996A8[59];
extern struct ActSkel *D_802996E4;

/* The enemies (Unk300, include/structs.h). THE ARRAY IS HERE, at 0x802996E8: a word in .data points at
 * it (0x801F0194), and ten files index it from this base. The ROM also has
 * the address 0x802993E8, one record lower, at three places in two matched
 * files and in cameoRunInst (still assembly): that is this array indexed
 * [n - 1] with the -1 folded into the symbol (written so, the three places
 * are byte-identical), not an object; 0x802993E8 lies inside the list at
 * 0x802993A0. */
extern Unk300 D_802996E8[];

extern struct ActSkel *D_8029F0F0;

/* The footprints (Ptcl), code_801A6820.c's list. */
extern PtclList D_8029F170;

/* The list of bullets (BulletList, include/structs.h). 0x8029F394 is its
 * count, a member and not a scalar of its own, in two files' code: in
 * code_801A8E30.c (see the type), and in code_8011AB30.c's func_8011AB30,
 * where as a non-struct scalar its load floats above the three stores into
 * cam->unk0B4 and reorg then takes the third into the `beqz` delay slot,
 * where the ROM has a nop. Five files. */
extern BulletList D_8029F210;

/* The ball's hold height, now and where it is heading (code_801AE510.c). */
extern f32 D_8029F430;
extern f32 D_8029F434;
extern s32 *D_8029F438;
extern struct ActSkel *D_8029F43C;
extern Src *D_8029F440[];
extern s32 *D_8029F45C;
extern struct ActSkel *D_8029F460;

/* The object at 0x8029F468; see Unk164 in include/structs.h for its layout
 * and what is and is not shown about its base and extent. */
extern Unk164 D_8029F468;

extern struct ActSkel *D_8029F5CC;
extern s32 *D_8029F5D0;
extern Actor D_8029F5D8[];
extern s32 *D_8029F968;
extern s32 *D_8029F96C;
extern struct ActSkel *D_8029F970;

/* An actor record: the ball, in the same reading. BASE: func_801B3BB8
 * (code_801AE510.c) forms
 * 0x8029F978 as "addiu $s0,$v0,-0xC8" off a register holding 0x8029FA40, so
 * the object starts at or below 0x8029F978 and 0x8029FA40 is its +0xC8. It
 * is not 0x8029F9A0, which that file once took for the base: 0x8029F9A0,
 * 0x8029F9D0 and 0x8029FA48 are one object (func_801B1344 only falls into
 * place with 0x8029FA48 a member of the object its 12-byte copy writes
 * into). 0x8029F978 is also what func_801AE244 compares a pointer against
 * and what func_801B3EF4 passes to func_801B362C. */
extern Actor D_8029F978;

extern s32 *D_8029FA5C;

/* The save slots, 0x1C bytes each, as src/code_8011C7F0.c has them; this
 * file reads the byte at +0x11 of the one in use. (code_801AE510.c) */
extern struct ActSkel *D_8029FA60;

/* The pool of particles func_801B66D4 hands out; the count is declared by
 * code_80179810.c and code_801B4010.c, whose loops stop at 120. Four files. */
extern s32 D_8029FA70;

extern ActBeh D_8029FA80[120];
extern Pcl D_802A2000[120];

/* The screen shake src/code_801B7B40.c runs (its Quake); unk00 is the
 * countdown, nonzero while one is running. (code_80197360.c)
 *
 * The screen-shake state at 0x802AA708 (src/code_801B7B40.c's Quake);
 * unk00 is non-zero while one is running. (code_8019A990.c) */
extern s16 D_802AA700;

extern Quake D_802AA708;

/* The hint panel: D_802AA720, D_802AA828 and D_802AA8A0. */
extern ObjB D_802AA720;

extern s32 D_802AA794;

/* The two pictures of the hint-giver (mrtip.bmp, mrtip2.bmp; loadLevel
 * binds them), which code_801B7B40.c and code_80182090.c set as its sprite's
 * frame. */
extern Src *D_802AA798[2];

extern ListO D_802AA7A0;
extern ObjB D_802AA828;
extern ObjB D_802AA8A0;
extern ListP D_802AA918;
/* Four bytes nothing references, between the ListP and the hint table
 * (code_801B7B40.c defines them as an unknown; see its note). */
extern u8 D_802AA9D4[4];

/* The hint table in use, one of the three by language (func_801B7B40). */
extern TipLine *D_802AA9D8;

extern ListQ D_802AA9E0;
extern ListN D_802AAF60;
extern Weather D_802AAFD8;
extern u8 gCheatCodeGlyphs[];
extern s32 gCheatNoteFrames;
extern u8 gCheatCodeShown[];
extern u8 D_802B0D10;
extern u8 D_B02607C0[];
extern u8 D_B0282600[];
extern u8 D_B0287700[];
extern u8 D_B028C700[];
extern u8 D_B0293680[];
extern u8 D_B02A0200[];
extern u8 D_B02B0440[];
extern u8 D_B02B1B40[];
extern u8 D_B02B92C0[];
extern u8 D_B02C5980[];
extern u8 D_B02CCA00[];
extern u8 D_B02D6980[];
extern u8 D_B02E6540[];
extern u8 D_B02E8BC0[];
extern u8 D_B02EE880[];
extern u8 D_B02F8580[];
extern u8 D_B0304800[];
extern u8 D_B0314A40[];
extern u8 D_B0316400[];
extern u8 D_B0320C80[];
extern u8 D_B0327DC0[];
extern u8 D_B0330840[];
extern u8 D_B0337D80[];
extern u8 D_B033C5C0[];
extern u8 D_B03458C0[];
extern u8 D_B0351400[];
extern u8 D_B035DDC0[];
extern u8 D_B0369000[];
extern u8 D_B036CBC0[];
extern u8 D_B037A100[];
extern u8 D_B037EF00[];
extern u8 D_B038BC40[];
extern u8 D_B0396D80[];
extern u8 D_B039E280[];
extern u8 D_B03AB800[];
extern u8 D_B03B4540[];
extern u8 D_B03BF440[];
extern u8 D_B03CB680[];
extern u8 D_B03CFB40[];
extern u8 D_B03D3D80[];
extern u8 D_B03DB380[];
extern u8 D_B03E15C0[];
extern u8 D_B0402540[];
extern u8 D_B040A540[];
extern u8 D_B0417340[];
extern u8 D_B04239C0[];
extern u8 D_B0430040[];
extern u8 D_B043C6C0[];
extern u8 D_B0448D00[];
extern u8 D_B0455640[];
extern u8 D_B0462040[];
extern u8 D_B0465DC0[];
extern u8 D_B046B180[];
extern u8 D_B047D680[];
extern u8 D_B047DA80[];
extern u8 D_B0485880[];
extern u8 D_B0492500[];
extern u8 D_B04D5890[];
extern u8 D_B04DA9A0[];
extern u8 D_B04E3EE0[];
extern u8 D_B077BBE0[];
extern u8 D_B077DE20[];

#endif /* VARIABLES_H */
