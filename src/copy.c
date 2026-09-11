/* Byte copy loop at vram 0x801CB2D0.
 *
 * Recovered by matching against the original: GCC 2.7.2.3 at -O2 reproduces
 * these 13 instructions exactly. The loop is written with post-increment
 * pointers and a separate counter because that is what produces the original's
 * register allocation and instruction order -- an index-based loop compiles to
 * a different sequence.
 */

typedef unsigned char u8;

void func_801CB2D0(u8 *src, u8 *dst, int n) {
    int i;

    for (i = 0; i < n; i++) {
        *dst++ = *src++;
    }
}
