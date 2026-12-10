/*
 * .bss the C does not define yet.
 *
 * .bss is not in the ROM; all the layout has to do is put every variable at
 * its address. Each object's .bss follows the one before it, so where the C
 * of an object does not yet define all of its uninitialised variables (they
 * are still `extern` there), the range they occupy has to be reserved for the
 * next object to land where it did. That is this file: one section per such
 * range, named for its start address, placed by linker_scripts/rom.ld right
 * behind the .bss of the object it belongs to (or follows), and checked after
 * every link by `tools/link_fill.py --check`, like the linker debris.
 *
 * Each variable is defined here by name, so the code's references resolve to
 * the address they always had. When a variable moves into its object's C as
 * a definition, take it out of here: if it was the first of its range, the
 * section is renamed for the next one's address (the check fails until it
 * is); if it was the whole range, the section and its statement in the
 * layout go.
 *
 * Generated once from splat's main_bss*.bss.s fillers, maintained by hand.
 */

.include "macro.inc"

/* 0x801F5680-0x801F6040, behind code_8010C920.c */
.section .bss.801F5680, "wa", @nobits
dlabel gSnDelayCount
    .space 0x10
dlabel D_801F5690
    .space 0x178
dlabel D_801F5808
    .space 0x1A8
dlabel D_801F59B0
    .space 0x2
dlabel D_801F59B2
    .space 0x65E
dlabel D_801F6010
    .space 0x20
dlabel D_801F6030
    .space 0x10

/* 0x801F652C-0x801F65A8, behind code_8010E0D0.c */
.section .bss.801F652C, "wa", @nobits
dlabel D_801F652C
    .space 0x7C

/* 0x801F6866-0x801F69D0, behind code_80110520.c */
.section .bss.801F6866, "wa", @nobits
dlabel D_801F6866
    .space 0x16A

/* 0x801F6C8C-0x801F6C90, behind code_80112830.c */
.section .bss.801F6C8C, "wa", @nobits
dlabel D_801F6C8C
    .space 0x4

/* 0x801F6DB4-0x801F6DC0, behind code_80114740.c */
.section .bss.801F6DB4, "wa", @nobits
dlabel D_801F6DB4
    .space 0xC

/* 0x801F7D2C-0x801F7D34, behind code_80117020.c */
.section .bss.801F7D2C, "wa", @nobits
dlabel D_801F7D2C
    .space 0x8

/* 0x801F7D38-0x801F7D40, behind code_80118B70.c */
.section .bss.801F7D38, "wa", @nobits
dlabel D_801F7D38
    .space 0x8

/* 0x801F7D8C-0x801F7D90, behind code_8011AB30.c */
.section .bss.801F7D8C, "wa", @nobits
dlabel D_801F7D8C
    .space 0x4

/* 0x801F95BC-0x801F95C0, behind code_8011C7F0.c */
.section .bss.801F95BC, "wa", @nobits
dlabel D_801F95BC
    .space 0x4

/* 0x801F968C-0x801F9690, behind code_8012ACC0.c */
.section .bss.801F968C, "wa", @nobits
dlabel D_801F968C
    .space 0x4

/* 0x801FA692-0x801FA6A0, behind code_8012C2B0.c */
.section .bss.801FA692, "wa", @nobits
dlabel D_801FA692
    .space 0xE

/* 0x801FA93C-0x801FA940, behind code_8012C5E0.c */
.section .bss.801FA93C, "wa", @nobits
dlabel D_801FA93C
    .space 0x4

/* 0x801FA988-0x801FA9A8, behind code_801326F0.c */
.section .bss.801FA988, "wa", @nobits
dlabel D_801FA988
    .space 0x20

/* 0x801FA9D8-0x801FA9E0, behind code_80133900.c */
.section .bss.801FA9D8, "wa", @nobits
dlabel D_801FA9D8
    .space 0x8

/* 0x801FB298-0x8028F780, behind code_8014A5C0.c */
.section .bss.801FB298, "wa", @nobits
dlabel D_801FB298
    .space 0x8
dlabel gCrcTable
    .space 0x400
dlabel gIdleThread
    .space 0x5B0
dlabel gPiMgrMesgBuf
    .space 0x30
dlabel gPiMgrMesgQ
    .space 0x4018
dlabel gMainThread
    .space 0x1B0
dlabel D_801FFE48
    .space 0x18
dlabel gSched
    .space 0x308
dlabel D_80200168
    .space 0x378
dlabel gModeFrames
    .space 0x2
