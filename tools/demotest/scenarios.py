"""The scenarios: how each run gets from power-on to what it exercises.

A scenario is a list of steps run in order from power-on, one VI (vertical
interrupt, 1/60 s) at a time. The game runs a frame every second VI.

  ("sample", n)           sample every n VIs from here on (default 4)
  ("wait", n)             run n VIs
  ("until", expr, limit)  run until expr is true; fail after limit VIs
  ("press", buttons, n)   hold buttons for n VIs, then release them
  ("poke", expr_addr, fmt, value)
                          write a value into RAM (struct format, big-endian)
  ("play", file)          replay an input stream (tools/demotest/inputs/)

Expressions are Python, over these helpers (names resolve through the
build's own ELF and notes/names/*.tsv, so they follow renames and moves):

  s8/u8/s16/u16/s32/u32/f32(symbol, offset=0)   read RAM
  sym(symbol)                                   the symbol's address
  mode(), level(), menu(), demo(), frames()     gGameState.mode/.level,
                                                gMenuState, gDemoMode, gModeFrames

Buttons are names from retro.py's N64_* (A B Z START L R DUP DDOWN DLEFT
DRIGHT CUP CDOWN CLEFT CRIGHT), joined with '+'.

Every scenario starts with BOOT: the logos, then the presentation (level
0x2B, which plays recorded demo 43 through padReadDemo), then the title
level 0x2C with "PRESS START". The game's own attract cycle, from the title
menu (front-end state 1) with no input: 600 menu ticks idle -> state 7,
titleDemoStart, demo sDemoIndex (0..4 = levels 10, 16, 20, 25, 30, each
replaying its recorded input; 5 = the fly-through), back to the title.
"""

BOOT = [
    ("sample", 4),
    ("until", "mode() == 4 and level() == 0x2C", 4000),   # the presentation (demo 43) has run
    ("wait", 120),
]

TO_MENU = BOOT + [
    ("press", "START", 6),
    ("until", "mode() == 1 and menu() == 1", 1500),         # the title menu
    ("until", "s32('gMenuReady') == 1 and s32('gMenuFadeDone') == 1", 1500),   # settled, takes input
    ("wait", 30),
]

END_OF_DEMO = [
    ("until", "demo() == 2 and mode() == 4", 3000),         # titleDemoStart has run
    ("until", "demo() == 0", 8000),                         # padReadDemo ended it
    ("until", "mode() == 1", 600),                          # back in the front end
    ("wait", 30),
]


def attract_demo(index):
    """The title's demo `index`, by its own attract path: sDemoIndex set to
    the demo wanted and the idle countdown shortened to 30 menu ticks (the
    only two writes); titleDemoStart, stNewLevel, loadRecord and padReadDemo
    then run as in the game."""
    return TO_MENU + [
        ("poke", "sym('sDemoIndex')", ">B", index),
        ("poke", "sym('sTitleIdleTimer')", ">i", 30),
    ] + END_OF_DEMO


def level_record(level, hold=None):
    """Recorded demo `level` in its level, by the developers' own route: the
    title's hidden "level select" item (shown with gCheatsOn bit 23), the
    level select (game mode 2) with its cursor on the level, and gDemoMode 2
    (what the title's debug button toggles), so stNewLevel loads the level's
    record and padReadDemo replays it to its end. A record that never ends
    (its first frame is -1: 00 and 24) is run for `hold` VIs."""
    steps = TO_MENU + [
        ("poke", "sym('gCheatsOn')", ">I", "u32('gCheatsOn') | 0x800000"),
        ("press", "DUP", 6),
        ("wait", 20),
        ("press", "A", 6),
        ("until", "mode() == 2", 1500),                     # the level select
        ("until", "s16('gGameState', 0xC) == 0", 3000),     # faded in
        ("wait", 30),
        ("poke", "sym('sLevelSelectCursor')", ">i", level),
        ("wait", 10),
        ("poke", "sym('gDemoMode')", ">i", 2),
        ("press", "A", 6),
        ("until", "mode() == 4 and level() == %d and frames() > 10" % level, 2500),
    ]
    if hold:
        return steps + [("wait", hold)]
    return steps + [
        ("until", "demo() == 0", 12000),                    # padReadDemo ended it
        ("wait", 120),
    ]


SCENARIOS = {
    # power-on to the title: logos, the presentation (record 43), PRESS START
    "boot": BOOT + [("wait", 200)],
    # the title menu, left alone until the attract cycle starts its first demo
    "attract": TO_MENU + [("until", "demo() == 2 and mode() == 4", 2000), ("wait", 300)],
    # the five recorded attract demos and the fly-through
    "demo-10": attract_demo(0),
    "demo-16": attract_demo(1),
    "demo-20": attract_demo(2),
    "demo-25": attract_demo(3),
    "demo-30": attract_demo(4),
    "flythru": TO_MENU + [
        ("poke", "sym('sDemoIndex')", ">B", 5),
        ("poke", "sym('sTitleIdleTimer')", ">i", 30),
        ("until", "mode() == 4 and level() == 0x2C", 3000),
        ("wait", 2400),
    ],
    # a scripted input stream (inputs/practice.txt) in the practice level:
    # the analogue stick, jumps, the ball, which the recorded demos (buttons
    # only) do not reach
    "practice": TO_MENU + [
        ("press", "DDOWN", 6),
        ("wait", 20),
        ("press", "A", 6),
        ("until", "mode() == 4 and level() == 9 and frames() > 10", 3000),
        ("until", "s16('gGameState', 0xC) == 0", 1000),
        ("play", "practice.txt"),
        ("wait", 60),
    ],
}

# Recorded demos 0..41 that the attract cycle does not play, each in its own
# level through the level select. 31 of them are one placeholder record
# (frames 44..333; the same 172 bytes); 15, 35, 39 and 41 are their own.
ATTRACT_LEVELS = (10, 16, 20, 25, 30)
# Records that never reach their end: 00 and 24 start with the end mark (-1),
# which padReadDemo never matches; in level 26 gModeFrames steps over the
# placeholder's frame 229 between two reads (a slow frame), so the record
# stalls there with B + D-up held. These run for 1500 VIs.
HOLD = (0, 24, 26)
for _lv in range(42):
    if _lv not in ATTRACT_LEVELS:
        SCENARIOS["rec-%02d" % _lv] = level_record(_lv, hold=1500 if _lv in HOLD else None)

QUICK = ["boot", "demo-16", "practice"]
