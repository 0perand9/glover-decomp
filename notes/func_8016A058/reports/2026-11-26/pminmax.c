/* pminmax.c -- where the store of `S.m = MIN(expr, k)` lands, and how the
 * MIN(MAX(lo, x), hi) clamp test is evaluated, as a function of what the macro
 * operand is.  Compile with ./cc.sh pminmax.c and read out/pminmax/p.s.
 *   f1  operand reads a global member   -> la before the test, ONE store after the join
 *   f2  global copied to a local first  -> a store in each arm (the MEM is the cond's target)
 *   f3  clamp, operand reads memory     -> 3 tests (x<lo, x<hi, x<lo again), one store
 *   f4  clamp, operand is a local       -> la before the tests; the first test exits straight to the store
 *   f5  k / clamp                       -> the division is distributed into the arms
 */
typedef float f32; typedef int s32; typedef short s16; typedef double f64;
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
extern struct { s32 pad; s32 a; s32 pad2[2]; s16 b; f32 y; } S;
extern struct { f32 e; f32 *p; } G;
extern f32 K;
void f1(void) { S.a = MIN(G.e * 60.0f + 60.0f, 220.0f); }
void f2(void) { f32 e = G.e; S.a = MIN(e * 60.0f + 60.0f, 220.0f); }
void f3(void) { S.b = MIN(MAX(10.0f, G.e * 200.0f - 50.0f), 200.0f); }
void f4(void) { f32 v = G.e * 200.0f - 50.0f; S.b = MIN(MAX(10.0f, v), 200.0f); }
void f5(void) { S.y = (f32)(K * 84.0 / 0.05 / MIN(MAX(*G.p, 10.0f), 15.0)); }
