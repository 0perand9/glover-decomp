#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "puzzle.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "spike.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

/* The level script's opcodes: a 16-bit opcode, then its operands, read with
 * landRead until LAND_OP_END. Names are the script's own keywords where its
 * warnings give one (AND, OR, NUMTIMES, ANY, POINTS, PARENTTAG, TELEPORT,
 * ORBITPAUSE, ORBITFLIP, SPINPAUSE, SPINFLIP, LOOKATHAND, LOOKATBALL,
 * LOOKATPOINT, GOFORWARDS), otherwise what the handler builds or sets.
 * 0x80, 0x81 (two spin set-ups with limits), 0xB3, 0xB4 and 0xBA stay
 * numbers. A platform opcode works on the current platform, the last made
 * by LAND_OP_PLATFORM or LAND_OP_NULL_PLATFORM. */
/* A CONDITION's script type is its kind (enum CondKind) plus LAND_COND_BASE,
 * an ACTION's its kind (enum ActionKind) plus LAND_ACTION_BASE. */
#define LAND_COND_BASE   9
#define LAND_ACTION_BASE 0x2D

enum LandOp {
    /* landOpScenery */
    LAND_OP_PLAYER_START     = 0x01,
    LAND_OP_BALL_START       = 0x02,
    LAND_OP_CAMERA_START     = 0x03,
    /* landOpPuzzle */
    LAND_OP_PUZZLE           = 0x04,
    LAND_OP_AND              = 0x05,
    LAND_OP_OR               = 0x06,
    LAND_OP_NUMTIMES         = 0x07,
    LAND_OP_ANY              = 0x08,
    /* landOpPlatMvSpn: the PlatMvSpn couplings */
    LAND_OP_MVSPN_TURN_VEL   = 0x58,
    LAND_OP_MVSPN_MOVE_SPIN  = 0x59,
    LAND_OP_MVSPN_TURN_SPIN  = 0x5A,
    LAND_OP_PUSH             = 0x5B, /* "Plat_Push" */
    LAND_OP_ADVANCE          = 0x5C, /* run the last platform or vent n frames ahead */
    LAND_OP_NULL_PLATFORM    = 0x5D, /* a "Platform" with no model */
    LAND_OP_LOOKATPOINT      = 0x5E,
    LAND_OP_GOFORWARDS       = 0x5F,
    LAND_OP_LOOKATHAND       = 0x60,
    LAND_OP_LOOKATBALL       = 0x61,
    LAND_OP_PLATFORM         = 0x62, /* a "Platform" with a model */
    LAND_OP_REST             = 0x63, /* "Plat_Rest" */
    LAND_OP_INTANGIBLE       = 0x64,
    LAND_OP_DEST             = 0x65, /* "Plat_Dest" */
    LAND_OP_PATH_REVERSES    = 0x66,
    LAND_OP_CRUMB            = 0x67, /* "Plat_Crumb" */
    LAND_OP_CARRY            = 0x68, /* Plat.unk5C, PLAT_FLAG_CARRIES */
    LAND_OP_CATAPULT         = 0x69, /* "Plat_Cat" */
    LAND_OP_SURFACE          = 0x6A, /* every collision plane's surface kind */
    LAND_OP_POINT            = 0x6B, /* a "Path_Point" (POINTS) */
    LAND_OP_MAX_SPEED        = 0x6C,
    LAND_OP_PATH_ACCEL       = 0x6D,
    LAND_OP_BOUNCE           = 0x6E, /* Plat.unk74 (bounce axes) and unk70 (bounce factor) */
    LAND_OP_ID               = 0x6F,
    LAND_OP_SPRING           = 0x70, /* a spin with a spring back to rest, and a "Blur" */
    LAND_OP_PARENTTAG        = 0x71,
    LAND_OP_CONF             = 0x72, /* "Plat_Conf" */
    LAND_OP_MVSPN_STAND_VEL  = 0x73,
    LAND_OP_MVSPN_VEL_BIAS   = 0x74,
    LAND_OP_ORBIT            = 0x75, /* "Plat_Orbit" */
    LAND_OP_ORBITPAUSE       = 0x76,
    LAND_OP_ORBITFLIP        = 0x77,
    LAND_OP_SPIN_SNAPS       = 0x78,
    LAND_OP_SCALE            = 0x79,
    LAND_OP_STR              = 0x7A, /* "Plat_Str" */
    LAND_OP_SPIN_WITH_PARENT = 0x7B,
    LAND_OP_SPINPAUSE        = 0x7C,
    LAND_OP_SPINFLIP         = 0x7D,
    LAND_OP_SPIN_LIMIT       = 0x7E,
    LAND_OP_SPIN             = 0x7F, /* "Plat_Spin": an axis, an angle and a speed */
    LAND_OP_SPIKE            = 0x82, /* "spike" */
    LAND_OP_NME              = 0x83, /* an enemy (nmeCreate) */
    LAND_OP_NME_START        = 0x84,
    LAND_OP_GARIB_GROUP      = 0x85, /* "GaribGp%d" */
    LAND_OP_GARIB            = 0x86, /* "Garib" */
    LAND_OP_PICKUP           = 0x87, /* a "Collect" (collectNew) */
    LAND_OP_TELEPORT         = 0x89, /* "Plat_Tele" */
    LAND_OP_FAN              = 0x8A, /* "Plat_Fan" */
    LAND_OP_MAGNET           = 0x8B, /* "Plat_Magnet" */
    LAND_OP_WIND             = 0x8C, /* "Wind" */
    LAND_OP_ROPE             = 0x8D, /* a row of "Rope_Plat" */
    LAND_OP_HARMFUL          = 0x8E,
    LAND_OP_ORBIT_RING       = 0x8F, /* a ring of "Orbit_Plat" */
    LAND_OP_SINE_ROW         = 0x90, /* a row of "Sine_Plat" */
    LAND_OP_BKG_ACTOR        = 0x91, /* "Bkg_Actor" */
    LAND_OP_LAND_ACTOR       = 0x92, /* "Land_Actor" */
    LAND_OP_ACTOR_ORIENT     = 0x93,
    LAND_OP_ACTOR_SCALE      = 0x94,
    LAND_OP_CONDITION        = 0x95, /* "Condition" (CONDITION) */
    LAND_OP_ACTION           = 0x96, /* "Action" (ACTION) */
    LAND_OP_LIGHT            = 0x97, /* "Light" */
    LAND_OP_AMBIENT_LIGHT    = 0x98,
    LAND_OP_BACKDROP         = 0x99, /* "Backdrop" */
    LAND_OP_NME_NORMAL       = 0x9A, /* nmeAddNormal */
    LAND_OP_NME_CONDITIONAL  = 0x9B, /* nmeAddConditional */
    LAND_OP_NME_ATTACK       = 0x9C, /* nmeAddAttack */
    LAND_OP_FALLS            = 0x9D, /* actor flag 1: platMove drops it under gravity */
    LAND_OP_CARRY_PULL       = 0x9E, /* Plat.unk5C and unk68 (the pull) */
    LAND_OP_SELF_RIGHTING    = 0x9F,
    LAND_OP_WATER            = 0xA0, /* "Water" and its "Wtr_Actor" */
    LAND_OP_NME_BOUNDS       = 0xA1,
    LAND_OP_VENT             = 0xA2, /* "Vent" */
    LAND_OP_VENT_SPAN        = 0xA3,
    LAND_OP_FLOATS           = 0xA4, /* actor flag 0x200000: platWaterUpdate */
    LAND_OP_FOG              = 0xA5,
    LAND_OP_POSITION         = 0xA6,
    LAND_OP_START_STOP       = 0xA7,
    LAND_OP_EXIT             = 0xA8, /* Plat.unk18, the exit kind */
    LAND_OP_GRAVITY          = 0xA9,
    LAND_OP_CAMEO            = 0xAA, /* "Cameo" */
    LAND_OP_CAMEO_INST       = 0xAB, /* "CameoInst" */
    LAND_OP_BUZZER           = 0xB5, /* "Buzzer" */
    LAND_OP_BUZZER_SPAN      = 0xB6,
    LAND_OP_PLANE_LIFT       = 0xB7, /* the height platSetupPlanes lifts the planes by */
    LAND_OP_NOT_STATIC       = 0xB8,
    LAND_OP_CAMERA_PASSES    = 0xB9, /* actor flag 0x20000000: the camera is not collided with it */
    LAND_OP_TIP              = 0xBB, /* "tip" */
    LAND_OP_BKG_ACTOR_ANIM   = 0xBC, /* an animated "Bkg_Actor" */
    LAND_OP_AMBSND           = 0xBD,
    LAND_OP_AMBSND_AT        = 0xBE,
    LAND_OP_CAM_SPHERE       = 0xBF, /* "CamColSph" */
    LAND_OP_ANIM             = 0xC0, /* "PlatAnim" */
    LAND_OP_SOUND            = 0xC1,
    LAND_OP_POINT_SOUND      = 0xC2,
    LAND_OP_SPIN_SOUND       = 0xC3,
    LAND_OP_ORBIT_SOUND      = 0xC4,
    LAND_OP_SPIN_STOP_SOUND  = 0xC5,
    LAND_OP_ORBIT_STOP_SOUND = 0xC6,
    LAND_OP_CRUMB_SOUND      = 0xC7,
    LAND_OP_DEST_SOUND       = 0xC8,
    LAND_OP_END              = 0x7D00
};

/* The model an actor draws (Actor.unkC8, `struct ActSkel` in
 * include/actor.h) and the mesh node at +0xC of it, as far as this file
 * reads them. They were here under seven names, one or two per function
 * (PathNode, Geom, MdlNode for the node; ActSkel, ActSkel, ActSkel,
 * ActSkel for the model); the members are the union, at the offsets those
 * had. */

typedef struct ObjPlane { Vec3f n; f32 d; u8 pad10[0x64]; u8 surf; u8 pad75[3]; } PolyInfo;


/* The motion-blur trail landOpPlatSpin hangs off a platform. Only the two
 * fields it touches are named; the rest is the 0x580 bytes the allocation
 * asks for. */

/* Tele points back at a Plat, so it is defined after Plat; Plat only needs
 * the incomplete tag for its 0x4C pointer. */
struct PlatTele;


/* "Plat_Tele" (0x18 bytes), landOpPlatAttach op 0x89. */

/* "Buzzer" (0x80 bytes) held in gLandBuzzer, landOpPlatAttach ops 0xB5/0xB6.
 * Same shape family as Vent (gLandVent) but a different, larger record, so
 * it gets its own type rather than reusing Vent's offsets. */
typedef struct Buzzer {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ Vec3f unk14;
    /* 0x20 */ Plat *unk20;
    /* 0x24 */ Plat *unk24;
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u16   unk2A;
    /* 0x2C */ u8    unk2C;
    /* 0x2D */ u8    unk2D;
    /* 0x2E */ u8    unk2E;
    /* 0x2F */ u8    unk2F;
    /* 0x30 */ u8    unk30;
    /* 0x31 */ u8    unk31;
    /* 0x32 */ s16   unk32;
    /* 0x34 */ s16   unk34[6];
    /* 0x40 */ s16   unk40[6];
    /* 0x4C */ s16   unk4C;
    /* 0x4E */ u8    pad4E[2];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ f32   unk54;
    /* 0x58 */ u8    unk58[0x1C];
    /* 0x74 */ Vec3f unk74;
} Buzzer;

extern void cameoLink(Seq *c);

extern f32 func_801C4040(f32 a);
extern f32 func_801C6000(f32 a);


extern void ventUpdate(void *arg0);
typedef struct Vent {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ u16   unk10[6];
    /* 0x1C */ s16   unk1C[6];
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u8    pad2A[0x2];
    /* 0x2C */ Vec3f unk2C;
    /* 0x38 */ Vec3f unk38;
    /* 0x44 */ Plat *unk44;
    /* 0x48 */ u8    unk48[0x1C];
    /* 0x64 */ Vec3f unk64;
} Vent;

/* gLandRestCount: the level-parse platform counter, a plain s16 scalar.
 * WHY scalar (it was u8[] with a "*(s16 *)" cast): landOpPlatAttach op 0x63
 * pre-increments it, and the ROM (0x80186F0C..) does
 *     lhu v0,%lo(D)(v0) ; addiu v0,1 ; lui at ; sh v0,%lo(D)(at)
 * -- two independent %hi/%lo address formations. "++*(s16 *)gLandRestCount"
 * makes cc1 save the cast pointer once (addiu v0,v0,%lo(D)) and go through
 * it, which is a different instruction sequence (measured: mismatch from
 * 0x80186F0C). Only an lvalue that IS the variable gives the ROM shape.
 * The other two users keep their exact codegen:
 *  - landLoad's "*(s16 *)gLandRestCount = 0" becomes "gLandRestCount = 0":
 *    a constant-address s16 store either way (one sh).
 *  - landOpPlatProps's byte address "&gLandRestCount[8]" becomes
 *    "(u8 *)&gLandRestCount + 8": the same symbol+8 address constant (it is the
 *    model-name buffer the TU also knows as gLandModelName).
 * Whole object re-measured: every byte outside landOpPlatAttach identical. */