dlabel D_802004E2
    .space 0x15
dlabel D_802004F7
    .space 0x401
dlabel gGfxClient
    .space 0x8
dlabel gGfxMesgBuf
    .space 0x20
dlabel gGfxTaskRecords
    .space 0x370
dlabel D_80200C90
    .space 0x370
dlabel D_80201000
    .space 0x4
dlabel D_80201004
    .space 0x4
dlabel gDmaMesgQ
    .space 0x18
dlabel gGfxTaskQ
    .space 0x8
dlabel gGfxYieldBuf
    .space 0xC00
dlabel D_80201C28
    .space 0x18
dlabel D_80201C40
    .space 0x420
dlabel gControllerThread
    .space 0x1B0
dlabel gGameClient
    .space 0x8
dlabel gPadPort
    .space 0x8
dlabel gGameMesgBuf
    .space 0x20
dlabel gDisplayListHead
    .space 0x4
dlabel gGfxTasks
    .space 0x4
dlabel gViewEye
    .space 0x4
dlabel D_8020224C
    .space 0x4
dlabel D_80202250
    .space 0x10
dlabel D_80202260
    .space 0x4
dlabel D_80202264
    .space 0x4
dlabel D_80202268
    .space 0x4
dlabel D_8020226C
    .space 0x4
dlabel gViewport
    .space 0x2
dlabel D_80202272
    .space 0x2
dlabel D_80202274
    .space 0x2
dlabel D_80202276
    .space 0x2
dlabel D_80202278
    .space 0x2
dlabel D_8020227A
    .space 0x2
dlabel D_8020227C
    .space 0x2
dlabel D_8020227E
    .space 0x2
dlabel gGfxFrames
    .space 0x15D9F
dlabel D_8021801F
    .space 0x40004
dlabel D_80258023
    .space 0x96
dlabel D_802580B9
    .space 0x627
dlabel gGfxDoneMsg
    .space 0x8
dlabel gRetraceTicks
    .space 0x4
dlabel D_802586EC
    .space 0x4
dlabel D_802586F0
    .space 0x8
dlabel gViewAt
    .space 0x4
dlabel D_802586FC
    .space 0x4
dlabel D_80258700
    .space 0x7E0
dlabel gGfxMesgQ
    .space 0x18
dlabel D_80258EF8
    .space 0x4008
dlabel gGraphicsThread
    .space 0x1B0
dlabel gUpdatedSinceDraw
    .space 0x8
dlabel gFramebuffers
    .space 0x4
dlabel D_8025D0BC
    .space 0x4
dlabel gGfxFrame
    .space 0x8
dlabel gGfxTaskDlSize
    .space 0x28
dlabel gGfxTaskPtrs
    .space 0x28
dlabel D_8025D118
    .space 0x28
dlabel gGameMesgQ
    .space 0x418
dlabel gDmaIoMesg
    .space 0x20
dlabel gDebugBuf
    .space 0x100
dlabel D_8025D678
    .space 0x4
dlabel D_8025D67C
    .space 0x4
dlabel D_8025D680
    .space 0x10
dlabel gJalloc
    .space 0x1AC8
dlabel D_8025F158
    .space 0x4958
dlabel gDrawScale
    .space 0x4
dlabel D_80263AB4
    .space 0x4
dlabel D_80263AB8
    .space 0x4
dlabel gDrawStatMtx
    .space 0x4
dlabel gVtxBufs
    .space 0x6400
dlabel gMdlScale
    .space 0x4
dlabel D_80269EC4
    .space 0x4
dlabel D_80269EC8
    .space 0x70
dlabel gDrawActor
    .space 0x4
dlabel gVtxHead
    .space 0x4
dlabel gFgObjs
    .space 0x4
dlabel D_80269F44
    .space 0x4
dlabel D_80269F48
    .space 0x4
dlabel D_80269F4C
    .space 0x4
dlabel D_80269F50
    .space 0x8
dlabel D_80269F58
    .space 0x4
dlabel D_80269F5C
    .space 0xC
dlabel D_80269F68
    .space 0x18
dlabel D_80269F80
    .space 0x4
dlabel D_80269F84
    .space 0x4
dlabel D_80269F88
    .space 0xCC
dlabel D_8026A054
    .space 0x4
dlabel gPlaneActorList
    .space 0x8
dlabel D_8026A060
    .space 0x4
dlabel D_8026A064
    .space 0xD8
dlabel D_8026A13C
    .space 0x4
dlabel D_8026A140
    .space 0x4
