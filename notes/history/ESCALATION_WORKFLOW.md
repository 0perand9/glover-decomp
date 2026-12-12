# Model-escalation reversing workflow

Set up 2026-10-31. A tiered dispatch layered on top of the driver/worktree
workflow already documented in `HANDOFF.md` ("The workflow"). The point is to
spend the cheapest model that can make progress and escalate only what it
genuinely exhausts.

## The tiers

| tier | who | model | job |
|---|---|---|---|
| 1 | the driver session | Opus 4.8 | light recon on fresh segments: identity, structure, boundaries, rodata run. Then hand off or queue. |
| 2 | deep-dive agents | Opus 4.8 | own one TU in an isolated worktree; carve/match as many functions as possible. |
| 3 | crack-tier agents | Opus 5.5 | ONLY functions tier 2 has genuinely exhausted — the documented near-misses. |
| 4 | — | — | anything tier 3 can't crack: saved to the queue, NOT ground on. Handled later. |

The escalation gate (tier 2 → 3) is a judgement, not a score threshold: a
function moves up only when a tier-2 agent has diagnosed *why* it is blocked
(a scheduler/allocator decision, a pool-ownership question, a spelling narrowed
but unlandable) and cannot resolve it. A near-miss with no diagnosis is not
ready to escalate — it goes back to tier 2.

## The model-routing constraint (verified 2026-10-31, do not re-derive)

The ordinary **Agent tool cannot produce an Opus 5.5 subagent.** Its `model`
field only accepts `opus`/`sonnet`/`haiku`/`fable`, and `"opus"` resolves to the
driver session's own Opus (4.8). Probed both ways — a no-model agent and a
`model:"opus"` agent both reported `claude-opus-4-8`.

- **Tier 2 (4.8):** ordinary Agent tool, `subagent_type: general-purpose`,
  `isolation: "worktree"`, NO `model` param (inherits the 4.8 driver). This also
  satisfies the standing agent rule.
- **Tier 3 (5.5):** the ONLY mechanism that reaches 5.5 from inside a session is
  a background **Workflow** `agent(prompt, { model: 'claude-opus-5-5',
  isolation: 'worktree' })`. Verified: that agent reported `claude-opus-5-5`.
  (This is why the project's prior "Opus 5.5 helper" was a separate
  human-set session — see `notes/history/func_8016A058/HANDOFF.md`.)

## Dispatch brief (both tiers) — the setup every agent needs

Each agent runs in its own worktree checked out at `main`. Gitignored files are
missing, so the agent must, as its FIRST step:

```
PRIMARY=/path/to/glover
ln -sfn "$PRIMARY/baserom.z64" baserom.z64
ln -sfn "$PRIMARY/tools/sn272"  tools/sn272
ls -l baserom.z64 tools/sn272          # BOTH must resolve, or STOP and report
nix-shell "$PRIMARY/shell.nix" --run \
    'make PYTHON=/path/to/venv/bin/python split'
```

- **Own split, own worktree.** Never symlink the primary's `asm/`; the first
  re-split would pull the rug from under every other agent (`HANDOFF.md`, "Do
  not re-split the shared tree while agents are live").
- **Absolute PYTHON** — the Makefile default `../.venv/bin/python` resolves to
  `/tmp/.venv` inside a worktree.
- **The driver must NOT re-split the primary `asm/` while agents are live.**
- **Commits contain only** `src/*.c`, `glover.yaml`, `Makefile`,
  `linker_scripts/hardcoded_syms.txt`, `linker_scripts/symbol_addrs.txt`.
- **Both contract rules stated in full** (`HANDOFF.md`, "The contract"): byte
  -exact or it stays a pragma; and byte-exact is necessary but not sufficient —
  no uninitialised reads, dead branches, allocator/cse levers, scalar-as-array,
  or constant pre-loads. Check candidates against matching siblings.
- **"Commit whatever is byte-exact before you stop."**
- **Standing rule:** every landed function ships extensive what + why-it's
  -byte-correct comments.

## The queue

- Tier-3 feed and tier-4 parked work live in `notes/history/nearmiss/` — one file per
  function, header stating score, exact remaining diff, what was ruled out, and
  the diagnosis. A tier-2 agent that exhausts a function writes it here.
- Before grinding a near-miss, tier 3 must check it is not already landed or in
  `HANDOFF.md` "Closed questions — do not re-litigate"; the near-miss list in
  `HANDOFF.md` item 3 is partly stale (several have since landed).

## First wave (2026-10-31)

- **Tier 2 (5 agents):** fresh game TUs with settled boundaries and no existing
  near-miss files — `code_801A8E30`, `code_801AE510`, `code_80179810`,
  `code_80197360`, `code_8019A990`.
- **Tier 3 (2 agents):** `func_8014E9F4` (inline 203/206) and `func_80147260`
  (85/87) — small, well-documented gaps, not in the closed list.
</content>
</invoke>
