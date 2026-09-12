#!/usr/bin/env python3
"""What does gcc 2.7's sched1 (`sched.c`) actually do?

Three incompatible models of sched1 were written into tools/MATCHING_GUIDE.md,
and two functions were closed using the first one:

  (1) priority = longest dependency path to the END of the block, so a load
      feeding nearby stores outranks a load whose value is only live-out.
  (2) sched1 runs backwards; priority() is depth from the block START with
      `cost - 1`, so unit-latency insns all get priority 1 and nothing moves;
      ties go to INSN_LUID.
  (3) priority() walks LOG_LINKS (depth from the block START);
      rank_for_schedule breaks ties with INSN_LUID(y) - INSN_LUID(x), a stable
      descending sort, so generation order is preserved and there is no freedom.

None of the three is the algorithm.  The ground truth is gcc-2.7.2.x sched.c:

  priority(insn)        walks LOG_LINKS (= the insns INSN depends on), so it is
                        the longest path from the block START, with each edge
                        weighted `insn_cost(producer) - 1`.  max_priority starts
                        at 1, so the floor is 1.  On MIPS ADJUST_COST forces
                        anti/output edges to weight 0, and insn_cost is the
                        producer's function-unit READY-DELAY: load 3, xfer 2,
                        fcmp 3, fadd 4, fmul 7/8, store 1, plain arith 1.
                        So `cost-1` is NOT always 0 -- a load contributes +2.

  schedule_block        schedules BACKWARDS: the first insn taken off the ready
                        list becomes the LAST insn of the block.  An insn is
                        ready when every insn that depends on it is scheduled
                        (INSN_REF_COUNT hits 0).

  rank_for_schedule     compares, in this order:
                          a. INSN_PRIORITY, descending;
                          b. dependence class w.r.t. last_scheduled_insn,
                             descending -- class 3 (independent, or latency 1)
                             beats class 1 (last_scheduled_insn truly depends on
                             it with latency > 1).  Class 2 (anti/output) is
                             unreachable on MIPS because ADJUST_COST zeroes it;
                          c. INSN_LUID, descending -> highest LUID scheduled
                             first -> emitted last -> generation order kept.

  adjust_priority       THE PART ALL THREE MODELS MISSED.  Called from
                        schedule_insn on every insn at the moment it becomes
                        ready, while reload_completed == 0 (i.e. sched1 only).
                        REG_DEAD notes are gone by then, so it always lands in
                        `case 0:` and reduces to:
                            if (birthing_insn_p (PATTERN (prev)))
                                INSN_PRIORITY (prev) = max_priority;
                        and max_priority was just set to the LAUNCH_PRIORITY
                        (0x7f000001) of the insn being scheduled.  So a birthing
                        insn jumps to the head of the ready list and is taken
                        immediately -- i.e. planted as late as possible, right
                        in front of its first consumer.
                        birthing_insn_p is true for `(set (reg R) ...)` when R
                        is live at that point AND reg_n_sets[R] == 1.

  sched2 (post-reload)  birthing_insn_p returns 0 outright, so no boost.  Its
                        INSN_LUIDs are sched1's OUTPUT order, which is why the
                        two passes compose.

The cases below are chosen so the three models disagree.  Run from anywhere.
"""
import os, os.path, subprocess, tempfile

W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CC1 = os.path.join(W, "tools", "sn272", "cc1-sn0001")

HDR = """typedef float f32;
extern f32 A, B, C, D, E;
extern f32 *P, *Q, *R;
extern void f(void);
extern void g(f32, f32);
extern f32 h(f32);
"""


