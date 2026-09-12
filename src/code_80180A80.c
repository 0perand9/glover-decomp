#include "common.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

/* One node of the level script's path/link tree. func_80181FC4 walks it. */
typedef struct PathNode {
    /* 0x00 */ u8 pad00[0x32];
    /* 0x32 */ u16 flags;
    /* 0x34 */ struct PathNode *unk34;
    /* 0x38 */ struct PathNode *unk38;
} PathNode;

typedef struct Holder {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ PathNode *unk0C;
} Holder;

typedef struct Actor {
    /* 0x00 */ u8 pad00[0xC8];
    /* 0xC8 */ Holder *unkC8;
} Actor;

/* A 0x36-byte BMP file header, written out verbatim; func_80181B4C only ever
 * copies the template at D_80108AA0 into a local and writes it to the file. */
typedef struct BmpHdr {
    u8 b[0x36];
} BmpHdr;

extern u16 D_80092030[];
extern BmpHdr D_80108AA0;
extern char D_80108AD8[];
extern char D_80108AE0[];
extern char D_80108AF4[];
extern char D_80108B08[];
extern char D_80108B18[];
extern char D_80108B20[];
extern char D_80108B40[];
extern s32 D_80297BEC;
extern s32 D_8028FB6C;
extern u8 D_801EC7D2;
extern f32 D_8028F958;
extern f32 D_8028F95C;
extern Vec3f D_8028F914;
extern Vec3f D_8028FA00;
extern u8 D_801EC7A8;
extern s32 D_801EFCB8;
extern s32 D_801EFCBC;
extern u8 D_8025D578[];

extern void func_8012643C(void);
extern void func_801BC43C(void);
extern void func_8011BCB8(void);
extern void func_8014915C(Vec3f *dst, Vec3f *src, f32 arg2, s32 arg3);
extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern void func_80155A44(char *s);
extern void func_80155AE4(char *s);
extern s32 func_8010D4DC(char *name, s32 mode);
extern void func_8010D728(s32 fd, void *buf, s32 n);
extern void func_8010D5FC(s32 fd);
extern void func_80139D70(s32 arg0);
extern s32 func_801D2150(void *buf, void *fmt, ...);
extern void func_8015CB44(void);
extern void func_8015C840(Actor *actor);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_80180B78(void);
void func_80181A40(u8 *buf, u32 count, u32 stride);
void func_80181B4C(void);
void func_80181FC4(PathNode *node);
void func_80182018(Actor *actor);

/* The head of this object's .rodata run (rcsid run 34, ROM 0x99D0..0x9BA0):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration and drops it
 * wherever its own ordering falls -- here it lands *after* func_80180A80,
 * whose migrated literal D_801089F4 sits 0x24 bytes later in the ROM. It has
 * to lead the file's rodata by hand or every later literal in the run is
 * emitted 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_801089D0.s")

/* Per-frame entry point for this object: run the script update, then service
 * the two subsystems, then re-derive the listener position at D_8028FA00 --
 * 100 units straight out along z, pitched by -D_8028F958 and yawed by
 * D_8028F95C, offset from the camera at D_8028F914. Skipped entirely while
 * D_8028FB6C or D_801EC7D2 is set. The 100.0f is this function's own pooled
 * literal (D_801089F4 in run 34). */
void func_80180A80(void) {
    Vec3f sp10;

    func_80180B78();
    func_8012643C();
    func_801BC43C();
    if (D_80297BEC & 0x20) {
        func_8011BCB8();
    }
    if (D_8028FB6C == 0 && D_801EC7D2 == 0) {
        sp10.x = 0.0f;
        sp10.y = 0.0f;
        sp10.z = 100.0f;
        func_8014915C(&sp10, &sp10, -D_8028F958, 0);
        func_801490AC(&sp10, &sp10, D_8028F95C);
        D_8028FA00.x = D_8028F914.x + sp10.x;
        D_8028FA00.y = D_8028F914.y + sp10.y;
        D_8028FA00.z = D_8028F914.z + sp10.z;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/func_80180B78.s")

void func_80181A40(u8 *buf, u32 count, u32 stride) {
    u32 i;
    u32 j;
    u32 k;
    u32 size;
    u32 last;

    k = 0;
    for (i = 0; i < count; i++) {
        size = count * stride;
        last = size - 1;
        for (j = 0; j < count; j++, k++) {
            buf[k] = ((u32)(buf[(k + 1) % size] + buf[(k + last) % size] +
                            buf[(k + stride) % size] +
                            buf[(k - stride + size) % size]) >> 2) +
                     D_801EFCB8;
        }
    }
}

/* func_80181B4C's eight strings. It is already C and names them as externs, so
 * migration cannot attach them to any .s and they have to be emitted from here,
 * between func_80181A40 (which pools nothing) and func_80181B4C itself, in
 * ascending rodata address order. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AA0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108AF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B08.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/D_80108B40.s")

void func_80181B4C(void) {
    char name[16];
    u8 line[320 * 4];
    BmpHdr hdr;
    u16 *fb;
    s32 fd;
    s32 x;
    s32 y;
    s32 i;
    u16 c;
    s32 t;

    fb = D_80092030;
    hdr = D_80108AA0;
    func_80155A44(D_80108AD8);
    D_801EC7A8 = 1;
    func_80139D70(func_801D2150(D_8025D578, D_80108AE0));
    func_80139D70(func_801D2150(D_8025D578, D_80108AF4));
    func_801D2150(name, D_80108B08, D_801EFCBC++);
    fd = func_8010D4DC(name, 0);
    if (fd == -1) {
        func_80155AE4(D_80108B18);
        func_80139D70(func_801D2150(D_8025D578, D_80108B20));
        return;
    }
    func_8010D728(fd, &hdr, 0x36);
    y = 239;
    while (y >= 0) {
        for (x = 0, i = 0; x < 320; x++) {
            c = fb[y * 320 + x];
            t = (c >> 1) << 3;
            line[i] = t;
            i++;
            t = (c >> 6) << 3;
            line[i] = t;
            i++;
            t = (c >> 11) << 3;
            line[i] = t;
            i++;
        }
        y--;
        func_8010D728(fd, line, 0x3C0);
    }
    func_8010D5FC(fd);
    D_801EC7A8 = 0;
    func_80155AE4(D_80108B40);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80180A80/func_80181DC8.s")

void func_80181FC4(PathNode *node) {
    node->flags |= 2;
    if (node->unk34 != NULL) {
        func_80181FC4(node->unk34);
    }
    if (node->unk38 != NULL) {
        func_80181FC4(node->unk38);
    }
}

void func_80182018(Actor *actor) {
    PathNode *node;

    func_8015CB44();
    if (actor->unkC8 != NULL) {
        node = actor->unkC8->unk0C;
        node->flags |= 2;
        if (node->unk34 != NULL) {
            func_80181FC4(node->unk34);
        }
        if (node->unk38 != NULL) {
            func_80181FC4(node->unk38);
        }
    }
    func_8015C840(actor);
}