dlabel gDrawUseStatMtx
    .space 0x4
dlabel gActors
    .space 0x4
dlabel D_8026A14C
    .space 0xE0
dlabel D_8026A22C
    .space 0x4
dlabel D_8026A230
    .space 0x3C00
dlabel D_8026DE30
    .space 0x168C0
dlabel gFontHelpPic
    .space 0x4
dlabel gTextFont
    .space 0x4
dlabel D_802846F8
    .space 0x100
dlabel gTextLastEntry
    .space 0x8
dlabel gTextQueue
    .space 0x4
dlabel gTextQueueTail
    .space 0x60
dlabel gTextQueueCount
    .space 0xC
dlabel gMtxStack
    .space 0x14
dlabel D_80284884
    .space 0x14
dlabel D_80284898
    .space 0x14
dlabel D_802848AC
    .space 0x4C4
dlabel D_80284D70
    .space 0x4
dlabel D_80284D74
    .space 0x40
dlabel gAtanScale
    .space 0x2
dlabel gAtanMax
    .space 0xA
dlabel gHudMeters
    .space 0x4
dlabel D_80284DC4
    .space 0x4
dlabel D_80284DC8
    .space 0x4
dlabel D_80284DCC
    .space 0x8
dlabel D_80284DD4
    .space 0xF
dlabel D_80284DE3
    .space 0x9
dlabel D_80284DEC
    .space 0x4
dlabel D_80284DF0
    .space 0x18
dlabel D_80284E08
    .space 0x8
dlabel D_80284E10
    .space 0x3
dlabel D_80284E13
    .space 0x9
dlabel D_80284E1C
    .space 0x7C
dlabel D_80284E98
    .space 0xC0
dlabel D_80284F58
    .space 0x42C0
dlabel D_80289218
    .space 0xC0
dlabel gSprs
    .space 0x4
dlabel D_802892DC
    .space 0x1D
dlabel D_802892F9
    .space 0x17
dlabel D_80289310
    .space 0x4
dlabel D_80289314
    .space 0x4
dlabel D_80289318
    .space 0x8
dlabel D_80289320
    .space 0xC
dlabel D_8028932C
    .space 0xC
dlabel D_80289338
    .space 0x4
dlabel D_8028933C
    .space 0x7
dlabel D_80289343
    .space 0x4D
dlabel D_80289390
    .space 0x4
dlabel gDebrisLivesPic
    .space 0x4
dlabel D_80289398
    .space 0xC0
dlabel D_80289458
    .space 0x42C0
dlabel D_8028D718
    .space 0xC0
dlabel gDebrisRainPic
    .space 0x8
dlabel D_8028D7E0
    .space 0x1
dlabel D_8028D7E1
    .space 0x1
dlabel D_8028D7E2
    .space 0x2
dlabel D_8028D7E4
    .space 0x4
dlabel gFadePlane
    .space 0x26
dlabel D_8028D80E
    .space 0x56
dlabel D_8028D864
    .space 0x4
dlabel D_8028D868
    .space 0x3C
dlabel D_8028D8A4
    .space 0x4
dlabel D_8028D8A8
    .space 0x4
dlabel D_8028D8AC
    .space 0x4
dlabel D_8028D8B0
    .space 0x1C
dlabel gDebrisSparkPic
    .space 0x4
dlabel gDebrisSnowPic
    .space 0x4
dlabel gDebrisYesPic
    .space 0x4
dlabel gFadeStar
    .space 0x26
dlabel D_8028D8FE
    .space 0xE
dlabel D_8028D90C
    .space 0x4
dlabel D_8028D910
    .space 0x4
dlabel D_8028D914
    .space 0x3C
dlabel D_8028D950
    .space 0x4
dlabel D_8028D954
    .space 0x4
dlabel D_8028D958
    .space 0x1C
dlabel D_8028D974
    .space 0x20
dlabel D_8028D994
    .space 0x4
dlabel D_8028D998
    .space 0x4
dlabel D_8028D99C
    .space 0x4
dlabel D_8028D9A0
    .space 0x20
dlabel gScreenSprs
    .space 0x4
dlabel D_8028D9C4
    .space 0x70
dlabel D_8028DA34
    .space 0x4
dlabel D_8028DA38
    .space 0x8
dlabel D_8028DA40
    .space 0xC
dlabel D_8028DA4C
    .space 0x10
dlabel D_8028DA5C
    .space 0x4
dlabel D_8028DA60
    .space 0x1
dlabel D_8028DA61
    .space 0x1
