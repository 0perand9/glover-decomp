# The RSP microcode (2026-12-09)

Four RSP programs are linked into the main segment. All four are now built
from armips source in `src/rsp/`, byte-for-byte; none of them was ever C.

| name (SDK symbol prefix) | what | text (vram, bytes) | data (vram, bytes) |
|---|---|---|---|
| `rspboot` | the SDK's RSP boot loader | 0x8011C720, 0xD0 | none |
| `gspF3DEX_fifo` | F3DEX 1.21, FIFO output | 0x801BC710, 0x1430 | 0x801F2640, 0x800 |
| `gspSprite2D` | Sprite2D, SDK microcode release 2.0H, XBUS output | 0x801BDB40, 0xEA0 | 0x801F2E40, 0x800 |
| `aspMain` | the SDK's audio microcode (libaudio's ABI) | 0x801BE9E0, 0xE20 | 0x801F3E00, 0x2C0 |

Not attributed: the one zero word at 0x801BC70C (alignment in front of the
first 16-aligned microcode; now the link's ALIGN(16), notes/LINKER_FILL.md),
and 0x7C0 zero bytes at 0x801F3640..0x801F3E00, between gspSprite2D's data
and aspMain's. No task, pointer or table reaches those bytes. Re-examined on
2026-12-10 (notes/LINKER_FILL.md, "The zero run"): 0x800 + 0x7C0 is exactly
the DMEM below the OSTask at 0xFC0, but gspF3DEX_fifo's image in the same
link is the fixed 0x800 and Sprite2D's code uses nothing an 0xFC0 image would
add, so they are still not shown to belong to either. They are the piece
`.unowned.801F3640` of src/sn/linker_debris.s.

## How each was identified

### Extents: the OSTasks

Every extent comes from a task the game builds, and the size of each piece
from where the next begins:

* `func_8013A018` (`src/code_80139D70.c`) fills the graphics task.
  `ucode_boot` = 0x8011C720 with size 0x8011C7F0 - 0x8011C720 (rspboot);
  `ucode` = 0x801BC710 and `ucode_data` = 0x801F2640 in the normal path,
  0x801BDB40 / 0x801F2E40 when its second argument is set. Every graphics
  task gets `ucode_data_size` 0x800 (same file, the task initialisation
  loop), which is where gspSprite2D's data ends.
* `func_801C3198` (`src/code_801C2C10.c`, IDO) fills the audio task:
  `ucode` = 0x801BE9E0, `ucode_data` = 0x801F3E00. Its `ucode_data_size` is
  the SDK's usual 0x800 too, but the data that is aspMain's ends at
  0x801F40C0, where `code_801BF800`'s handler table begins (glover.yaml).
* rspboot DMAs 0xF80 bytes (`addi $3,$zero,0xF7F`) of the task's `ucode` to
  IMEM 0x080, so every microcode's resident image runs from IMEM 0x080.
  `gspSprite2D` (0xEA0) and `aspMain` (0xE20) fit entirely; F3DEX does not.

### gspF3DEX_fifo: F3DEX 1.21

* Its data holds "RSP Gfx ucode F3DEX         1.21 Yoshitaka Yasumoto
  Nintendo." at 0x801F28F0 (DMEM 0x2B0).
* DMEM 0x000 is its overlay table, `{u32 text offset, u16 size-1, u16 IMEM
  address}` x5, which the init code relocates by the task's `ucode` address
  (`lw $5,0x10($1)` and four `add`/`sw`): the resident image 0x000..0xF80 at
  IMEM 0x080, overlay 0 0xF80..0x1008 at IMEM 0x000, overlays 1, 2 and 3
  (0x1008, 0x1228, 0x13C0) all at IMEM 0x720. The resident image's own
  0x720 code is two stubs (`ori $30,$zero,0x10` / `0x18`, then the overlay
  loader) that load overlay 1 or 2 over themselves; its 0x848..0x940 is zero.
* FIFO, not XBUS or DRAM: `init` reads the task's `output_buff` and
  `output_buff_size` (a FIFO's start and end, DRAM addresses), writes 1
  (clear XBUS) to DPC_STATUS, sets DPC_START/DPC_END to a DRAM address from
  them, and DMAs its command buffer out with SP_WR_LEN before moving
  DPC_END. That is the `.fifo` variant; the game's task passes a FIFO
  buffer and its end pointer in exactly those fields.
* So the SDK name is `gspF3DEX_fifo` (`gspF3DEX_fifoTextStart` ...).

### gspSprite2D: not a 3D microcode

Its data carries "RSP SW Version: 2.0H, 02-12-97" and the "SGI U64 GFX SW
TEAM" credit, the Fast3D family's strings, so the string alone does not say
which family member it is. The command tables do:

* Command classes at DMEM 0x0BC (by the top two bits): DMA commands, a
  do-nothing class, immediates, RDP passthrough, as in every F3D-family
  microcode. DMA commands are dispatched through DMEM 0x0C4 + 2*cmd,
  immediates through 0x074 + 2*(cmd & 0x7F).
* G_TRI1, G_LINE3D (0xB5), G_MTX, G_VTX and G_MOVEMEM all go to the command
  loop: it draws no triangles or lines and transforms no vertices. So it is
  neither Fast3D nor Line3D.
* 0xBE stores w0's two low bytes and w1's two halves at +0x18/+0x19 and
  +0x14/+0x16 of the 0x7E0 workspace, where every DMA command's payload is
  loaded first: flip x/y and scale x/y, `G_SPRITE2D_SCALEFLIP`
  (G_IMMFIRST-1). 0xBD takes a position from w1 and starts by testing the
  loaded sprite's image type at +0x0E against 2 (G_IM_FMT_CI, which needs a
  TLUT): `G_SPRITE2D_DRAW` (G_IMMFIRST-2). `G_SPRITE2D_BASE` (DMA command 9)
  is the plain payload load, so its table slot is the loop.
* XBUS, not FIFO: it writes 2 (set XBUS) to DPC_STATUS and gives DPC_START
  DMEM addresses (0x1000, then its buffer at 0x9E0). It ignores the FIFO
  fields the game also fills in. The SDK's plain `gspSprite2D` is that
  variant, hence the name.

The game uses it for the second branch of `func_8013A018` only.

### aspMain

* mupen64plus-rsp-hle (public source, `hle.c`) identifies audio microcode by
  its data: word 0 = 1, word +0x30 = 0xF0000F00, then +0x28. Ours has
  0x00000001, 0xF0000F00 and 0x1E24138C, which that table lists as "audio
  ABI (most common)", the ABI of the SDK's `aspMain` that libaudio's
  `alAudioFrame` writes (n_aspMain is the other ABI's, used with n_audio;
  this game links libaudio).
* Its command table, DMEM 0x010..0x030, has the sixteen entries of
  libaudio's `abi.h` (A_SPNOOP 0 ... A_SETLOOP 15); entry 0 is the command
  loop.

### rspboot

The task's `ucode_boot` in both tasks; 0xD0 bytes. It loads the task's
microcode text (0xF80 bytes) to IMEM 0x080, its data (`ucode_data_size`) to
DMEM 0, honours OS_TASK_DP_WAIT, stops with `break` if signal 0 (yield) is
already raised, and jumps to IMEM 0x080.

### Hashes

For comparison with SDK release files by anyone who has them. None was
downloaded or compared here.

| piece | sha1 | crc32 |
|---|---|---|
| rspboot text | 9a9289d6ccdbe1ba0577ad77c0704ccf3565d31c | 53FD1AB3 |
| gspF3DEX_fifo text | 102e94c67e4b8ccfea29bf3be4160a1607ab81ed | FC0D16C1 |
| gspF3DEX_fifo data | 4f3f2403d422cbd1651b32c53dcf13c1757e5282 | 85D611D3 |
| gspSprite2D text | bb7b46fa2e55e6982e3e087212243ac8da8fa27d | 63572D4F |
| gspSprite2D data | 11f7b9ed7af75286986d9507944f0bbb718deab4 | 2858839D |
| aspMain text | 21e05bb9b4b3611e0cc2374c3ad6cc26adf2b385 | 0EFBCDE7 |
| aspMain data | 41dde0cb13c346f64b3aa429195741438f3a5292 | E49504B8 |

GLideN64's microcode table was checked and has nothing to say: it detects
"RSP SW Version: 2.0" by string and treats it as Fast3D.

## How it is built

* `src/rsp/<name>.s` is armips source (`.rsp`). It opens `TEXT_BIN` and
  `DATA_BIN`, which the Makefile passes with `-strequ`, and writes the IMEM
  image and the DMEM image. rspboot writes an empty data image.
* A wrapper made in the Makefile `.incbin`s both into `build/rsp/<name>.o`,
  `.text` and `.data`, and defines `<name>TextStart`, `<name>TextEnd`,
  `<name>DataStart`, `<name>DataEnd` (the data pair only when there is data).
* glover.yaml places the objects with splat `o` segments: the text where
  `main1f2` and `main_asmblob_8011C720` were, the `.data` at the
  `main_data_r50z` band. splat's linker script lists each object's `.text`
  only at its text position and its `.data` only at its data entry, so the
  two halves land apart as they do in the ROM.
* `linker_scripts/symbol_addrs.txt` names the start addresses
  (`defined:True`, so splat does not emit them as linker-script
  assignments, which ld would let override the objects' own symbols). Ends
  are not listed there: each coincides with the next object's start, two of
  them with C functions (`func_8011C7F0`, `func_801BF800`).
* `notes/reconcile/objcheck.py` resolves names from `linker_scripts/*.txt`;
  for `rspbootTextEnd`, which only the object defines, it now reads the
  address of names defined by `build/rsp/*.o` from the linked ELF. Nothing
  else changed in how it resolves, and all 182 objects still match the
  baseline.
* `armips` comes from nixpkgs (shell.nix).

## The source

`tools/rspdis.py baserom.z64 <name>` generates each file; `--check`
assembles all four and compares with the ROM (all identical). The decoder is
the tool's own. Regenerating overwrites `src/rsp/`, so hand edits to the
source should move into the tool's tables (names, blocks) instead.

Conventions:

* Text labels are SP addresses: the resident image starts at 0x04001080, so
  `j` and `jal` assemble to the ROM's 26-bit targets. Labels show IMEM
  0x1000-based addresses (`L_1738`, `func_1FD4`). An overlay's labels carry
  its name (`ovl1_L_1760`), because overlays 1-3 all run at 0x1720.
* Branches and jumps that cross blocks resolve to the block that holds the
  target, own block first, then the resident image.
* General registers are numbered (`$1` ... `$31`; the RSP has no calling
  convention), COP0 registers by name (`sp_status`, `dpc_end`, ...),
  vector elements as armips writes them (`$v3[2h]`, `$v1[1q]`, `$v2[5]`).
  Two encodings armips cannot spell are never needed here: the
  two-operand `jalr` (armips swaps the operands; only `jalr $30` occurs) and
  a branch in a delay slot. The tool falls back to `.word` for either, and
  for any word it does not decode; the current files contain none in text.
* Data is `.word`/`.halfword`, `.ascii` for strings and `.fill` for zero
  runs, with the DMEM offset of each line. Jump tables are `.halfword`
  references to their handlers' labels.

Names given (everything else is `L_xxxx` / `func_xxxx`):

* From the dispatch tables (`names_for()`): `next_command` (the command
  loop head, which checks for a yield and fetches the next command; every
  unused slot points at it), `dispatch_dma`, `dispatch_immediate`,
  `rdp_passthrough`, and `cmd_G_*` for the F3D-family command numbers that
  are the same in every F3D GBI (0xB3, 0xB4, 0xB6-0xBF; DMA 1, 3, 4, 6),
  `cmd_G_SPRITE2D_*` for Sprite2D's two, and `cmd_A_*` for aspMain's
  sixteen. A name is given only where exactly one command lands on a handler.
* By reading the code: `init` (the resident image's first jump), the DMA
  helpers (`dma_start`, `dma_read`, `dma_write`, `dma_wait`,
  `dma_segmented`), and rspboot's `load_text`, `load_data`, `check_yield`.

Level 3 (naming the rest of the command handlers, clipping, lighting) is not
done.

## Coverage

`tools/progress.py` counts `build/rsp/*.o` as original assembly (owner ruling
of 2026-12-09, third set): a category of its own, out of the second figure's
denominator, as are libultra's `.s` objects and SN's exception code.
