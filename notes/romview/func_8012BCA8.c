extern volatile u8  D_801E7584;
extern volatile s32 D_80201004;
extern volatile s32 D_802004E0;
extern volatile s16 D_801EAB24;   // 0x801F0000 - 0x54DC
extern volatile s32 D_801EC7F0;   // 0x801F0000 - 0x3810
extern volatile u8  D_801EC748;   // 0x801F0000 - 0x38B8
extern volatile s32 D_8028FB7C;   // 0x80290000 - 0x0484
extern u32 D_80101938[];

s32 func_8012BCA8(void) {
    s32 ret = 1;

    func_80155A44(D_80101938);
    func_80145680(0);

    D_801E7584 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;

    func_8011FD80();
    D_801EAB24 = 6;

    func_8011F9F4();
    D_801EC7F0 = 2;

    func_8011FF40(0x2B);
    func_80177A14(0x3B);
    func_8014D548();

    D_801EC748 = ret;
    D_8028FB7C = 0;

    return ret;
}