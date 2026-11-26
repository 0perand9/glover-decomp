#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"


typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04[10];
    /* 0x2C */ s32 unk2C[10];
    /* 0x54 */ s32 unk54[10];
    /* 0x7C */ u8  pad7C[0x4];
    /* 0x80 */ u8  unk80;
    /* 0x81 */ u8  pad81[0x1E];
    /* 0x9F */ u8  unk9F;
} Foo;

extern Foo D_802972A0[10];


/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_801802E0(void);

void func_801802E0(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        D_802972A0[i].unk00 = 0;
        for (j = 0; j < 10; j++) {
            D_802972A0[i].unk04[j] = 0;
            D_802972A0[i].unk2C[j] = 0;
            D_802972A0[i].unk54[j] = 0;
        }
        D_802972A0[i].unk80 = 0;
        D_802972A0[i].unk9F = 0;
    }
}