def build(src, flags="-O2 -G0"):
    d = tempfile.mkdtemp()
    cf = os.path.join(d, "v.c")
    open(cf, "w").write(HDR + src)
    s = os.path.join(d, "v.s")
    r = subprocess.run([CC1, cf, "-o", s, "-quiet"] + flags.split(),
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(s):
        return ["CC1 FAIL " + (r.stderr or "").strip()[:200]]
    out = []
    for ln in open(s):
        t = ln.strip()
        if t.startswith(("l.s", "s.s", "lw", "sw", "jal", "add.s", "mul.s",
                         "addu", "subu", "and", "or", "xor", "sll", "nor")):
            out.append("\t".join(t.split()))
    return out


CASES = []

# ---------------------------------------------------------------- case 1
# Two loads whose pseudos are only live-OUT of the block (their sole in-block
# consumer is the anti-dependence from the following call), plus one load that
# feeds three stores inside the block.  Source order is a, b, then c.
#
#   model (1) predicts C first  (c has the longest path to the block end)
#   model (2) predicts A, B, C  (unit latency everywhere -> no movement)
#   model (3) predicts A, B, C  (LUID tie-break preserves generation order)
CASES.append((
    "1  live-out loads vs a load feeding in-block stores",
    """
void probe(int n) {
    f32 a, b; int i;
    a = A;
    b = B;
    P[0] = C; P[1] = C; P[2] = C;
    f();
    for (i = 0; i < n; i++) { Q[i] = a; R[i] = b; }
}
""",
    "expect  C, A, B   -- refutes (2) and (3): sched1 reorders against "
    "generation order"))

# ---------------------------------------------------------------- case 2
# THE DISCRIMINATOR.  Byte-for-byte the same block as case 1, the same
# dependence graph and the same statement order.  The only change is a SECOND,
# later assignment to a and b, far outside this block.  That cannot change any
# dependence in the block, and it cannot change any INSN_LUID inside it -- so
# models (1), (2) and (3) all predict the case-1 answer, unchanged.
#
# It flips the order, because reg_n_sets[a] becomes 2, birthing_insn_p goes
# false, and the two loads lose the LAUNCH_PRIORITY promotion that had been
# pulling them past the three stores.
CASES.append((
    "2  same block, but a and b are assigned a second time later",
    """
void probe(int n) {
    f32 a, b; int i;
    a = A;
    b = B;
    P[0] = C; P[1] = C; P[2] = C;
    f();
    for (i = 0; i < n; i++) { Q[i] = a; R[i] = b; }
    a = D;
    b = E;
    for (i = 0; i < n; i++) { R[i] = a; Q[i] = b; }
}
""",
    "expect  A, B, C   -- only adjust_priority/birthing_insn_p explains this"))

# ---------------------------------------------------------------- case 3
# The dependence-class test, in isolation.  All three loads end up boosted to
# LAUNCH_PRIORITY at the same moment, so priority cannot separate them and the
# CLASS test decides: the insn that last_scheduled_insn does NOT depend on
# (with latency > 1) is preferred, i.e. taken first, i.e. emitted last.
# Model (3) says the LUID tie-break runs here and keeps source order; it does
# not, because the class test runs first.
CASES.append((
    "3  class test: last_scheduled_insn's own producers are deferred",
    """
void probe(void) {
    f32 a, b;
    a = A;
    b = B;
    P[0] = b; P[1] = b; P[2] = b;
    f();
    g(a, b);
}
""",
    "expect  B before A  -- the class test, not LUID, picks the order"))

# ---------------------------------------------------------------- case 4
# Direction of priority().  `t` is three edges deep from the block start
# (load -> mul -> add), `u` is a bare load.  priority() measures depth from the
# START, so the deep insn has the HIGH priority, is taken off the ready list
# first, and -- because schedule_block emits backwards -- lands LAST.
# If priority were the path to the END of the block (model 1) the bare load,
# which has the whole rest of the block behind it, would outrank the chain.
CASES.append((
    "4  a deep chain sinks to the end of the block, a bare load floats up",
    """
void probe(void) {
    f32 t, u;
    t = A * B + C;
    u = D;
    P[0] = u;
    P[1] = t;
}
""",
    "the chain's tail is emitted last; the independent load is hoisted"))

# ---------------------------------------------------------------- case 5
# The part of model (2) that IS right: with every insn at unit latency and no
# birthing promotion in play, priority is 1 everywhere and the LUID tie-break
# leaves the block exactly as generated.
CASES.append((
    "5  all-unit-latency block: priority 1 everywhere, nothing moves",
    """
void probe(int *p, int x, int y) {
    p[0] = x + y;
    p[1] = x - y;
    p[2] = x ^ y;
    p[3] = x | y;
}
""",
    "source order survives the compute/store pairs -- but note the last pair "
    "still interleaves, because the birthing promotion is independent of "
    "latency and fires even here"))


def main():
    if not os.path.exists(CC1):
        raise SystemExit("missing " + CC1 + " (symlink tools/sn272)")
    for name, src, note in CASES:
        print("=" * 72)
        print("case", name)
        print("     ", note)
        for ln in build(src):
            print("      ", ln)
    print("=" * 72)
    print("""
Reading the raw scheduler trace is far better than reading the asm:

    cc1-sn0001 x.i -o x.s -quiet -O2 -G0 -da

writes x.i.sched, whose header is schedule_block's full trace -- per-insn
`priority = N, ref_count = M`, then one `ready list at T-k: ...` line per
scheduling step showing the list before and after rank_for_schedule.  T-1 is
the LAST insn of the emitted block and T-max is the first.  A priority printed
as 7f000001 is LAUNCH_PRIORITY, i.e. adjust_priority promoted a birthing insn;
7ffffxxx is TAIL_PRIORITY - i, i.e. an insn pinned at the block end.
x.i.sched2 has the same trace for the post-reload pass, where no promotion
happens and the LUIDs are sched1's output order.
""")


if __name__ == "__main__":
    main()