/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80297C00,
 * 0x80297C24), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; the header declares none of them): the puzzle,
 * action and condition being built and the garib group, two counters, the
 * model-name buffer the level script reads eight bytes into (on 8: the
 * word at 0x80297C14 is the ladder's pad), two more counters. Every word is
 * this object's alone (notes/DATA_HIGH_EXTENTS.md). */
static Puzzle *gLandPuzzle;
static Action *gLandAction;
static Condition *gLandCondition;
static GaribGp *gLandGaribGp;
static s16 gLandRestCount;
static s16 gLandRowId;
/* Not static although only this file uses it: a static's alignment would put
 * it at 0x80297C14, the ROM has it on 8 (notes/BSS_ALIGNMENT.md; measured). */
u8 gLandModelName[8];
static s16 gCamColSphCount;
static s16 gLandChainCount;
extern s16 gLandLastOp;

extern s32 sprintf(void *buf, void *fmt, ...);
extern void *memcpy(void *dst, void *src, s32 n);
extern f32   atan2Table(f32 y, f32 x);
extern f32   sqrtf(f32);
extern void  blurAdd(Blur *blur);
extern void blurStart(Blur *blur, Vec3f *arg1, Vec3f *arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
static s32 landOpCameo(s16 arg0, u8 **pp);
static s32 landOpPlatMvSpn(s16 arg0, u8 **arg1, Plat *arg2);
static s32 landOpPlatOrbit(s16 arg0, u8 **arg1, Plat *arg2);
static s32 landOpPlatSpin(s16 arg0, u8 **arg1, Plat *arg2);
static s32 landOpPlatPath(s16 arg0, u8 **argPtr, Plat *actor);
static s32 landOpPlatProps(s16 arg0, u8 **arg1, Plat *arg2);
static void actorSetSurface(Actor *actor, u8 arg1);

typedef struct Unk12 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8  pad04[0x8];
} Unk12;

/* The rope records (Chain, include/platform.h; platform.c defines the
 * table): landLoad clears ten of them; landOpPlatRow fills one per rope
 * and counts them in gLandChainCount. */

extern s32    gNmeGaribGroup;
extern Unk12  gNmeTypes[];

extern void  pclInit(void);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32   strlen(u8 *s);
extern void  ventAdd(Vent *vent);
extern s32   crcString(char *name);
extern f32   polysFromMesh(MdlMesh *arg0, Vec3f *arg1, PolyInfo *arg2, Vec3f *arg3, Quat *arg4, s32 arg5);
extern f32 findFloor(void *arg0, void *arg1, void *arg2, void *arg3);

static s32 landOpScenery(s16 arg0, u8 **pp);
static s32 landOpPuzzle(s16 arg0, u8 **pp);
static s32 landOpGarib(s16 arg0, u8 **pp);
static s32 landOpPlatAttach(s16 arg0, u8 **pp, Plat *plat);
static s32 landOpPlatRow(s16 arg0, u8 **pp);

/* Globals and callees only landOpPlatAttach (so far) uses from this file. */
extern u8      D_801EAA55[];
extern void    buzzerAdd(Buzzer *arg0);
/*
 * The current Plat_Rest platform, 0x802900E0, is gPlayer.unk508 (Player,
 * include/player.h); this file declared it as a one-field struct `CurPlat` of its
 * own. What follows is the measurement that it MUST be MEM_IN_STRUCT_P: a member of an
 * aggregate (or, equivalently for codegen, an array element -- Plat *D_802900E0[]
 * with [0] also scores 1033/1033, file v_array.c).
 *
 * WHY THIS IS THE CORRECT SHAPE, not an aliasing trick -- three ROM sites in three
 * TUs, each discriminating, each reproduced with cc1-sn0001 -O2 -G0 on a minimal
 * probe of the ROM block (probes: ws/probe_8012643C.c, ws/probe_8017E49C.c):
 *
 *                                          plain   volatile  struct  array
 *   landOpPlatAttach (this; landload.c)      X        X        OK      OK
 *     ROM: sw s1,D ; lw v0,0x54(s1) ; sw zero,4(v0) ; lb ...
 *     plain/volatile: the store has no dependents (true_dependence clause 2
 *     exempts plain-fixed store vs mem/s-varying load) so it sinks below the lw/lb.
 *   pauseMenuUpdate @0x80127818 (game.c)  X        OK       OK      OK
 *     ROM: lw a2,gPauseCheckpointPlat ; sw a2,D ; lw v0,D ; lw v1,0x54(v0) ; li 0x41 ; sh 2(v1)
 *     i.e. "D = E; D->unk54->unk02 = 0x41;" with D RE-LOADED right after the store.
 *     plain: cse forwards the stored register (no reload) and the store sinks
 *     to the bottom of the block. Only volatile or /s gives store+reload.
 *   platRestSequence @0x8017E730 (platform.c)  X        X        OK      OK
 *     ROM: lw D ; D_8029030C = D->unkB4 (3 lw/3 sw) ; sh zero,2(s3) ;
 *          lw D ; lw 0x54 ; lwc1 0x1C   -- the 2nd load of D stays AFTER the stores.
 *     plain AND volatile: the 2nd "lw D" is independent of the struct stores
 *     (same clause-1 exemption) and is hoisted to the top of the block
 *     ("lw D; lw R; lw D; ..."). Only /s keeps it after the stores.
 *
 * So the ONLY declaration consistent with all three ROM sites is a MEM_IN_STRUCT_P
 * one; plain scalar fails all three and volatile fails two.  The README's
 * counter-arguments do not survive:
 *   - "nothing reaches 0x802900xx through a base register": at -G0 gcc NEVER uses a
 *     base register for a fixed-offset member of a global struct; it emits
 *     %hi/%lo(sym+off), which splat labels as D_802900E4 etc.  Absence of base-reg
 *     access is therefore what an aggregate predicts, not evidence against it.
 *   - "D_802900E4 is a float with its address taken / E8 is an int with its address
 *     taken": heterogeneous members whose addresses are taken individually are normal
 *     for a struct (&g.field). It only rules out a Plat* ARRAY spanning E0..EC.
 *   - "D_802900F0 is a matched plain scalar": a one-field struct (or a struct ending
 *     before 0xF0) does not touch F0.
 * The object's extent was not determined from this file (the only matched neighbour
 * access, "D_802900E8 = 0;" in gloverAddEffectTime, sits alone in its block after a call and
 * cannot discriminate); it is Player's, derived in src/game/player.c, and 0x802900E8
 * and 0x802900F0 are its unk510 and unk518.
 */

/* This object owns ROM 0x9BA0..0xA4F0 of .rodata (rcsid run 35), so every byte
 * of that run has to be emitted from this file in ascending rodata address
 * order. The run opens with the unreferenced "$Revision:" rcsid pair every
 * source file in this ROM emits, written as the two `#ident` lines it came
 * from: cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFCC0,
 * 0x801EFD44), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of the definitions from here to the end of
 * gPowerUpModels is the layout. Every one is zero but gSavedBallLevel.
 *
 * The level script's player start (op 1, landRead reads twelve bytes
 * into it), the ball's position as placed, and the player's checkpoint
 * position (include/landload.h declares the last two). */
static Vec3f gPlayerStart = { 0.0f, 0.0f, 0.0f };
Vec3f gBallStart = { 0.0f, 0.0f, 0.0f };
Vec3f gSavedBallPos = { 0.0f, 0.0f, 0.0f };
/* UNKNOWN. A zero word nothing in the ROM references; defined as bytes
 * because gLandVent's address depends on them, the type is not known. */
static u8 D_801EFCE4[4] = { 0, 0, 0, 0 };
/* The level's "Vent", "Cameo" and the actor the level's mesh came from. */
static Vent *gLandVent = NULL;
static Seq *gLandCameo = NULL;
static Actor *gLandActor = NULL;
/* Copied from the level script by op 0xB7 (four bytes). */
static f32 gLandPlatLift = 0.0f;
/* The checkpoint state: whether the ball is placed, how it was placed and
 * the level the checkpoint was taken in (-1: none). include/landload.h
 * declares the three. */
s32 D_801EFCF8 = 0;
s32 D_801EFCFC = 0;
s32 gSavedBallLevel = -1;
/* The level's "Buzzer" (landOpPlatAttach's ops 0xB5/0xB6). */
static Buzzer *gLandBuzzer = NULL;
/* The power-up model names, indexed by the pickup's kind (collect.c's
 * powerUpLoadModel and collectNew read it). It is this file's initialised
 * data, the fifteen words at 0x801EFD08 (this object's .data subsegment in
 * glover.yaml), and the ROM says so twice: the fourteen distinct strings sit
 * directly behind this file's rcsid pair, ahead of the first function's
 * literals, which is where cc1 writes the strings of a file-scope
 * initialiser; and they sit in REVERSE table order with the two empty names
 * sharing one copy ("vanish.ndo" first at 0x80108BC4, "rblades.ndo" last at
 * 0x80108C60), which is the order cc1 gives the strings of one initialiser
 * (measured: a five-entry table gave $LC3, $LC2, $LC1, $LC0). Until this was
 * done the pair and the names were one GLOBAL_ASM pragma, D_80108BA0, and the
 * table was bytes in the main_data_r18 blob. */
u8 *gPowerUpModels[15] = {
    "rblades.ndo", "death.ndo", "frogspell.ndo",
    "sticky.ndo", "hercules.ndo", "fast.ndo",
    "blades.ndo", "bowling.ndo", "power.ndo",
    "bearing.ndo", "beach.ndo", "",
    "", "boomer.ndo", "vanish.ndo"
};

void landLoad(s32 arg0) {
    s16 sp18[2];
    u8 *p;
    s32 sp24;
    s16 sp28;
    f32 sp2C;
    f32 sp30;
    f32 sp34;
    f32 sp38;
    PolyInfo *sp3C;
    Plat *plat;
    GaribGp *g;
    GaribGp *nextG;
    Actor *actor;
    Actor *nextActor;
    Collect *sh;
    Tip *dc;
    Garib *n;
    s32 i;
    s16 op;
    f32 maxDist;
    s32 numPolys;

    gLandRowId = 10000;
    gLandChainCount = 0;
    /* gLandRestCount is the s16 platform counter landOpPlatAttach bumps (see its
     * declaration for why it is a scalar). */
    gLandRestCount = 0;
    D_801EFCFC = 0;
    gNmeGaribGroup = 0;
    gPlayer.unk518 = 0;
    D_801F19BC = 0;
    D_801F19B8 = 0;
    if (arg0 == 0x2A && gSavedBallLevel >= 0x2A) {
        gSavedBallLevel = arg0;
    }
    if (gSavedBallLevel == arg0) {
        gBall.pos = gSavedBallPos;
        D_801EFCF8 = 0;
        D_801EFCFC = 0;
    } else if (gSavedBallLevel != -1) {
        D_801EFCFC = 2;
        gBall.pos.x = 0.0f;
        gBall.pos.z = 0.0f;
        gBallStart.x = 0.0f;
        gBallStart.z = 0.0f;
        gBall.owner = 0;
        D_801EFCF8 = 0;
        gBall.pos.y = -5000.0f;
        gBallStart.y = -5000.0f;
    } else {
        D_801EFCF8 = 1;
    }
    if (arg0 == 9) {
        gSavedBallLevel = -1;
        D_801EFCF8 = 1;
    }

    p = loadLandscape(arg0);
    for (i = 0; i < 10; i++) {
        memZero(&gPlatChains[i], 0x10);
    }
    collectListInit();
    pclInit();
    if (p == NULL) {
        return;
    }
    sp3C = (PolyInfo *)p;
    p = p + 4;
    debugPrint(sprintf(gDebugBuf, "\nParsing landscape file %s\n", p));
    p += strlen(p) + 1;

    /* plat is only given a value by the platform opcodes (0x62/0x5D); the
     * handlers receive whatever it last held, and the script format
     * guarantees a platform comes before anything that needs one. The ROM
     * does the same: the register carrying plat is passed uninitialised on
     * the first iteration. */
    op = *(u16 *)p;
    while (op != LAND_OP_END) {
        p += 2;
        if (gGameState[0].mode == 0xD) {
            break;
        }
        if (!landOpScenery(op, &p) && !landOpCameo(op, &p) && !landOpPuzzle(op, &p) &&
            !landOpGarib(op, &p) && !landOpPlatMvSpn(op, &p, plat) &&
            !landOpPlatAttach(op, &p, plat) && !landOpPlatOrbit(op, &p, plat) &&
            !landOpPlatSpin(op, &p, plat) && !landOpPlatPath(op, &p, plat) &&
            !landOpPlatProps(op, &p, plat) && !landOpPlatRow(op, &p)) {
        if (op == LAND_OP_VENT) {
            gLandLastOp = LAND_OP_VENT;
            gLandVent = jalloc(0x70, 1, "Vent");
            landRead(&gLandVent->unk08, &p, 2);
            landRead(&gLandVent->unk0A, &p, 2);
            landRead(sp18, &p, 2);
            if (sp18[0] != 0) {
                gLandVent->unk44 = platFind(sp18[0]);
            }
            landRead(&gLandVent->unk38, &p, 0xC);
            landRead(&gLandVent->unk2C, &p, 0xC);
            gLandVent->unk0D = 1;
            switch (gLandVent->unk08) {
            case 9:
                gLandVent->unk0C = 0x18;
                break;
            case 0:
                gLandVent->unk0C = 4;
                if (gLandVent->unk44 != NULL) {
                    gLandVent->unk64.x = gLandVent->unk38.x + gLandVent->unk44->act.pos.x;
                    gLandVent->unk64.y = gLandVent->unk38.y + gLandVent->unk44->act.pos.y;
                    gLandVent->unk64.z = gLandVent->unk38.z + gLandVent->unk44->act.pos.z;
                } else {
                    gLandVent->unk64 = gLandVent->unk38;
                }
                sfxSlotStart(gLandVent->unk48, 0x24, 0x64, &gLandVent->unk64, 0x64);
                break;
            case 1:
            case 2:
                gLandVent->unk0C = 5;
                break;
            case 3:
                gLandVent->unk0C = 0x11;
                break;
            case 4:
                gLandVent->unk0C = 0x12;
                break;
            case 5:
                gLandVent->unk0C = 0x13;
                break;
            case 6:
                gLandVent->unk0C = 0x14;
                break;
            case 7:
                gLandVent->unk0C = 0x15;
                break;
            case 10:
                gLandVent->unk0C = 0xD;
                break;
            }
            ventAdd(gLandVent);
        } else if (op == LAND_OP_VENT_SPAN) {
            landRead(&gLandVent->unk10[gLandVent->unk0F], &p, 2);
            landRead(&gLandVent->unk1C[gLandVent->unk0F], &p, 2);
            if (gLandVent->unk0F == 0) {
                if (gLandVent->unk1C[0] == -1) {
                    gLandVent->unk0E = 1;
                }
                gLandVent->unk28 = gLandVent->unk10[0];
            }
            gLandVent->unk0F = gLandVent->unk0F + 1;
        } else if (op == LAND_OP_PLATFORM) {
            gLandPlatLift = 0.0f;
            gLandLastOp = LAND_OP_PLATFORM;
            plat = jalloc(0x180, 1, "Platform");
            platAdd(plat);
            actorAllocParts(&plat->act, 0);
            landRead(&sp24, &p, 4);
            landRead(gLandModelName, &p, 8);
            objFind(&plat->act.model, sp24, gLandModelName, 1);
            if (sp24 == crcString("exitpost.ndo")) {
                plat->act.radius = 20.0f;
                actorAllocParts(&plat->act, 4);
                animPlay(&plat->act, 0, 1, 0, 0);
                plat->act.scale.x = plat->act.scale.z = 1.5f;
                plat->act.scale.y = 2.0f;
            }
            numPolys = plat->act.model->root->mesh->count;
            plat->act.planes = jalloc(numPolys * 0x78, 1, "Plat_Plane");
            plat->act.flags = 0x10004;
            plat->act.kind = 0x3B;
            actorLink(&plat->act);
            plat->act.orient = D_801ED3D0;
            plat->act.damping = 1.0f;
        } else if (op == LAND_OP_NULL_PLATFORM) {
            plat = jalloc(0x180, 1, "Platform");
            plat->act.orient = D_801ED3D0;
            platAdd(plat);
            plat->act.kind = 0x3B;
            plat->flags |= PLAT_FLAG_NO_MODEL;
            actorAllocParts(&plat->act, 0);
            plat->act.damping = 1.0f;
        } else if (op == LAND_OP_NME) {
            landRead(&sp28, &p, 2);
            landRead(sp18, &p, 2);
            landRead(&sp2C, &p, 4);
            landRead(&sp30, &p, 4);
            landRead(&sp34, &p, 4);
            landRead(&sp38, &p, 4);
            nmeCreate(sp28, sp2C, sp30, sp34, sp18[0], sp38);
            gNmes[gNmeCount - 1].ai.bounds.size.x = -1.0f;
            if (gNmeTypes[sp28].unk00 & 0x40) {
                gGaribTotal = gGaribTotal + 1;
            }
        } else if (op == LAND_OP_NME_BOUNDS) {
            landRead(&gNmes[gNmeCount - 1].ai.bounds, &p, 0x18);
        } else if (op == 0xBA) {
            gNmes[gNmeCount - 1].ai.flags |= 4;
        } else if (op == LAND_OP_NME_START) {
            nmeSetStep(&gNmes[gNmeCount - 1], 0, 0);
        } else if (op == LAND_OP_NME_NORMAL) {
            nmeAddNormal(&p);
        } else if (op == LAND_OP_NME_CONDITIONAL) {
            nmeAddConditional(&p);
        } else if (op == LAND_OP_NME_ATTACK) {
            nmeAddAttack(&p);
        }
        }
        op = *(u16 *)p;
    }

    jfree(&sp3C);
    if (gGameState[0].mode == 0xD) {
        return;
    }

    for (actor = gActors.sentinel.next; actor != &gActors.sentinel; actor = nextActor) {
        nextActor = actor->next;
        if (actor->kind == 0x3C || actor->kind == 0x3E) {
            numPolys = actor->model->root->mesh->count;
            if (numPolys > 0) {
                actor->planes = jalloc(numPolys * 0x78, 1, "Obj_Planes");
                actor->radius = polysFromMesh(actor->model->root->mesh, &actor->pos,
                                             actor->planes, &actor->scale, &actor->orient,
                                             actor->kind == 0x3C && (actor->flags & 4) == 0);
                if (actor->kind == 0x3C) {
                    /* unk24 is an s16 and actorSetSurface's parameter a u8: the
                     * narrowing at the call is the ROM's `lbu 0x25` (0x80182B7C,
                     * the low byte of the halfword, read directly). This file
                     * once had a view of the actor with a u8 at +0x25 for it. */
                    actorSetSurface(actor, actor->timer);
                } else {
                    jfree(&actor->planes);
                }
            } else {
                debugPrint(sprintf(gDebugBuf, "WARNING - zero poly object %s\n\n",
                                            actor->model->root->name));
                actorFree(actor);
            }
        }
    }

    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = plat->unk00) {
        if (plat->flags & PLAT_FLAG_STATIC) {
            plat->flags &= ~PLAT_FLAG_STATIC;
        } else if (plat->path == 0 && plat->spin == 0 && plat->orbit == 0 &&
                   plat->push == 0 && plat->str == 0 && plat->mvSpn == 0 &&
                   plat->crumb == 0 && plat->parent == 0) {
            plat->flags |= PLAT_FLAG_STATIC;
        }
    }

    for (sh = gCollectList.sentinel.prev; sh != &gCollectList.sentinel; sh = sh->prev) {
        sh->act.shadow->groundDist = findFloor(&sh->act.pos, &sh->act.shadow->ground, &plat, 0);
    }

    for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = nextG) {
        nextG = g->next;
        if (g->list.count == 0) {
            garibGpRemove(g);
            jfree((PolyInfo **)&g);
        } else {
            g->centre.x = g->centre.y = g->centre.z = 0.0f;
            for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
                g->centre.x += n->spr.pos.x;
                g->centre.y += n->spr.pos.y;
                g->centre.z += n->spr.pos.z;
                if (n->state != GARIB_HIDDEN) {
                    n->height = findFloor(&n->spr.pos, &n->plane, &plat, 0);
                }
            }
            g->centre.x = g->centre.x * (1.0f / g->list.count);
            g->centre.y = g->centre.y * (1.0f / g->list.count);
            g->centre.z = g->centre.z * (1.0f / g->list.count);
            maxDist = 1.0f;
            for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
                f32 d = vec3Dist(&g->centre, &n->spr.pos);
                if (maxDist < d) {
                    maxDist = d;
                }
            }
            g->radius = maxDist + 30.0f;
        }
    }

    for (dc = gTipList.sentinel.prev; dc != &gTipList.sentinel; dc = dc->prev) {
        dc->height = findFloor(&dc->pos, &dc->plane, &plat, 0);
    }
}

