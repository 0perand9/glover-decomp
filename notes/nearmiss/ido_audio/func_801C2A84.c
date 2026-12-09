void func_801C2A84(u32 *table, u32 base, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (table[i]) {
            table[i] += base;
        }
    }
}