dlabel D_8028DA62
    .space 0x1
dlabel D_8028DA63
    .space 0x71
dlabel D_8028DAD4
    .space 0x1
dlabel D_8028DAD5
    .space 0x1
dlabel D_8028DAD6
    .space 0x72
dlabel D_8028DB48
    .space 0x1
dlabel D_8028DB49
    .space 0x1
dlabel D_8028DB4A
    .space 0x72
dlabel D_8028DBBC
    .space 0x1
dlabel D_8028DBBD
    .space 0x1
dlabel D_8028DBBE
    .space 0x72
dlabel D_8028DC30
    .space 0x1
dlabel D_8028DC31
    .space 0x1
dlabel D_8028DC32
    .space 0x56
dlabel D_8028DC88
    .space 0x4
dlabel D_8028DC8C
    .space 0x4
dlabel D_8028DC90
    .space 0x4
dlabel D_8028DC94
    .space 0x4
dlabel D_8028DC98
    .space 0x4
dlabel D_8028DC9C
    .space 0x4
dlabel D_8028DCA0
    .space 0x4
dlabel D_8028DCA4
    .space 0x4
dlabel D_8028DCA8
    .space 0x4
dlabel D_8028DCAC
    .space 0x4
dlabel D_8028DCB0
    .space 0x4
dlabel D_8028DCB4
    .space 0x4
dlabel D_8028DCB8
    .space 0x4
dlabel D_8028DCBC
    .space 0x4
dlabel D_8028DCC0
    .space 0x4
dlabel D_8028DCC4
    .space 0x4
dlabel D_8028DCC8
    .space 0x8
dlabel gDebris
    .space 0x28
dlabel D_8028DCF8
    .space 0x60
dlabel D_8028DD58
    .space 0x2
dlabel D_8028DD5A
    .space 0x14A2
dlabel D_8028F1FC
    .space 0x154
dlabel gBackdrops
    .space 0x4
dlabel D_8028F354
    .space 0x6C
dlabel D_8028F3C0
    .space 0x8
dlabel gDebrisNoPic
    .space 0x8
dlabel D_8028F3D0
    .space 0xC
dlabel D_8028F3DC
    .space 0x17
dlabel D_8028F3F3
    .space 0x1AD
dlabel D_8028F5A0
    .space 0x78
dlabel D_8028F618
    .space 0xF0
dlabel D_8028F708
    .space 0xC
dlabel D_8028F714
    .space 0x4
dlabel D_8028F718
    .space 0x8
dlabel D_8028F720
    .space 0x4
dlabel D_8028F724
    .space 0x7
dlabel D_8028F72B
    .space 0x55

/* 0x8028F818-0x8028F828, behind code_8014F400.c */
.section .bss.8028F818, "wa", @nobits
dlabel D_8028F818
    .space 0x10

/* 0x8028F878-0x8028F880, behind code_80150110.c */
.section .bss.8028F878, "wa", @nobits
dlabel D_8028F878
    .space 0x8

/* 0x8028F8D4-0x8028F8E0, behind code_8015C350.c */
.section .bss.8028F8D4, "wa", @nobits
dlabel D_8028F8D4
    .space 0xC

/* 0x8028FB9C-0x8028FBA0, behind code_80162BE0.c */
.section .bss.8028FB9C, "wa", @nobits
dlabel D_8028FB9C
    .space 0x4

/* 0x802903BC-0x802903C0, behind code_80165340.c */
.section .bss.802903BC, "wa", @nobits
dlabel D_802903BC
    .space 0x4

/* 0x8029042C-0x80290430, behind code_801779C0.c */
.section .bss.8029042C, "wa", @nobits
dlabel D_8029042C
    .space 0x4

/* 0x80290654-0x80292C10, behind code_80179810.c */
.section .bss.80290654, "wa", @nobits
dlabel D_80290654
    .space 0x25BC

/* 0x80296C30-0x80296C60, behind code_8017F25C.c */
.section .bss.80296C30, "wa", @nobits
dlabel gFrameStartCount
    .space 0x30

/* 0x802978E0-0x802978E8, behind code_801802E0.c */
.section .bss.802978E0, "wa", @nobits
dlabel D_802978E0
    .space 0x8

/* 0x80297BF4-0x80297C00, behind code_80180A80.c */
.section .bss.80297BF4, "wa", @nobits
dlabel D_80297BF4
    .space 0xC

/* 0x80297C24-0x80297C30, behind code_80182090.c */
.section .bss.80297C24, "wa", @nobits
dlabel D_80297C24
    .space 0xC