static void platSetSurface(Plat *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->act.model->root->mesh->count; i++) {
        p = &actor->act.planes[i];
        p->surf = arg1;
    }
}

static void actorSetSurface(Actor *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->model->root->mesh->count; i++) {
        p = &actor->planes[i];
        p->surf = arg1;
    }
}

void platAddPathPoint(Plat *plat, f32 x, f32 y, f32 z, s32 arg4) {
    if (plat->path == NULL) {
        plat->path = jalloc(0x5C, 1, "Plat_Path");
    }
    if (plat->path->numPoints < 20) {
        plat->path->dir = 1;
        if (plat->orbit == 0) {
            plat->path->stops[plat->path->numPoints] = jalloc(0x18, 1, "Path_Point");
            if (arg4 == 0) {
                plat->path->stops[plat->path->numPoints]->wait = 1;
            } else {
                plat->path->stops[plat->path->numPoints]->wait = arg4;
            }
            plat->path->stops[plat->path->numPoints]->pos.x = x;
            plat->path->stops[plat->path->numPoints]->pos.y = y;
            plat->path->stops[plat->path->numPoints]->pos.z = z;
            plat->path->numPoints = plat->path->numPoints + 1;
            if (plat->path->numPoints == 1) {
                platPlace(plat, plat->path->stops[0], 0);
                plat->path->wait = arg4;
                if (plat->path->wait == 0) {
                    plat->path->wait = plat->path->wait + 1;
                }
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot follow path - it is an orbiter\n", gPlatList.count));
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has too many POINTS!\n", gPlatList.count));
    }
}

void platPlace(Plat *actor, Vec3f *pos, f32 arg2) {
    actor->act.pos = *pos;
    if (actor->parent != NULL) {
        actor->act.pos.x += actor->parent->act.pos.x;
        actor->act.pos.y += actor->parent->act.pos.y;
        actor->act.pos.z += actor->parent->act.pos.z;
    }
    actor->act.prevPos = actor->act.pos;
    platSetupPlanes(actor, arg2);
}

/* `inline` (non-static, so this out-of-line copy is still emitted at this
 * position for the callers ABOVE, which cannot inline a not-yet-defined
 * function): landOpGarib below calls it for every stream read, and only the
 * inlined expansion reproduces that function's ROM shape -- inlining passes
 * the destination as an EXPAND_SUM sum straight into $a0 instead of through a
 * cse-shareable pseudo (see the comment at landOpGarib).  landOpScenery
 * below is the same: sixty-one reads, every one a call of this. */
inline void landRead(void *dst, u8 **pp, s32 n) {
    memcpy(dst, *pp, n);
    *pp = *pp + n;
}

/* `inline` for the same reason as landRead above, and the ROM shows it
 * without help: nothing in the game calls this (there is no `jal` to
 * 0x80183240), and its body stands three times in landOpScenery below, the
 * only function that uses it. */
inline void landActorSetup(Actor *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5) {
    objFind(&actor->model, arg1, gLandModelName, 1);
    if (actor->model != NULL) {
        actorAllocParts(actor, arg5);
        actor->pos.x = x;
        actor->pos.y = y;
        actor->pos.z = z;
        actor->scale.x = actor->scale.y = actor->scale.z = 1.0f;
        actor->orient = D_801ED3D0;
        if (!(actor->flags & 4)) {
            if (actor->model->root->mesh->count == 0) {
                actor->flags |= 4;
            }
        }
    }
}

/* The case bodies come out in source order while the jump table is indexed by
 * case number, so the ROM's layout -- 0, 1, 5, 2, 3, 4, 6 -- is the order the
 * original wrote them in. */
static s32 landOpCameo(s16 arg0, u8 **pp) {
    u8 *inst;
    Seq *c;

    if (arg0 == LAND_OP_CAMEO) {
        gLandCameo = jalloc(0x60, 1, "Cameo");
        cameoLink(gLandCameo);
        return 1;
    }
    if (arg0 != LAND_OP_CAMEO_INST) {
        return 0;
    }
    inst = jalloc(0x1C, 1, "CameoInst");
    memcpy(inst, *pp, 2);
    *pp = *pp + 2;
    switch (*(s16 *)inst) {
    case 0:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0x18, *pp, 4);
        *pp = *pp + 4;
        break;
    case 1:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 0xC);
        *pp = *pp + 0xC;
        break;
    case 5:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        break;
    case 2:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 0xC);
        *pp = *pp + 0xC;
        memcpy(inst + 0x18, *pp, 4);
        *pp = *pp + 4;
        break;
    case 3:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 4);
        *pp = *pp + 4;
        break;
    case 4:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        break;
    case 6:
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        break;
    }
    memcpy(inst + 4, *pp, 2);
    *pp = *pp + 2;
    memcpy(inst + 6, *pp, 2);
    *pp = *pp + 2;
    c = gLandCameo;
    c->insts[c->count] = (CameoInst *)inst;
    c->count = c->count + 1;
    return 1;
}

/* What landOpScenery builds or fills in, each as far as it does. */

/* src/game/game.c's Joint, what D_801E76B0 points to and a mesh node's
 * unk3C: a camera collision sphere. */


/* A save slot (src/game/savegame.c's), six of them at 0x801EAA44. */

extern Fog    gFog;
extern u8     D_801ED40C[][4];
extern Hit  D_801F95C8;
extern Hit  D_801F95F0;

extern void ambSndAddAt(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7,
                          s16 arg8, f32 arg9);
extern void lightSet(LightNode *l, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
extern void lightAdd(LightNode *l);
extern MdlNode *mdlFindNode(MdlNode *arg0, s32 arg1);
extern void waterAdd(Water *w);
extern void backdropLink(Backdrop *node);
extern void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2);

/* The opcode handler for level scenery: ambient sounds (0xBD, 0xBE), the
 * gravity (0xA9, read straight into gGravity), a hint-giver (0xBB), lights (0x97, 0x98), the
 * player's, ball's and camera's starts (1, 2, 3), fog (0xA5), camera
 * collision spheres (0xBF), background and land actors (0x91, 0x92, 0xBC)
 * with their orientation (0x93) and scale (0x94), wind (0x8C), water (0xA0)
 * and a backdrop layer (0x99).
 *
 * WHAT CLOSED IT. For three sessions this stood at 1131/1160 with four sites
 * recorded as out of reach of C (notes/nearmiss had the candidate): the ROM
 * forms `&sp38`, `&gPlayerStart` and `&gFog` afresh at each use where a
 * hand-written `memcpy(dst, *pp, n); *pp += n;` shares one pseudo across
 * the call. Every stream read here is a call of landRead, the file's
 * own read-and-advance function defined above, and the three model set-ups
 * are calls of landActorSetup, also defined above; both are expanded in
 * line. Expansion hands the destination to memcpy as a constant sum and not
 * through a pseudo, so there is nothing for cse to share -- the mechanism
 * landOpGarib's note describes. landActorSetup has no caller left in the
 * ROM (no `jal` to it anywhere), its body stands three times in this
 * function with a 1.0f pool entry each (D_80108E50, D_80108E5C,
 * D_80108E64), and its float arguments are loaded ahead of objFind
 * (0x80184004, 0x8018410C, 0x801844DC), which only an expanded parameter
 * can be. With the calls written as calls the candidate went from 1131 to
 * 1153, and the locals it carried to steer the allocator (a held 0xFF, two
 * copies of a halfword, a pointer to sp28, a `Fog *`) all come out again:
 * the function is exact without any of them. By hand, case 0xBE's two reads
 * alone cost four words (1156, 1161 built).
 *
 * The last seven words were case 0xBB's end. The sprite set-up is under
 * the test, with one `return 1` behind it; written as an early `return 1`
 * the block is a second return-1 tail, jump2's cross-jumping folds it into
 * the tail behind sprLink, and that tail and not case 0x98's becomes
 * the one the two far branches reach (0x801836F0 and 0x801847A8 go to
 * 0x80183A54 in the ROM) -- and the test's own branch comes out `beql`
 * with an empty slot ahead of it (1147, 1162 words built).
 *
 * Read off the ROM, not chosen:
 *  - case 0xBB tests the kind it has just stored (`lhu` into $a0, `sh`,
 *    then `sll`/`sra` of $a0 at 0x80183824), so the test reads tip->unk18;
 *    testing sp28[0] again loads it twice (1150, 1159 words built).
 *  - case 0xBF's counter is indexed and incremented in one expression
 *    (`lhu`, `sll`/`sra`, `addiu $a1,$a1,1` at 0x80183E90); indexing and
 *    then `gCamColSphCount++` is 1116.
 *  - case 0x99's level test is a range (`lbu`, `sltiu` at 0x80184718, where
 *    every other read of the level here is `lb`); `< 8` alone is 1149.
 *  - case 0x99 counts in sp58, the word the model key is read into in the
 *    actor cases (0x58($sp) at 0x801847AC..0x801847C8); a counter of its
 *    own is 1121.
 *  - `else if (arg0 == LAND_OP_LAND_ACTOR)` tests again (0x80183F24); a plain else is
 *    1107.
 * The function builds the same 1160 words at -O3 with the two `inline`
 * keywords deleted. */
