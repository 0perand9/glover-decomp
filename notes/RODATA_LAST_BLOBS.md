# The last .rodata blobs of C objects (2026-12-09)

Eight `rodata` subsegments that held a C object's `$Revision:` pair and/or
literals its code reached through `extern D_...` labels. Each object now
emits its pair from two `#ident` lines at the head of its file and writes its
literals in place; cc1's pool order (first use, function order) reproduced
every run without reordering anything. Verified from a clean split after
each object, objcheck re-saved after each verify.

| blob | was | owner | what is left |
|---|---|---|---|
| main_rdata_r8pre | 0x80100C30, the pair of run 8 | code_8011AB30 | nothing |
| main_rdata1b_r18 | 0x80105BA0, pair + 7 literals | code_80139D70 (-O0): "CRASHED" format, func_8013A284's 1.0f/127.0f/127.0f, func_8013A6B0's three 1.0f | nothing |
| main_rdata2pre + main_rdata2a | 0x80105CCC..0x80105D84 | code_80139D70's tail ("GRAPHICS", "main", "Main", floats, li.d doubles at 4 mod 8) to 0x80105D54; code_8013FBC0's pair at 0x80105D60 | `main_rdata2a`: the 12-byte build stamp at 0x80105D54 |
| main_rdata2a1 | 0x801060F0, all of run 21 | code_80145680 (-O0) | `main_rdata2a1z` (bin): 3 bytes of unzeroed fill and code_80147000's stamp, 0x80106151..0x80106160 |
| main_rdata2a1b | 0x801065F4, stamp + run 24's head | code_8014F400: pair + func_8014F510's 24 strings | `main_rdata2a1b`: the 12-byte stamp at 0x801065F4 |
| main_rdata2a2 | 0x80106890, run 25's head | code_80150110: pair, "OFTC%d", eight level names | nothing |
| main_rdata2c | 0x80106D60, run 25's tail | code_80150110: 13 strings of func_80151FD0..func_80155AE4 | `main_rdata2c` (bin): 5 bytes of unzeroed fill, 0x80106E9B..0x80106EA0 |
| main_rdata2c_r32 | 0x80108960, all of run 32 | code_8017F25C (-O0, now `--pad-rodata16` for its 4 zero bytes) | nothing |

The three leftovers are not any compiler's output: the 12-byte build stamps
sit under a pair and are unreferenced, and the two `bin`s start off a word
boundary behind a string's NUL with a non-zero first byte, so no `.align`
can produce them.

Removed with the blobs: 22 `extern u8 D_...[]` string declarations from
include/variables.h, the file-local externs, hardcoded_syms.txt's
D_8010613C/44, D_80105D34/3C and D_80105CF4/CFC/D04, and symbol_addrs.txt's
`force_not_migration` for the run-8 pair.

No shift test moved these literals: no literal changed address and
shift_test.sh pads .data/.bss only. Every reference to them is now a
compiler-written relocation against its own `$LC` label, so none is a
number.