/* 0x80299208-0x80299210, behind code_80188F90.c */
.section .bss.80299208, "wa", @nobits
dlabel D_80299208
    .space 0x8

/* 0x80299250-0x80299290, behind code_8018A9D0.c */
.section .bss.80299250, "wa", @nobits
dlabel gWaters
    .space 0x4
dlabel D_80299254
    .space 0x38
dlabel D_8029928C
    .space 0x4

/* 0x8029947C-0x80299488, behind code_8018B310.c */
.section .bss.8029947C, "wa", @nobits
dlabel D_8029947C
    .space 0xC

/* 0x80299498-0x802994A0, behind code_8018E380.c */
.section .bss.80299498, "wa", @nobits
dlabel D_80299498
    .space 0x8

/* 0x80299698-0x802996A8, behind code_8018E660.c */
.section .bss.80299698, "wa", @nobits
dlabel D_80299698
    .space 0x10

/* 0x8029F0E8-0x8029F100, behind code_80191120.c */
.section .bss.8029F0E8, "wa", @nobits
dlabel D_8029F0E8
    .space 0x8
dlabel D_8029F0F0
    .space 0x10

/* 0x8029F104-0x8029F110, behind code_80197360.c */
.section .bss.8029F104, "wa", @nobits
dlabel D_8029F104
    .space 0xC

/* 0x8029F164-0x8029F170, behind code_8019A990.c */
.section .bss.8029F164, "wa", @nobits
dlabel D_8029F164
    .space 0xC

/* 0x8029F204-0x8029F210, behind code_801A6820.c */
.section .bss.8029F204, "wa", @nobits
dlabel D_8029F204
    .space 0xC

/* 0x8029F398-0x8029F430, behind code_801A8E30.c */
.section .bss.8029F398, "wa", @nobits
dlabel D_8029F398
    .space 0x4
dlabel D_8029F39C
    .space 0x4
dlabel D_8029F3A0
    .space 0x4
dlabel D_8029F3A4
    .space 0x4
dlabel D_8029F3A8
    .space 0x4
dlabel D_8029F3AC
    .space 0x7C
dlabel D_8029F428
    .space 0x8

/* 0x8029FA64-0x8029FA70, behind code_801AE510.c */
.section .bss.8029FA64, "wa", @nobits
dlabel D_8029FA64
    .space 0xC

/* 0x8029FA74-0x8029FA80, behind code_801B4010.c */
.section .bss.8029FA74, "wa", @nobits
dlabel D_8029FA74
    .space 0xC

/* 0x802AAFEC-0x802AAFF0, behind code_801B7B40.c */
.section .bss.802AAFEC, "wa", @nobits
dlabel D_802AAFEC
    .space 0x4

/* 0x802AB009-0x802AB010, behind code_801BB710.c */
.section .bss.802AB009, "wa", @nobits
dlabel D_802AB009
    .space 0x7

/* 0x802AD3A4-0x802AD3B0, behind libultra/os/sendmesg.c */
.section .bss.802AD3A4, "wa", @nobits
dlabel D_802AD3A4
    .space 0xC

/* 0x802AD5D8-0x802AD5E0, behind libultra/os/thread.c */
.section .bss.802AD5D8, "wa", @nobits
dlabel D_802AD5D8
    .space 0x8

/* 0x802AE8B8-0x802AE8C0, behind libultra/io/siacs.c */
.section .bss.802AE8B8, "wa", @nobits
dlabel D_802AE8B8
    .space 0x8

/* 0x802AE941-0x802AE950, behind libultra/io/conteepwrite.c */
.section .bss.802AE941, "wa", @nobits
dlabel D_802AE941
    .space 0xF

/* 0x802AFBD4-0x802AFBE0, behind libultra/io/cartrominit.c */
.section .bss.802AFBD4, "wa", @nobits
dlabel D_802AFBD4
    .space 0xC

/* 0x802AFC58-0x802AFC60, behind libultra/io/leodiskinit.c */
.section .bss.802AFC58, "wa", @nobits
dlabel D_802AFC58
    .space 0x8

/* 0x802B0CD4-0x802B0CE0, behind libultra/io/epirawwrite.c */
.section .bss.802B0CD4, "wa", @nobits
dlabel D_802B0CD4
    .space 0xC

/* 0x802B0D08-0x802B0D10, behind libgcc/umoddi3.c */
.section .bss.802B0D08, "wa", @nobits
dlabel D_802B0D08
    .space 0x8