static s32 landOpScenery(s16 arg0, u8 **pp) {
    s16 sp28[8];
    Vec3f sp38;
    f32 sp48;
    f32 sp4C;
    f32 sp50;
    s32 sp54;
    s32 sp58;
    Tip *tip;
    LightNode *light;
    MdlNode *mesh;
    Actor *act;
    Wind *wind;
    Water *water;
    Backdrop *bd;

    if (arg0 == LAND_OP_AMBSND) {
        landRead(sp28, pp, 6);
        if (gGameState[0].mode != 0xF) {
            ambSndAdd(sp28[0], sp28[1], sp28[2]);
        }
        return 1;
    }
    if (arg0 == LAND_OP_AMBSND_AT) {
        landRead(sp28, pp, 0x10);
        landRead(&sp38, pp, 0xC);
        landRead(&sp48, pp, 4);
        if (gGameState[0].mode != 0xF) {
            ambSndAddAt(sp28[0], sp28[1], &sp38, sp28[2], sp28[3], sp28[4], sp28[5], sp28[6], sp28[7], sp48);
        }
        return 1;
    }
    if (arg0 == LAND_OP_GRAVITY) {
        landRead(&gGravity, pp, 4);
        return 1;
    }
    if (arg0 == LAND_OP_TIP) {
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        landRead(sp28, pp, 2);
        tip = jalloc(sizeof(Tip), 1, "tip");
        tip->state = 0;
        tip->hint = sp28[0];
        if (gSaveSlots[gSaveSlotIndex].unk11 == 0 && tip->hint == 0xE) {
            tip->hint = 0x20;
        }
        tip->pos.x = sp48;
        tip->pos.y = sp4C;
        tip->pos.z = sp50;
        tip->unkB0 = randInt(100);
        tip->spr.flags |= 1;
        tip->unk2C = 0xFF;
        if (gSaveSlots[gSaveSlotIndex].unk11 != 0 || tip->hint != 0x1F) {
            tipAdd(tip);
            tip->spr.pic = gTipSprites[0];
            tip->spr.pos = tip->pos;
            tip->spr.scaleX = tip->spr.scaleY = 0x2C;
            tip->spr.r = tip->spr.g = tip->spr.b = tip->spr.a = 0xFF;
            tip->spr.offsetX = -tip->spr.pic->width / 2;
            tip->spr.offsetY = -tip->spr.pic->height / 2;
            sprLink(&tip->spr, 0);
        }
        return 1;
    }
    if (arg0 == LAND_OP_LIGHT) {
        landRead(sp28, pp, 6);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        light = jalloc(sizeof(LightNode), 1, "Light");
        lightSet(light, sp28[0], sp28[1], sp28[2], sp28[0], sp28[1], sp28[2], sp48, sp4C, 1.0f);
        lightAdd(light);
        light->life = -1;
        light->unk09 = 0;
        light->turnStep = 0.2f;
        return 1;
    }
    if (arg0 == LAND_OP_AMBIENT_LIGHT) {
        landRead(sp28, pp, 6);
        lightsSetAmbient(&gLights, sp28[0], sp28[1], sp28[2]);
        return 1;
    }
    if (arg0 == LAND_OP_PLAYER_START) {
        landRead(&gPlayerStart, pp, 0xC);
        gPlayerActor.pos = gPlayerStart;
        return 1;
    }
    /* The ball's position is read only when it is used: with the ball's
     * checkpoint saved in this level, or a kind-2 start in a slot where
     * unk12 != unk13, its twelve bytes stay in the stream and are read as
     * six opcodes. That happens (the hubs, the cave and the wayroom all have
     * this opcode and are where gSavedBallLevel points), and it is harmless
     * in the shipped scripts: in all 22 uses of the opcode in the 48 scripts
     * none of the six halfwords is an opcode a handler knows, and an
     * unknown opcode reads no operands, so the walk is back in step at the
     * next real opcode (notes/subsystems/world.md). */
    if (arg0 == LAND_OP_BALL_START) {
        landRead(sp28, pp, 2);
        if (gSavedBallLevel != gGameState[0].level) {
            if (sp28[0] != 2 || gSaveSlots[gSaveSlotIndex].unk12 == gSaveSlots[gSaveSlotIndex].unk13) {
                landRead(&gBallStart, pp, 0xC);
                if (sp28[0] == 3 || (gSavedBallLevel != -1 && gSavedBallLevel != gGameState[0].level)) {
                    D_801EFCFC = 2;
                } else {
                    D_801EFCFC = sp28[0];
                }
                gBall.pos = gBallStart;
                D_801EFCF8 = 0;
                gBall.owner = NULL;
            }
        }
        if (gGameState[0].level == 0x2A && D_801EFCFC == 0) {
            D_801EFCF8 = 1;
        }
        return 1;
    }
    if (arg0 == LAND_OP_CAMERA_START) {
        landRead(&gCamEye.pos, pp, 0xC);
        landRead(&gCamEye.rot, pp, 8);
        gCamera.lookAt.pos = gPlayerActor.pos;
        return 1;
    }
    if (arg0 == LAND_OP_FOG) {
        landRead(&gFog.enable, pp, 1);
        landRead(&gFog.r, pp, 1);
        landRead(&gFog.g, pp, 1);
        landRead(&gFog.b, pp, 1);
        landRead(&gFog.min, pp, 2);
        landRead(&gViewFar, pp, 2);
        func_80181DC8(&gFog.r, &gFog.g, &gFog.b);
        D_8028D7E0 = gFog;
        return 1;
    }
    if (arg0 == LAND_OP_CAM_SPHERE) {
        landRead(sp28, pp, 2);
        landRead(&sp54, pp, 4);
        mesh = mdlFindNode(gLandActor->model->root, sp54);
        if (sp28[0] == 0) {
            D_801E76B0 = jalloc(10 * sizeof(Hit), 1, "CamColSph");
            gCamColSphCount = 0;
            mesh->hit = &D_801F95C8;
            D_801F95C8.unk00.x = D_801F95C8.unk00.y = D_801F95C8.unk00.z = 0.0f;
        } else if (sp28[0] == 1) {
            mesh->hit = &D_801F95F0;
            mesh->hit->unk00.x = 0.0f;
            mesh->hit->unk00.y = 0.0f;
            mesh->hit->unk00.z = 100.0f;
        } else {
            mesh->hit = &D_801E76B0[gCamColSphCount++];
            mesh->hit->unk00.x = 0.0f;
            mesh->hit->unk00.y = 0.0f;
            mesh->hit->unk00.z = 0.0f;
        }
        mesh->hit->flags = 0x10;
        mesh->hit->unk18 = 0;
    }
    if (arg0 == LAND_OP_BKG_ACTOR || arg0 == LAND_OP_LAND_ACTOR || arg0 == LAND_OP_BKG_ACTOR_ANIM) {
        if (arg0 == LAND_OP_BKG_ACTOR || arg0 == LAND_OP_BKG_ACTOR_ANIM) {
            act = jalloc(sizeof(Actor), 1, "Bkg_Actor");
            act->flags = 0x10004;
            gLandLastOp = arg0;
            gLandActor = act;
        } else if (arg0 == LAND_OP_LAND_ACTOR) {
            act = jalloc(sizeof(Actor), 1, "Land_Actor");
            act->flags = 0x10000;
            gLandLastOp = LAND_OP_LAND_ACTOR;
            gLandActor = act;
        }
        landRead(&sp58, pp, 4);
        landRead(gLandModelName, pp, 8);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        if (arg0 == LAND_OP_BKG_ACTOR_ANIM) {
            act->kind = 0x3F;
            landActorSetup(act, sp58, sp48, sp4C, sp50, 4);
            if (gGameState[0].level < 0x2E && gGameState[0].level != 0x12) {
                animPlay(act, 0, 1, 0, 1.0f);
            } else {
                animPlay(act, 0, 0, 0, 1.0f);
            }
        } else {
            act->kind = 0x3C;
            landActorSetup(act, sp58, sp48, sp4C, sp50, 0);
        }
        actorLink(act);
        return 1;
    }
    if (arg0 == LAND_OP_ACTOR_ORIENT) {
        landRead(&sp38, pp, 0xC);
        eulerToQuat(&gLandActor->orient, &sp38.x);
        return 1;
    }
    if (arg0 == LAND_OP_ACTOR_SCALE) {
        landRead(&gLandActor->scale, pp, 0xC);
        return 1;
    }
    if (arg0 == LAND_OP_WIND) {
        wind = jalloc(sizeof(Wind), 1, "Wind");
        landRead(&wind->corner, pp, 0xC);
        landRead(&wind->size, pp, 0xC);
        landRead(&wind->dir, pp, 0xC);
        landRead(&wind->strength, pp, 4);
        landRead(&wind->falloff, pp, 4);
        landRead(&wind->on, pp, 4);
        landRead(&wind->id, pp, 4);
        windAdd(wind);
        return 1;
    }
    if (arg0 == LAND_OP_WATER) {
        water = jalloc(sizeof(Water), 1, "Water");
        landRead(&water->box.pos, pp, 0xC);
        landRead(&water->box.size, pp, 0xC);
        landRead(&water->level, pp, 4);
        landRead(&water->current.x, pp, 4);
        landRead(&water->current.z, pp, 4);
        landRead(&water->id, pp, 2);
        waterAdd(water);
        water->levelTo = water->level;
        if (water->level - 25.0f < water->box.pos.y) {
            water->box.pos.y = water->level - 25.0f;
        }
        if (water->box.size.y < (water->level + 25.0f) - water->box.pos.y) {
            water->box.size.y = (water->level + 25.0f) - water->box.pos.y;
        }
        act = jalloc(sizeof(Actor), 1, "Wtr_Actor");
        act->kind = 0x3E;
        act->flags |= 0x10004;
        landRead(&sp58, pp, 4);
        landRead(gLandModelName, pp, 8);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        landActorSetup(act, sp58, sp48, sp4C, sp50, 0);
        actorLink(act);
        water->actor = act;
        act->model->root->flags.h.h32 |= 0x20;
        return 1;
    }
    if (arg0 == LAND_OP_BACKDROP) {
        bd = jalloc(sizeof(Backdrop), 1, "Backdrop");
        backdropLink(bd);
        landRead(&sp54, pp, 4);
        texFind((void **)&bd->tex, sp54, 1);
        bd->tex->height--;
        landRead(sp28, pp, 6);
        bd->unk0C = sp28[0];
        bd->unk10 = sp28[1];
        bd->depth = sp28[2];
        landRead(&bd->unk66, pp, 2);
        landRead(&bd->unk58, pp, 2);
        landRead(&bd->unk5A, pp, 2);
        landRead(&bd->unk5C, pp, 2);
        landRead(&bd->unk5E, pp, 2);
        landRead(&bd->unk62, pp, 2);
        landRead(&bd->unk64, pp, 2);
        landRead(sp28, pp, 2);
        if (gGameState[0].level >= 0 && gGameState[0].level < 8) {
            bd->unk6C = D_801ED40C[gGameState[0].level][0];
            bd->unk6D = D_801ED40C[gGameState[0].level][1];
            bd->unk6E = D_801ED40C[gGameState[0].level][2];
            bd->alpha = 0xFF;
        } else {
            bd->unk6C = 0xFF;
            bd->unk6D = 0xFF;
            bd->unk6E = 0xFF;
            bd->alpha = 0xFF;
        }
        if (sp28[0] != 0) {
            bd->unk08 = &gBackdrops.sentinel;
            for (sp58 = 0; sp58 < sp28[0]; sp58++) {
                bd->unk08 = bd->unk08->next;
            }
        }
        return 1;
    }
    return 0;
}

typedef struct CamCond {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u8  pad1C[0x8];
} CamCond;




static s32 landOpPuzzle(s16 arg0, u8 **arg1) {
    s16 sp10[12];
    s16 *hdr;
    s32 type;
    s32 sub;

    if (arg0 == LAND_OP_PUZZLE) {
        gLandPuzzle = puzzleNew();
        return 1;
    }
    if (arg0 == LAND_OP_AND) {
        if (gLandPuzzle != NULL) {
            gLandPuzzle->conds.needed = COND_NEEDED_ALL;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an AND without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_OR) {
        if (gLandPuzzle != NULL) {
            gLandPuzzle->conds.needed = COND_NEEDED_ONE;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an OR without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_NUMTIMES) {
        if (gLandPuzzle != NULL) {
            memcpy(&gLandPuzzle->conds.repeats, *arg1, 2);
            *arg1 += 2;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have a NUMTIMES without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_ANY) {
        if (gLandPuzzle != NULL) {
            memcpy(&gLandPuzzle->conds.needed, *arg1, 2);
            *arg1 += 2;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an ANY without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_CONDITION) {
        if (gLandPuzzle != NULL) {
            hdr = sp10;
            memcpy(hdr, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            gLandCondition = jalloc(0x10, 1, "Condition");
            sub = type - LAND_COND_BASE;
            condListAdd(&gLandCondition->links, &gLandPuzzle->conds);
            gLandCondition->kind = sub;
            if (condHasCamCond(sub)) {
                gLandCondition->volume = jalloc(0x24, 1, "CamCond");
                switch (type) {
                case LAND_COND_BASE + COND_ALWAYS:
                    memcpy(gLandCondition->volume->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->volume->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&gLandCondition->volume->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case LAND_COND_BASE + COND_PLAYER_IN_BOX:
                case LAND_COND_BASE + COND_BALL_IN_BOX:
                case LAND_COND_BASE + COND_CAMERA_IN_BOX:
                    memcpy(gLandCondition->volume->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->volume->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                case LAND_COND_BASE + COND_PLAYER_IN_SPHERE:
                case LAND_COND_BASE + COND_BALL_IN_SPHERE:
                case LAND_COND_BASE + COND_CAMERA_IN_SPHERE:
                    memcpy(gLandCondition->volume->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&gLandCondition->volume->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case LAND_COND_BASE + COND_PLAYER_IN_CYLINDER:
                    memcpy(gLandCondition->volume->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->volume->unk0C, *arg1, 8);
                    *arg1 += 8;
                    break;
                }
            } else {
                memcpy(hdr, *arg1, 2);
                *arg1 += 2;
                gLandCondition->subject = sp10[0];
                memcpy(&gLandCondition->value, *arg1, 2);
                *arg1 += 2;
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have a CONDITION without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_ACTION) {
        if (gLandPuzzle != NULL) {
            gLandAction = jalloc(0x28, 1, "Action");
            memcpy(sp10, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            sub = type - LAND_ACTION_BASE;
            gLandAction->kind = sub;
            gLandAction->timer = -1;
            actionListAdd(&gLandAction->links, &gLandPuzzle->actions);
            if (actionHasCamAction(sub)) {
                gLandAction->cam = jalloc(0x18, 1, "CamAction");
                switch (type) {
                case LAND_ACTION_BASE + ACTION_FOG:
                    memcpy(&gLandAction->args, *arg1, 0xA);
                    *arg1 += 0xA;
                    break;
                case LAND_ACTION_BASE + ACTION_BACKDROP:
                    memcpy(&gLandAction->cam->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case LAND_ACTION_BASE + ACTION_SOUND:
                    memcpy(sp10, *arg1, 0x10);
                    *arg1 += 0x10;
                    memcpy(&gLandAction->cam->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    gLandAction->args.w[0] = sp10[0];
                    gLandAction->args.w[1] = sp10[1];
                    gLandAction->args.w[2] = sp10[2];
                    gLandAction->args.w[3] = sp10[3];
                    gLandAction->args.w[4] = sp10[4];
                    gLandAction->args.w[5] = sp10[5];
                    gLandAction->value = sp10[6];
                    gLandAction->target = sp10[7];
                    break;
                case LAND_ACTION_BASE + ACTION_CAM_BASE_HEIGHT:
                case LAND_ACTION_BASE + ACTION_CAM_WANT_DIST:
                case LAND_ACTION_BASE + 27:
                    memcpy(&gLandAction->cam->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case LAND_ACTION_BASE + 29:
                    memcpy(&gLandAction->cam->unk00, *arg1, 4);
                    *arg1 += 4;
                    memcpy(&gLandAction->cam->unk0C, *arg1, 4);
                    *arg1 += 4;
                    break;
                case LAND_ACTION_BASE + ACTION_CAM_GLIDE:
                case LAND_ACTION_BASE + 32:
                    memcpy(&gLandAction->cam->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                }
                memcpy(&gLandAction->delay, *arg1, 2);
                *arg1 += 2;
            } else {
                if (sub == ACTION_CAM_SHOT_PLAT || sub == ACTION_CAM_SHOT || sub == ACTION_CAM_MARK || sub == ACTION_PICKUP ||
                    sub == ACTION_NME_APPEAR || sub == ACTION_VELOCITY || sub == ACTION_CARRY) {
                    memcpy(&gLandAction->args, *arg1, 0xC);
                    *arg1 += 0xC;
                } else if (sub == ACTION_QUAKE) {
                    memcpy(&gLandAction->args, *arg1, 8);
                    *arg1 += 8;
                }
                memcpy(&gLandAction->value, *arg1, 4);
                *arg1 += 4;
                memcpy(&gLandAction->target, *arg1, 2);
                *arg1 += 2;
                memcpy(&gLandAction->delay, *arg1, 2);
                *arg1 += 2;
                memcpy(&gLandAction->flags, *arg1, 4);
                *arg1 += 4;
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an ACTION without a PUZZLE\n"));
        }
        return 1;
    }
    return 0;
}


/* ---------------------------------------------------------------------------
 * landOpGarib -- script opcodes 0x85 (GaribGp group), 0x86 (one Garib),
 * 0x87 (spawner call).  203/203, byte-exact.
 *
 * THE CLOSING MECHANISM (why this was 199/203 for so long): every stream read
 * here is landRead(dst, pp, n) -- the TU's own memcpy-then-advance helper,
 * defined above and now marked `inline` -- not a hand-written
 * `memcpy(dst, *pp, n); *pp += n;` pair.  The two spellings differ in exactly
 * one place, 0x80185280/0x801852CC in case 0x87, where the ROM computes &sp18
 * TWICE (`addiu $a0,$sp,0x18` for the copy, `addiu $a1,$sp,0x18` in the
 * delay slot of jal collectNew) instead of once into a callee-saved $s0:
 *  - Written out by hand, `&sp18` is an ADDR_EXPR expanded with modifier 0:
 *    expand_expr (expr.c ADDR_EXPR) ends in force_operand(), which for a
 *    non-zero frame offset `(plus (reg 69) 8)` allocates a pseudo.  The
 *    second `&sp18` makes another pseudo, cse finds the first one still
 *    holding sp+24 (no CODE_LABEL between the two uses) and shares it, so the
 *    value lives across the memcpy call in $s0: addiu $s0 / move $a0 / move $a1
 *    -- one extra word plus two shifted branch offsets = the old 4-word deficit.
 *  - Through the inlined helper, expand_inline_function evaluates each actual
 *    argument with EXPAND_SUM (integrate.c:1279) and, the formal `dst` never
 *    being stored to, substitutes the raw `(plus (reg 69) 8)` sum into the
 *    callee body via const_equiv_map.  The copy's destination is then set
 *    straight into the hard reg $a0 -- no pseudo -- and $a0 is invalidated by
 *    the call, so cse has nothing to share when collectNew's `&sp18` is
 *    built; that pseudo is single-use and combine folds it into $a1.  Two
 *    addiu, exactly the ROM.  (Every other read in the function addresses a
 *    single-use location, which is why the helper/hand-written spellings are
 *    otherwise identical and nothing else moved.)
 *  - The frame proof that a "Vec3f at frame offset 0" escape is impossible
 *    (record at 0x10, Vec3f 0x18, sprintf buffer 0x28, s16[3] 0x38, saves
 *    0x40..0x48) is in notes/nearmiss/func_80184FC0_199of203.c; it still
 *    holds -- the inline route sidesteps it rather than contradicting it.
 *
 * Other recovered facts (all ROM-pinned, see the nearmiss note):
 *  - g->unk18.unk08->unk0E (the picture's height) is read with lhu => u16; g->unk0D is stored from a u8
 *    (lbu GaribGp+0xD1) and re-read with lb for `!= 0` => s8.
 *  - gGaribSprites[3] is the 0x2000-flag sprite (stride 0x10 = WidgetDesc).
 *  - The guard `sp38[0] != 7 && sp38[0] != 9` is ONE if: fold turns the
 *    TRUTH_ANDIF into TRUTH_AND, giving the ROM's xori/sltu/xori/sltu/and +
 *    single beqz; nested ifs or an early return do not.
 *  - Strings "GaribGp%d"/"Garib" and the -1.0f/1.0f literals are this
 *    function's own .rodata/.late_rodata (0x80109024..0x8010903C, carried
 *    by the retired landOpGarib.s), emitted here by the C in that order.
 * ------------------------------------------------------------------------- */

/* Globals and callees only landOpGarib (so far) uses from this file. */
extern s32 gGaribGpCount;

static s32 landOpGarib(s16 arg0, u8 **arg1) {
    /* Declaration order IS the frame: BLK slots are assigned in declaration
     * order, giving 0x10 / 0x18 / 0x28 / 0x38 exactly as the ROM addresses
     * them (each BLK slot rounded to 8; vars area 0x10..0x40). */
    u16 sp10[2];
    Vec3f sp18;
    char sp28[0x10];
    s16 sp38[3];
    Garib *g;

    if (arg0 == LAND_OP_GARIB_GROUP) {
        sprintf(sp28, "GaribGp%d", gGaribGpCount);
        gLandGaribGp = jalloc(0xD8, 1, sp28);
        garibGpAdd(gLandGaribGp);
        garibRingInit(&gLandGaribGp->list);
        gLandGaribGp->held = 1;
        landRead(&gLandGaribGp->id, arg1, 2);
        landRead(&sp38[0], arg1, 2);
        gLandGaribGp->unkD1 = sp38[0];
        return 1;
    }
    if (arg0 == LAND_OP_GARIB) {
        landRead(&sp18, arg1, 0xC);
        landRead(&sp10[0], arg1, 4);
        g = jalloc(0xB0, 1, "Garib");
        garibGpAddGarib(gLandGaribGp, g);
        g->spr.pos = sp18;
        g->kind = sp10[0];
        g->unk0F = sp10[1];
        g->height = -1.0f;
        g->state = gLandGaribGp->unkD1;
        g->sizeTarget = g->size = 1.0f;
        if (g->kind == GARIB_KIND_PLAIN) {
            if (gCheatsOn & 0x2000) {
                sprAnimStart(&g->spr, &gGaribSprites[3], 0);
            } else {
                sprAnimStart(&g->spr, &gGaribSprites[0], 0);
            }
        } else {
            sprAnimStart(&g->spr, &gGaribSprites[g->kind], 0);
        }
        g->spr.r = 0xFF;
        g->spr.g = 0xFF;
        g->spr.b = 0xFF;
        g->spr.offsetX = -g->spr.pic->width / 2;
        g->spr.offsetY = -g->spr.pic->height / 2;
        if (g->state != GARIB_HIDDEN) {
            sprLink(&g->spr, 0);
        }
        if (g->kind != GARIB_KIND_LIFE) {
            gGaribTotal += 1;
        }
        return 1;
    }
    if (arg0 == LAND_OP_PICKUP) {
        landRead(&sp38[0], arg1, 2);
        landRead(&sp38[1], arg1, 2);
        landRead(&sp38[2], arg1, 2);
        /* &sp18 here reaches $a0 as the helper's substituted EXPAND_SUM
         * argument, so the &sp18 below is re-materialized, not shared. */
        landRead(&sp18, arg1, 0xC);
        if (sp38[0] != 7 && sp38[0] != 9) {
            collectNew(sp38[0], &sp18, sp38[1], sp38[2]);
        }
        return 1;
    }
    return 0;
}

static s32 landOpPlatMvSpn(s16 arg0, u8 **arg1, Plat *arg2) {
    f32 sp10[2];
    s16 sp18[8];
    Plat *parent;
    s32 i;
    s32 j;
    s32 k;
    f32 dist;
    f32 ang;

    if (arg0 == LAND_OP_MVSPN_TURN_VEL) {
        if (arg2->mvSpn == NULL) {
            arg2->mvSpn = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->mvSpn->turnVelId, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->mvSpn->turnVelScale, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_MVSPN_MOVE_SPIN) {
        if (arg2->mvSpn == NULL) {
            arg2->mvSpn = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->mvSpn->moveSpinId, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->mvSpn->moveSpinScale, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->mvSpn->moveAxis.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == LAND_OP_MVSPN_TURN_SPIN) {
        if (arg2->mvSpn == NULL) {
            arg2->mvSpn = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->mvSpn->turnSpinId, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->mvSpn->turnSpinScale, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_PARENTTAG) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            if (arg2->path == NULL || arg2->path->numPoints == 0) {
                arg2->parent = platFind(sp18[0]);
                if (arg2->parent == NULL) {
                    debugPrint(sprintf(gDebugBuf, "WARNING!! No such parent tag %d for platform %d\n", sp18[0], gPlatList.count));
                }
            } else {
                debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has parenttag after first point\n", gPlatList.count));
            }
        }
        return 1;
    }
    if (arg0 == LAND_OP_MVSPN_STAND_VEL) {
        if (arg2->mvSpn == NULL) {
            arg2->mvSpn = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->mvSpn->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->mvSpn->unk00.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == LAND_OP_MVSPN_VEL_BIAS) {
        if (arg2->mvSpn == NULL) {
            arg2->mvSpn = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->mvSpn->unk34.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == LAND_OP_SPIN_WITH_PARENT) {
        arg2->flags |= PLAT_FLAG_TURNS_WITH_PARENT;
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        }
        parent = arg2->parent;
        if (parent == NULL) {
            return 1;
        }
        if (parent->spin == NULL) {
            return 1;
        }
        arg2->spin->axes = parent->spin->axes;
        k = 10;
        j = 0;
        for (i = 0; i < 3; i++) {
            (&arg2->spin->angle.x)[i] += (&parent->spin->angle.x)[i];
            (&arg2->spin->goal.x)[i] += (&parent->spin->angle.x)[i];
            if (parent->spin->axes.b[i] == 0) {
                sp10[j] = (&arg2->act.pos.x)[i] - (&parent->act.pos.x)[i];
                j++;
            } else {
                k = i;
            }
        }
        if (k == 10) {
            return 1;
        }
        dist = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
        ang = atan2Table(sp10[1], sp10[0]);
        if (k == 1) {
            ang -= parent->spin->angle.y;
        } else {
            ang += (&parent->spin->angle.x)[k];
        }
        ang = angleWrap(ang);
        sp10[0] = dist * func_801C4040(ang);
        sp10[1] = dist * func_801C6000(ang);
        j = 0;
        for (i = 0; i < 3; i++) {
            if (parent->spin->axes.b[i] == 0) {
                (&arg2->act.pos.x)[i] = sp10[j] + (&parent->act.pos.x)[i];
                j++;
            }
        }
        return 1;
    }
    return 0;
}

/* The smaller of two ints, in the one spelling the ROM has: both uses in
 * landOpPlatRow test `a > b` and take b on that side (0x80185BC8,
 * 0x801862C4), and `b < a ? b : a`, `a <= b ? a : b` and `b >= a ? a : b`
 * each lay the two arms out the other way round. */
#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* Three script opcodes that each make a row of platforms, one "Plat_Plane"
 * actor apiece: 0x8D a rope bridge (planks that spin about an axis, each
 * plank's sag weighted by its distance from the nearer end, the row recorded
 * in gPlatChains[gLandChainCount]), 0x90 a row of "Sine_Plat" platforms, each
 * with a two-point path, 0x8F a ring of orbiting platforms. Returns 1 when
 * the opcode was one of the three.
 *
 * This function was carried as "closed at 762/787: the C cannot reach both
 * the hoisted load and the unfilled delay slot". Neither was a limit of the
 * compiler; three ordinary spellings were wrong:
 *
 *  - THE SAG, `sp18[3] + MIN(i, last - i - first) * sp18[6]`, IS ONE
 *    EXPRESSION. With the distance computed into a variable in a statement
 *    of its own, the lvalue plat->unk2C->unk28 and the multiplier sp18[6]
 *    are loaded behind that arithmetic; the ROM loads them ahead of it
 *    (0x80185B98, 0x80185B9C) because they are evaluated first and the
 *    index arithmetic is the right-hand operand. That was the "hoisted
 *    load". fold distributes the multiply over MIN's ?: (the cvt.s.w/mul.s
 *    pair in both arms, 0x80185BD4 and 0x80185BE8) and the operand order is
 *    the ROM's `mul.s $f0,$f0,$f4`.
 *  - THE RING'S SLOT, `j = MIN(i, n - i - 1) + sp40[2]`, likewise: fold
 *    distributes the `+` and moves the literal onto the other operand, which
 *    is the `addiu $v0,$v1,-1` at 0x801862CC that no if/else or written-out
 *    sum produces (tools/MATCHING_GUIDE.md had it as "the - 1 was a separate
 *    statement"; it was the macro).
 *  - THE LAST OPCODE IS AN `if` BLOCK LIKE THE OTHER TWO, with `return 0`
 *    behind it. Written `if (arg0 != LAND_OP_ORBIT_RING) return 0;` ahead of the block,
 *    every instruction is the same and the two loop branches at 0x80185FC4
 *    and 0x801863EC come out `bnel` where the ROM has `bnez`: only the
 *    annul bit, i.e. only reorg's view of whether `li $a0,0x180` may run on
 *    the fall-through, which it takes from the blocks around the function's
 *    return paths. That was the "unfilled delay slot" (the slot is filled
 *    either way). An else-if chain with one `return 1` is 789 instructions
 *    and a switch 792.
 *
 * The frame fixes the two arrays only to their rounded sizes (0x28 and
 * 0x10); f32[10] and s16[8] are the sibling functions' and the codegen does
 * not discriminate. */
static s32 landOpPlatRow(s16 arg0, u8 **pp) {
    f32 sp18[10];
    s16 sp40[8];
    s16 sp50;
    s32 sp54;
    f32 sp58;
    f32 sp5C;
    f32 sp60;
    f32 sp64;
    f32 sp68;
    f32 sp6C;
    f32 sp70;
    f32 sp74;
    f32 sp78;
    Plat *plat;
    s32 i;
    s32 j;

    if (arg0 == LAND_OP_ROPE) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp50, *pp, 2);
        *pp = *pp + 2;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(gLandModelName, *pp, 8);
        *pp = *pp + 8;
        memcpy(sp18, *pp, 0x1C);
        *pp = *pp + 0x1C;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;

        gPlatChains[gLandChainCount].first = gLandRowId;
        gPlatChains[gLandChainCount].stiffness = sp18[0];
        gPlatChains[gLandChainCount].last = gLandRowId + sp40[0] - 1;
        for (i = 0; i < sp40[0]; i++) {
            plat = jalloc(0x180, 1, "Rope_Plat");
            platAdd(plat);
            plat->act.kind = 0x3B;
            actorAllocParts(&plat->act, 0);
            objFind(&plat->act.model, sp54, gLandModelName, 1);
            plat->act.planes = jalloc(plat->act.model->root->mesh->count * 0x78, 1, "Plat_Plane");
            plat->act.flags = 4;
            actorLink(&plat->act);
            plat->act.orient = D_801ED3D0;
            plat->act.damping = 1.0f;
            platAddPathPoint(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            if (plat->spin == NULL) {
                plat->spin = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(plat->spin, 0x98);
            }
            plat->spin->unk10 |= 3;
            plat->spin->axes.b[sp50] = 1;
            (&plat->spin->angle.x)[sp50] = plat->spin->unk30 = (&plat->spin->goal.x)[sp50] = sp18[4];
            if (sp18[2] > 0.0f) {
                if (i == 0 || i == sp40[0] - 1) {
                    plat->spin->seek[sp50] = 1;
                }
            }
            plat->flags |= PLAT_FLAG_TURN_CAPPED;
            plat->id = gLandRowId;
            plat->spin->damping = sp18[1];
            gLandRowId = gLandRowId + 1;
            plat->spin->accel = sp18[2];
            plat->spin->limit = sp18[3] + MIN(i, gPlatChains[gLandChainCount].last - i - gPlatChains[gLandChainCount].first) * sp18[6];
            plat->spin->maxTurn = sp18[5];
            plat->spin->unk70 = (f32)sp40[1];
            platSetupPlanes(plat, 0.0f);
        }
        if (sp18[6] == 0.0f) {
            gPlatChains[gLandChainCount].unk0C = 1;
        }
        gLandChainCount = gLandChainCount + 1;
        return 1;
    }
    if (arg0 == LAND_OP_SINE_ROW) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(gLandModelName, *pp, 8);
        *pp = *pp + 8;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp70, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp74, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp78, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[0], *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[1], *pp, 4);
        *pp = *pp + 4;

        for (i = 0; i < sp40[0]; i++) {
            plat = jalloc(0x180, 1, "Sine_Plat");
            platAdd(plat);
            plat->act.kind = 0x3B;
            actorAllocParts(&plat->act, 0);
            objFind(&plat->act.model, sp54, gLandModelName, 1);
            plat->act.planes = jalloc(plat->act.model->root->mesh->count * 0x78, 1, "Plat_Plane");
            plat->act.flags = 4;
            actorLink(&plat->act);
            plat->act.orient = D_801ED3D0;
            plat->act.damping = 1.0f;
            platAddPathPoint(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            platAddPathPoint(plat, sp58 + i * sp64 + sp70, sp5C + i * sp68 + sp74,
                          sp60 + i * sp6C + sp78, 0);
            plat->maxSpeed = sp18[0];
            plat->path->accel = sp18[1];
            for (j = 0; j < i * sp40[1]; j++) {
                platUpdate(plat);
            }
        }
        return 1;
    }
    if (arg0 == LAND_OP_ORBIT_RING) {
    memcpy(&sp50, *pp, 2);
    *pp = *pp + 2;
    memcpy(sp40, *pp, 6);
    *pp = *pp + 6;
    memcpy(&sp54, *pp, 4);
    *pp = *pp + 4;
    memcpy(gLandModelName, *pp, 8);
    *pp = *pp + 8;
    memcpy(&sp58, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp5C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp60, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp64, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp68, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp6C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp70, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp74, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp78, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp18[0], *pp, 4);
    *pp = *pp + 4;

    for (i = 0; i < sp40[0]; i++) {
        plat = jalloc(0x180, 1, "Orbit_Plat");
        platAdd(plat);
        plat->act.kind = 0x3B;
        actorAllocParts(&plat->act, 0);
        objFind(&plat->act.model, sp54, gLandModelName, 1);
        plat->act.planes = jalloc(plat->act.model->root->mesh->count * 0x78, 1, "Plat_Plane");
        plat->act.flags = 4;
        actorLink(&plat->act);
        plat->act.orient = D_801ED3D0;
        plat->act.damping = 1.0f;
        plat->orbit = jalloc(0x4C, 1, "Plat_Orbit");
        plat->orbit->speed = sp18[0];
        plat->orbit->centre.x = sp58 + i * sp64;
        plat->orbit->centre.y = sp5C + i * sp64;
        plat->orbit->centre.z = sp60 + i * sp64;
        if (sp40[2] == -1) {
            plat->act.pos.x = sp58 + i * sp64 + sp70;
            plat->act.pos.y = sp5C + i * sp68 + sp74;
            plat->act.pos.z = sp60 + i * sp6C + sp78;
        } else {
            j = MIN(i, sp40[0] - i - 1) + sp40[2];
            plat->act.pos.x = sp58 + i * sp64 + j * sp70;
            plat->act.pos.y = sp5C + i * sp68 + j * sp74;
            plat->act.pos.z = sp60 + i * sp6C + j * sp78;
        }
        switch (sp50) {
        case 0x58:
            plat->orbit->axes[0] = 1;
            break;
        case 0x59:
            plat->orbit->axes[1] = 1;
            break;
        case 0x5A:
            plat->orbit->axes[2] = 1;
            break;
        }
        for (j = 0; j < i * sp40[1]; j++) {
            platUpdate(plat);
        }
    }
    return 1;
    }
    return 0;
}

/*
 * landOpPlatAttach -- 1033/1033 (full word match, non-SDK vr4300 assembler, -O1 gas,
 * which is what the Makefile sets for build/src/game/landload.c.o).
 *
 * The code is that of notes/nearmiss/func_80186420_1033of1033_INADMISSIBLE.c.
 * What is new is the ARGUMENT: the "inadmissible" ruling rested on the claim that a
 * MEM_IN_STRUCT_P (aggregate) declaration of D_802900E0 has "no independent support"
 * in the ROM.  That claim is refuted below by two OTHER ROM functions, in two OTHER
 * TUs, whose schedules can only be produced when D_802900E0 is MEM_IN_STRUCT_P.
 * See the comment on the D_802900E0 declaration.
 *
 * Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <this> landOpPlatAttach '-O2 -G0'"
 *   -> 1033/1033 FULL MATCH.  (NOTE: with SDK=1 the build is 1050 insns because SDK mode
 *      assembles the 0.5 double as real ldc1 etc.; SDK=1 is the wrong assembler for this TU --
 *      Makefile line for landload.c uses -march=vr4300, i.e. non-SDK.  Both the old 1027
 *      file and this one go to 1050 under SDK=1, so that score is meaningless here.)
 */
/*
 * Spelling notes for landing in this TU (codegen-neutral, re-scored 1033/1033):
 *  - memcpy/sprintf are this file's names for 0x801D211C/0x801D2150
 *    (linker_scripts/symbol_addrs.txt); same prototypes as before.
 *  - PlatSpin's 0x04 member is the Axes4 union, so the "[0] = 1" store
 *    is spelled .b[0].
 *  - gLandRestCount is used as the plain s16 scalar it is (see its declaration:
 *    the ROM's ++ needs the variable itself as the lvalue, not a cast deref).
 *  - The level and the byte at 0x801E7534 are read as members of the
 *    game-state record, gGameState[0].level / .unk04. The lb of the level
 *    has to stay BELOW "sw $zero,4($v0)" (arg2->unk54->unk04.x = 0): sched.c's
 *    true_dependence exempts a plain fixed-address load from a varying
 *    struct store, so a bare `s8` scalar is hoisted over it; a member is
 *    MEM_IN_STRUCT_P and is not. This file used to get that from a byte
 *    array laid over the record (`s8 gGameState[]`, [1] and [4]); the real
 *    members give the same bytes. The "< 8" test is an UNSIGNED compare in
 *    the ROM (0x80186F34: lbu + sltiu 8), hence the (u8) cast; "== 0x29"
 *    needs the sign-extended lb (0x80187060), hence none.
 *  - The 0x802900E0 store is "gPlayer.unk508 = arg2", a member (the
 *    measurement is above, after buzzerAdd's prototype).
 */
static s32 landOpPlatAttach(s16 arg0, u8 **arg1, Plat *arg2) {
    s16 sp18[8];
    Plat *tgt;
    Tele *tele;
    s16 *hdr;
    s8 idx;

    if (arg0 == LAND_OP_NOT_STATIC) {
        arg2->flags |= PLAT_FLAG_STATIC;
        return 1;
    }
    if (arg0 == 0xB3) {
        if (gLandLastOp == LAND_OP_PLATFORM) {
            arg2->act.model->root->flags.h.h32 |= 0x20;
        } else {
            gLandActor->model->root->flags.h.h32 |= 0x20;
        }
        return 1;
    }
    if (arg0 == LAND_OP_PLANE_LIFT) {
        memcpy(&gLandPlatLift, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_BUZZER) {
        gLandBuzzer = jalloc(0x80, 1, "Buzzer");
        memcpy(&gLandBuzzer->unk2A, *arg1, 2);
        *arg1 += 2;
        hdr = sp18;
        memcpy(hdr, *arg1, 4);
        *arg1 += 4;
        if (sp18[0] != 0) {
            gLandBuzzer->unk20 = platFind(sp18[0]);
        }
        if (sp18[1] != 0) {
            gLandBuzzer->unk24 = platFind(sp18[1]);
        }
        memcpy(&gLandBuzzer->unk28, *arg1, 2);
        *arg1 += 2;
        memcpy(hdr, *arg1, 8);
        *arg1 += 8;
        gLandBuzzer->unk2C = sp18[0];
        gLandBuzzer->unk2D = sp18[1];
        gLandBuzzer->unk2E = sp18[2];
        gLandBuzzer->unk2F = sp18[3];
        memcpy(&gLandBuzzer->unk08, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&gLandBuzzer->unk14, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&gLandBuzzer->unk50, *arg1, 4);
        *arg1 += 4;
        memcpy(&gLandBuzzer->unk54, *arg1, 4);
        *arg1 += 4;
        if (!(gLandBuzzer->unk28 & 0x20)) {
            if (gLandBuzzer->unk20 != NULL) {
                gLandBuzzer->unk74.x = gLandBuzzer->unk08.x + gLandBuzzer->unk20->act.pos.x;
                gLandBuzzer->unk74.y = gLandBuzzer->unk08.y + gLandBuzzer->unk20->act.pos.y;
                gLandBuzzer->unk74.z = gLandBuzzer->unk08.z + gLandBuzzer->unk20->act.pos.z;
            } else {
                gLandBuzzer->unk74 = gLandBuzzer->unk08;
            }
            if (gLandBuzzer->unk24 != NULL) {
                gLandBuzzer->unk74.x += gLandBuzzer->unk24->act.pos.x;
                gLandBuzzer->unk74.y += gLandBuzzer->unk24->act.pos.y;
                gLandBuzzer->unk74.z += gLandBuzzer->unk24->act.pos.z;
            }
            gLandBuzzer->unk74.x += gLandBuzzer->unk14.x;
            gLandBuzzer->unk74.y += gLandBuzzer->unk14.y;
            gLandBuzzer->unk74.z += gLandBuzzer->unk14.z;
            gLandBuzzer->unk74.x *= 0.5;
            gLandBuzzer->unk74.y *= 0.5;
            gLandBuzzer->unk74.z *= 0.5;
            sfxSlotStart(gLandBuzzer->unk58, 0x3C, 0x64, &gLandBuzzer->unk74, 0x80);
            gLandBuzzer->unk30 = 1;
        }
        gLandBuzzer->unk31 = 1;
        buzzerAdd(gLandBuzzer);
        return 1;
    }
    if (arg0 == LAND_OP_BUZZER_SPAN) {
        memcpy((s16 *)(gLandBuzzer->unk32 * 2 + (s32)gLandBuzzer + 0x34), *arg1, 2);
        *arg1 += 2;
        memcpy((s16 *)(gLandBuzzer->unk32 * 2 + (s32)gLandBuzzer + 0x40), *arg1, 2);
        *arg1 += 2;
        if (gLandBuzzer->unk32 == 0) {
            if (gLandBuzzer->unk40[0] == -1) {
                gLandBuzzer->unk31 = 1;
            } else {
                gLandBuzzer->unk31 = 0;
                sfxSlotStop(gLandBuzzer->unk58);
            }
            gLandBuzzer->unk4C = gLandBuzzer->unk34[0];
        }
        gLandBuzzer->unk32++;
        return 1;
    }
    if (arg0 == 0xB4) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (gLandLastOp == LAND_OP_LAND_ACTOR) {
            gLandActor->unk23 = sp18[0];
        } else if (gLandLastOp == LAND_OP_PLATFORM) {
            arg2->act.unk23 = sp18[0];
        }
        return 1;
    }
    if (arg0 == LAND_OP_CAMERA_PASSES) {
        if (gLandLastOp == LAND_OP_LAND_ACTOR) {
            gLandActor->flags |= 0x20000000;
        } else if (gLandLastOp == LAND_OP_PLATFORM) {
            arg2->act.flags |= 0x20000000;
        }
        return 1;
    }
    if (arg0 == LAND_OP_EXIT) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp18[1], *arg1, 2);
        *arg1 += 2;
        arg2->unk18 = sp18[0];
        if (sp18[1] == 0) {
            arg2->act.alpha = 0;
            arg2->flags |= PLAT_FLAG_INTANGIBLE;
            jfree(&arg2->act.planes);
        }
        return 1;
    }
    if (arg0 == LAND_OP_CATAPULT) {
        arg2->cat = jalloc(0x24, 1, "Plat_Cat");
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
            arg2->spin->axes.b[0] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        arg2->spin->damping = 1.0f;
        memcpy(&arg2->cat->unk20, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->cat, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->cat->unk0C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->cat->unk10, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->cat->unk1C, *arg1, 4);
        *arg1 += 4;
        arg2->cat->unk14 = 1;
        return 1;
    }
    if (arg0 == LAND_OP_CARRY) {
        arg2->flags |= PLAT_FLAG_CARRIES;
        memcpy(&arg2->unk5C, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == LAND_OP_CARRY_PULL) {
        arg2->flags |= PLAT_FLAG_CARRIES;
        memcpy(&arg2->unk5C, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk68, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_TELEPORT) {
        memcpy(sp18, *arg1, 4);
        *arg1 += 4;
        tgt = platFind(sp18[1]);
        if (tgt != NULL || sp18[1] == 0) {
            tele = jalloc(0x18, 1, "Plat_Tele");
            if (sp18[1] != 0) {
                tele->target = tgt;
            }
            memcpy(&tele->unk10, *arg1, 2);
            *arg1 += 2;
            memcpy(&tele->unk12, *arg1, 2);
            *arg1 += 2;
            memcpy(tele, *arg1, 0xC);
            *arg1 += 0xC;
            tele->on = 1;
            tele->unk0C = sp18[0];
            arg2->tele = tele;
        } else {
            debugPrint(sprintf(gDebugBuf,
                "WARNING!! Platform %d cannot TELEPORT - no such target tag %d\n",
                gPlatList.count, sp18[1]));
        }
        return 1;
    }
    if (arg0 == LAND_OP_FAN) {
        arg2->fan = jalloc(0x20, 1, "Plat_Fan");
        memcpy(&arg2->fan->on, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->fan, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->fan->strength, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk14, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk18, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_MAGNET) {
        arg2->fan = jalloc(0x20, 1, "Plat_Magnet");
        memcpy(&arg2->fan->on, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->fan, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->fan->strength, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk14, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk18, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->fan->unk1C, *arg1, 4);
        *arg1 += 4;
        if (arg2->fan->on != 0) {
            arg2->act.flags |= 0x400;
        }
        return 1;
    }
    if (arg0 == LAND_OP_REST) {
        arg2->rest = jalloc(0x20, 1, "Plat_Rest");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->rest->unk17 = sp18[0];
        memcpy(&arg2->rest->facing, *arg1, 4);
        *arg1 += 4;
        if (gLandRestCount == 0 || D_801EAA55[gSaveSlotIndex * 0x1C] != 2) {
            arg2->rest->armed = 1;
            arg2->rest->sizeTarget = 1.0f;
        }
        if (++gLandRestCount == 1) {
            if ((u8)gGameState[0].level < 8) {
                idx = gGameState[0].prevWorld - 1;
                switch (idx) {
                case 0:
                    arg2->act.pos.x = 0.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = 1253.0f;
                    arg2->rest->facing = angleWrap(3.141592741f);
                    break;
                case 1:
                    arg2->act.pos.x = -1086.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = 630.0f;
                    arg2->rest->facing = angleWrap(8.341592789f);
                    break;
                case 2:
                    arg2->act.pos.x = 1117.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = 636.0f;
                    arg2->rest->facing = angleWrap(4.271592617f);
                    break;
                case 3:
                    arg2->act.pos.x = -1092.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = -623.0f;
                    arg2->rest->facing = angleWrap(7.341592789f);
                    break;
                case 4:
                    arg2->act.pos.x = 1110.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = -631.0f;
                    arg2->rest->facing = angleWrap(5.231592655f);
                    break;
                case 5:
                    arg2->act.pos.x = -10.0f;
                    arg2->act.pos.y = 0.0f;
                    arg2->act.pos.z = -1250.0f;
                    arg2->rest->facing = angleWrap(6.301592827f);
                    break;
                }
            }
            /* Store via the /s object.  cc1's .flow order is already the ROM order
             * (sw D, lw unk54, sw unk04.x, lb); what makes sched1 KEEP it is the two
             * memory dependences sw D -> lw 0x54(s1) (needs D /s, see decl) and
             * sw 4(v0) -> lb 0x801E7531 (needs the array read below). With both, the
             * four insns form a dependence chain and sched1 cannot reorder them. */
            gPlayer.unk508 = arg2;
            arg2->rest->camPos.x = 0.0f;
            if (gGameState[0].level == 0x29) {
                arg2->rest->camPos.y = 0.0f;
            } else {
                arg2->rest->camPos.y = 195.0f;
            }
            arg2->rest->camPos.z = 169.0f;
            vec3RotateY(&arg2->rest->camPos.x, &arg2->rest->camPos.x, arg2->rest->facing);
            arg2->rest->camPos.x += arg2->act.pos.x;
            arg2->rest->camPos.y += arg2->act.pos.y;
            arg2->rest->camPos.z += arg2->act.pos.z;
            arg2->rest->countdown = 0x41;
            gCamEye.pos = arg2->rest->camPos;
            arg2->rest->armed = 0;
        }
        return 1;
    }
    if (arg0 == LAND_OP_CRUMB) {
        arg2->crumb = jalloc(0x34, 1, "Plat_Crumb");
        memcpy(&arg2->crumb->breakAt, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->crumb->fallAt, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->crumb->weight, *arg1, 4);
        *arg1 += 4;
        arg2->crumb->home = *(Vec3f *)&arg2->act.pos.x;
        return 1;
    }
    if (arg0 == LAND_OP_CRUMB_SOUND) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->crumb->sfx.sound = sp18[0];
        arg2->crumb->sfx.level = sp18[1];
        arg2->crumb->sfx.baseLevel = sp18[1];
        arg2->crumb->sfx.pitch = sp18[2];
        return 1;
    }
    if (arg0 == LAND_OP_BOUNCE) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk74[0] = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk74[1] = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk74[2] = 1;
        }
        memcpy(&arg2->unk70, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_HARMFUL) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            arg2->flags |= PLAT_FLAG_HARMFUL;
        }
        arg2->flags |= 8;
        return 1;
    }
    if (arg0 == LAND_OP_PUSH) {
        arg2->push = jalloc(8, 1, "Plat_Push");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->push->axes[0] = 1;
        }
        if (sp18[0] & 2) {
            arg2->push->axes[1] = 1;
        }
        if (sp18[0] & 4) {
            arg2->push->axes[2] = 1;
        }
        memcpy(&arg2->push->unk04, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->act.damping, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->maxSpeed, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_CONF) {
        arg2->conf = jalloc(0x18, 1, "Plat_Conf");
        memcpy(arg2->conf, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->conf->bounds[3], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    return 0;
}

static s32 landOpPlatOrbit(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp10[8];
    f32 sp20[2];
    PlatOrbit *p;
    s32 i;
    s32 j;
    s32 v;

    if (arg0 == LAND_OP_ORBIT_SOUND) {
        memcpy(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->orbit->sfx.sound = sp10[0];
        arg2->orbit->sfx.level = (s16)sp10[1];
        arg2->orbit->sfx.baseLevel = (s16)sp10[1];
        arg2->orbit->sfx.pitch = sp10[2];
        return 1;
    }
    if (arg0 == LAND_OP_ORBIT_STOP_SOUND) {
        memcpy(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->orbit->stopSfx = sp10[0];
        arg2->orbit->unk44 = (s16)sp10[1];
        arg2->orbit->unk48 = sp10[2];
        return 1;
    }
    if (arg0 == LAND_OP_ORBIT) {
        arg2->orbit = jalloc(0x4C, 1, "Plat_Orbit");
        memcpy(sp10, *arg1, 2);
        *arg1 += 2;
        arg2->orbit->axes[(s16)sp10[0]] = 1;
        if (arg2->path == 0 || arg2->path->numPoints < 2) {
            memcpy(&arg2->orbit->centre.x, *arg1, 0xC);
            *arg1 += 0xC;
            memcpy(arg2->orbit, *arg1, 4);
            *arg1 += 4;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot orbit - more than one point specified\n", gPlatList.count));
        }
        j = 0;
        for (i = 0; i < 3; i++) {
            if (arg2->orbit->axes[i] == 0) {
                sp20[j] = (&arg2->act.pos.x)[i] - (&arg2->orbit->centre.x)[i];
                j++;
            }
        }
        sqrtf(sp20[0] * sp20[0] + sp20[1] * sp20[1]);
        arg2->orbit->startAngle = arg2->orbit->angle = atan2Table(sp20[1], sp20[0]);
        return 1;
    }
    if (arg0 == LAND_OP_ORBITPAUSE) {
        if (arg2->orbit->flip == 0.0f) {
            memcpy(&arg2->orbit->pause, *arg1, 2);
            *arg1 += 2;
            memcpy(sp10, *arg1, 2);
            *arg1 += 2;
            arg2->orbit->numStops = sp10[0];
            p = arg2->orbit;
            p->nextStop = (p->numStops - 1 >= 2) ? 1 : (p->numStops - 1);

        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot ORBITPAUSE - ORBITFLIP already specified\n", gPlatList.count));
        }
        return 1;
    }
    if (arg0 == LAND_OP_ORBITFLIP) {
        if (arg2->orbit->numStops == 0) {
            memcpy(&arg2->orbit->pause, *arg1, 2);
            *arg1 += 2;
            memcpy(&arg2->orbit->flip, *arg1, 4);
            *arg1 += 4;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot ORBITFLIP - ORBITPAUSE already specified\n", gPlatList.count));
        }
        return 1;
    }
    return 0;
}

static s32 landOpPlatSpin(s16 arg0, u8 **arg1, Plat *arg2) {
    f32 sp20[9];
    u16 sp48[8];
    Vec3f sp58;
    Vec3f sp68;
    f32 sp78;
    f32 sp7C;
    f32 sp80;
    f32 sp84;
    PlatSpin *p;
    s32 i;
    s32 j;
    f32 t;

    if (arg0 == LAND_OP_SPIN_SOUND) {
        memcpy(sp48, *arg1, 6);
        *arg1 += 6;
        arg2->spin->sfx.sound = sp48[0];
        arg2->spin->sfx.level = (s16)sp48[1];
        arg2->spin->sfx.baseLevel = (s16)sp48[1];
        arg2->spin->sfx.pitch = sp48[2];
        return 1;
    }
    if (arg0 == LAND_OP_SPIN_STOP_SOUND) {
        memcpy(sp48, *arg1, 6);
        *arg1 += 6;
        arg2->spin->stopSfx = sp48[0];
        arg2->spin->unk90 = (s16)sp48[1];
        arg2->spin->unk94 = sp48[2];
        return 1;
    }
    if (arg0 == LAND_OP_SELF_RIGHTING) {
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        memcpy(&arg2->spin->damping, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->unk70, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->accel, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->limit, *arg1, 4);
        *arg1 += 4;
        arg2->act.flags |= 0x4000;
        arg2->flags |= PLAT_FLAG_SELF_RIGHTING;
        return 1;
    }
    if (arg0 == LAND_OP_SPINPAUSE) {
        memcpy(sp48, *arg1, 4);
        *arg1 += 4;
        if (arg2->spin->flip == 0.0f) {
            arg2->spin->numStops = sp48[0];
            arg2->spin->pause = sp48[1];
            p = arg2->spin;
            p->nextStop = (p->numStops - 1 >= 2) ? 1 : (p->numStops - 1);
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot SPINPAUSE - SPINFLIP already specified\n", gPlatList.count));
        }
        return 1;
    }
    if (arg0 == LAND_OP_SPINFLIP) {
        if (arg2->spin->numStops == 0) {
            memcpy(&arg2->spin->pause, *arg1, 2);
            *arg1 += 2;
            memcpy(&arg2->spin->flip, *arg1, 4);
            *arg1 += 4;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot SPINFLIP - SPINPAUSE already specified\n", gPlatList.count));
        }
        return 1;
    }
    if (arg0 == LAND_OP_SPIN_LIMIT) {
        memcpy(&arg2->spin->limit, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_SPIN) {
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->spin->axes.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->spin + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->spin->unk30 = (&arg2->spin->angle.x)[(s16)sp48[0]];
        memcpy(arg2->spin, *arg1, 4);
        *arg1 += 4;
        arg2->spin->damping = 1.0f;
        return 1;
    }
    if (arg0 == 0x80) {
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp78, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp7C, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp80, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp84, *arg1, 4);
        *arg1 += 4;
        memcpy(sp20, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp48[1], *arg1, 2);
        *arg1 += 2;
        arg2->spin->axes.b[(s16)sp48[0]] = 1;
        (&arg2->spin->angle.x)[(s16)sp48[0]] = arg2->spin->unk30 = (&arg2->spin->goal.x)[(s16)sp48[0]] = sp80;
        if (sp78 > 0.0f) {
            arg2->spin->seek[(s16)sp48[0]] = 1;
        }
        arg2->flags |= PLAT_FLAG_TURN_CAPPED;
        arg2->spin->damping = sp20[0];
        arg2->spin->accel = sp78;
        arg2->spin->limit = sp7C;
        arg2->spin->maxTurn = sp84;
        arg2->spin->unk70 = (s16)sp48[1];
        arg2->spin->unk10 |= 3;
        return 1;
    }
    if (arg0 == 0x81) {
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp78, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->limit, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->unk24, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->maxTurn, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->damping, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->unk70, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->spin->unk10, *arg1, 2);
        *arg1 += 2;
        arg2->spin->axes.b[(s16)sp48[0]] = 1;
        if (sp78 > 0.0f) {
            arg2->spin->seek[(s16)sp48[0]] = 1;
        }
        arg2->flags |= PLAT_FLAG_TURN_CAPPED;
        arg2->spin->accel = sp78;
        return 1;
    }
    if (arg0 == LAND_OP_LOOKATHAND) {
        if (arg2 != NULL) {
            if (arg2->spin == NULL) {
                arg2->spin = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->spin, 0x98);
            }
            arg2->spin->axes.b[1] = 1;
            memcpy(&arg2->spin->damping, *arg1, 4);
            *arg1 += 4;
            arg2->flags |= PLAT_FLAG_LOOK_AT_HAND;
            memcpy(&arg2->spin->accel, *arg1, 4);
            *arg1 += 4;
            arg2->spin->seek[1] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATHAND without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_LOOKATBALL) {
        if (arg2 != NULL) {
            if (arg2->spin == NULL) {
                arg2->spin = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->spin, 0x98);
            }
            arg2->spin->axes.b[1] = 1;
            memcpy(&arg2->spin->damping, *arg1, 4);
            *arg1 += 4;
            arg2->flags |= PLAT_FLAG_LOOK_AT_BALL;
            memcpy(&arg2->spin->accel, *arg1, 4);
            *arg1 += 4;
            arg2->spin->seek[1] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATBALL without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_SPRING) {
        if (arg2->spin == NULL) {
            arg2->spin = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->spin, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->spin->axes.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->spin + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->spin->unk30 = (&arg2->spin->angle.x)[(s16)sp48[0]];
        memcpy(&arg2->spin->spring, *arg1, 4);
        *arg1 += 4;
        arg2->spin->damping = 1.0f;
        memcpy(sp20, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp48[1], *arg1, 2);
        *arg1 += 2;
        for (i = 0; i < (s16)sp48[1]; i++) {
            for (j = 0; j < 3; j++) {
                (&arg2->spin->turn.x)[j] -= angleDiff((&arg2->spin->angle.x)[j], 0.0f) / arg2->spin->spring;
                (&arg2->spin->angle.x)[j] += (&arg2->spin->turn.x)[j];
                (&arg2->spin->angle.x)[j] = angleWrap((&arg2->spin->angle.x)[j]);
                t = (&arg2->spin->turn.x)[j];
                if (t > 0.0f) {
                } else {
                    t = -t;
                }
                if (t <= 0.0005) {
                    (&arg2->spin->turn.x)[j] = 0.0f;
                }
            }
        }
        sp58.x = 0.0f;
        sp58.y = -arg2->halfExt.y;
        sp58.z = 0.0f;
        vec3RotateAxis(&sp58, &sp58, arg2->spin->unk30, ((s8 *)sp48)[1]);
        sp68 = sp58;
        sp68.x = sp68.x * 0.82;
        sp68.y = sp68.y * 0.82;
        sp68.z = sp68.z * 0.82;
        sp58.x += arg2->act.pos.x;
        sp58.y += arg2->act.pos.y;
        sp58.z += arg2->act.pos.z;
        sp68.x += arg2->act.pos.x;
        sp68.y += arg2->act.pos.y;
        sp68.z += arg2->act.pos.z;
        if (sp20[0] != 0.0f) {
            arg2->blur = jalloc(0x580, 1, "Blur");
            arg2->blur->unk578 = sp20[0];
            blurAdd(arg2->blur);
            blurStart(arg2->blur, &sp58, &sp68, 0xFF, 0, 0x14, 0x14);
            arg2->blur->unk577 = 0xFF;
        }
        return 1;
    }
    if (arg0 == LAND_OP_SPIN_SNAPS) {
        memcpy(&arg2->spin->snaps, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    return 0;
}

static s32 landOpPlatPath(s16 arg0, u8 **argPtr, Plat *actor) {
    u16 sp18[8];
    f32 sp28[6];
    u8 **arg1 = argPtr;
    Plat *arg2 = actor;

    if (arg0 == LAND_OP_SOUND) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->sfx.sound = sp18[0];
        arg2->sfx.level = (s16)sp18[1];
        arg2->sfx.baseLevel = (s16)sp18[1];
        arg2->sfx.pitch = sp18[2];
        return 1;
    }
    if (arg0 == LAND_OP_POINT_SOUND) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->path->stops[arg2->path->numPoints - 1]->arriveSfx = sp18[0];
        arg2->path->stops[arg2->path->numPoints - 1]->unk10 = (s16)sp18[1];
        arg2->path->stops[arg2->path->numPoints - 1]->unk14 = sp18[2];
        return 1;
    }
    if (arg0 == LAND_OP_LOOKATPOINT) {
        if (arg2 != NULL) {
            if (arg2->spin == NULL) {
                arg2->spin = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->spin, 0x98);
            }
            memcpy(&arg2->spin->damping, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->spin->accel, *arg1, 4);
            *arg1 += 4;
            arg2->flags |= PLAT_FLAG_LOOK_AT_POINT;
            arg2->spin->seek[1] = 1;
            arg2->spin->axes.b[1] = 1;
            arg2->spin->goal.y = arg2->spin->angle.y =
                angleWrap(atan2Table(arg2->path->stops[0]->pos.x - arg2->path->stops[1]->pos.x,
                                            arg2->path->stops[0]->pos.z - arg2->path->stops[1]->pos.z));
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATPOINT without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_GOFORWARDS) {
        if (arg2 != NULL) {
            if (arg2->spin == NULL) {
                arg2->spin = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->spin, 0x98);
            }
            memcpy(&arg2->spin->damping, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->spin->accel, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->act.damping, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->spin->bank, *arg1, 4);
            *arg1 += 4;
            if (arg2->spin->bank != 0.0f) {
                arg2->spin->seek[2] = 1;
            }
            arg2->flags |= PLAT_FLAG_LOOK_AT_POINT | PLAT_FLAG_GO_FORWARDS;
            arg2->spin->seek[1] = 1;
            arg2->spin->seek[0] = 1;
            arg2->spin->axes.b[1] = 1;
            arg2->spin->goal.y = arg2->spin->angle.y =
                angleWrap(atan2Table(arg2->path->stops[0]->pos.x - arg2->path->stops[1]->pos.x,
                                            arg2->path->stops[0]->pos.z - arg2->path->stops[1]->pos.z));
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have GOFORWARDS without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == LAND_OP_POSITION) {
        f32 temp;

        memcpy(&arg2->act.pos, *arg1, 0xC);
        *arg1 += 0xC;
        temp = gLandPlatLift;
        if (arg2->parent != NULL) {
            arg2->act.pos.x += arg2->parent->act.pos.x;
            arg2->act.pos.y += arg2->parent->act.pos.y;
            arg2->act.pos.z += arg2->parent->act.pos.z;
        }
        arg2->act.prevPos = arg2->act.pos;
        platSetupPlanes(arg2, temp);
        return 1;
    }
    if (arg0 == LAND_OP_POINT) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(sp28, *arg1, 0xC);
        *arg1 += 0xC;
        platAddPathPoint(arg2, sp28[0], sp28[1], sp28[2], (s16)sp18[0]);
        return 1;
    }
    if (arg0 == LAND_OP_START_STOP) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->path->reached = sp18[0];
        arg2->path->target = sp18[0];
        arg2->act.pos = *(Vec3f *)arg2->path->stops[(s16)sp18[0]];
        arg2->act.prevPos = arg2->act.pos;
        arg2->path->wait = arg2->path->stops[(s16)sp18[0]]->wait;
        return 1;
    }
    if (arg0 == LAND_OP_MAX_SPEED) {
        memcpy(&arg2->maxSpeed, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == LAND_OP_PATH_ACCEL) {
        if (arg2->path == NULL) {
            arg2->path = jalloc(0x5C, 1, "Plat_Path");
        }
        memcpy(&arg2->path->accel, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    return 0;
}

static s32 landOpPlatProps(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp18[8];
    Spike *p;
    s32 i;
    s32 j;
    u8 v;

    if (arg0 == LAND_OP_ANIM) {
        if (arg2->act.model != NULL) {
            if (arg2->act.model->anim != NULL) {
                arg2->act.anim = jalloc(0x50, 1, "PlatAnim");
                animReset(&arg2->act);
            }
        }
        animPlay(&arg2->act, 0, 1, 0, 0);
    }
    if (arg0 == LAND_OP_FLOATS) {
        arg2->act.flags |= 0x200000;
        return 1;
    }
    if (arg0 == LAND_OP_ADVANCE) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (gLandLastOp == LAND_OP_PLATFORM) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                platUpdate(arg2);
            }
        } else if (gLandLastOp == LAND_OP_VENT) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                ventUpdate(gLandVent);
            }
        }
        return 1;
    }
    if (arg0 == LAND_OP_INTANGIBLE) {
        arg2->flags |= PLAT_FLAG_INTANGIBLE;
        jfree(&arg2->act.planes);
        return 1;
    }
    if (arg0 == LAND_OP_DEST) {
        arg2->dest = jalloc(0x10, 1, "Plat_Dest");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->flags |= PLAT_FLAG_BREAKABLE;
        }
        if (sp18[0] & 2) {
            arg2->flags |= PLAT_FLAG_BOWLING_BREAKS;
        }
        if (sp18[0] & 4) {
            arg2->flags |= PLAT_FLAG_QUIET_DESTROY;
        }
        memcpy(arg2->dest, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->dest->model, *arg1, 4);
        *arg1 += 4;
        memcpy(gLandModelName, *arg1, 8);
        *arg1 += 8;
        objFind(&arg2->dest->model, (s32)arg2->dest->model, (u8 *)&gLandRestCount + 8, 1);
        return 1;
    }
    if (arg0 == LAND_OP_DEST_SOUND) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->dest->burstSfx = sp18[0];
        arg2->dest->unk08 = (s16)sp18[1];
        arg2->dest->unk0C = sp18[2];
        return 1;
    }
    if (arg0 == LAND_OP_FALLS) {
        arg2->act.flags |= 1;
        return 1;
    }
    if (arg0 == LAND_OP_PATH_REVERSES) {
        arg2->flags |= PLAT_FLAG_PATH_REVERSES;
        return 1;
    }
    if (arg0 == LAND_OP_SURFACE) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (gLandLastOp == LAND_OP_PLATFORM) {
            v = sp18[0];
            for (j = 0; j < arg2->act.model->root->mesh->count; j++) {
                /* (j << 7) - (j << 3) == j * 0x78.  Written with shifts because
                 * fold() canonicalises PLUS_EXPR(ptr, MULT_EXPR) by swapping the
                 * multiply to the front, which emits "addu $v0,$a0,$v0"; the ROM
                 * has "addu $v0,$v0,$a0". */
                ((PolyInfo *)((u8 *)arg2->act.planes + ((j << 7) - (j << 3))))->surf = v;
            }
        } else {
            gLandActor->timer = sp18[0];
        }
        return 1;
    }
    if (arg0 == LAND_OP_ID) {
        memcpy(&arg2->id, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    if (arg0 == LAND_OP_SPIKE) {
        p = jalloc(0xC, 1, "spike");
        p->plat = arg2;
        arg2->flags |= PLAT_FLAG_INTANGIBLE;
        p->prev = NULL;
        jfree(&arg2->act.planes);
        spikeAdd(p);
    }
    if (arg0 == LAND_OP_SCALE) {
        if (arg2->path == NULL || arg2->path->numPoints == 0) {
            memcpy(&arg2->act.scale, *arg1, 0xC);
            *arg1 += 0xC;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has scale after first point\n", gPlatList.count));
        }
        return 1;
    }
    if (arg0 == LAND_OP_STR) {
        arg2->str = jalloc(0x28, 1, "Plat_Str");
        memcpy(&arg2->str->b, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->str->steps, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->str->hold, *arg1, 2);
        *arg1 += 2;
        arg2->str->phase = 1;
        return 1;
    }
    return 0;
}

