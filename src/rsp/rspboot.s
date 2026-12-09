; rspboot -- RSP microcode, generated from the ROM by tools/rspdis.py.
; notes/MICROCODE.md has what it is and how it was identified.
; text 0xD0 bytes at vram 0x8011C720; no data.
; armips writes TEXT_BIN and DATA_BIN (see the Makefile).

.rsp

.create TEXT_BIN, 0

; resident image: text 0x0000..0x00D0, runs at IMEM 0x1000
.headersize 0x04001000 - orga()
    j init
    addi $1, $zero, 0xFC0
load_text:
    lw $2, 0x10($1)
    addi $3, $zero, 0xF7F
    addi $7, $zero, 0x1080
    mtc0 $7, sp_mem_addr
    mtc0 $2, sp_dram_addr
    mtc0 $3, sp_rd_len
L_1020:
    mfc0 $4, sp_dma_busy
    bnez $4, L_1020
    nop
    jal check_yield
    nop
    jr $7
    mtc0 $zero, sp_semaphore
check_yield:
    mfc0 $8, sp_status
    andi $8, $8, 0x80
    bnez $8, L_1050
    nop
    jr $31
L_1050:
    mtc0 $zero, sp_semaphore
    ori $8, $zero, 0x5200
    mtc0 $8, sp_status
    break 0
    nop
init:
    lw $2, 0x4($1)
    andi $2, $2, 0x2
    beqz $2, load_data
    nop
    jal check_yield
    nop
    mfc0 $2, dpc_status
    andi $2, $2, 0x100
    bgtz $2, check_yield
    nop
load_data:
    lw $2, 0x18($1)
    lw $3, 0x1C($1)
    addi $3, $3, -0x1
L_1098:
    mfc0 $30, sp_dma_full
    bnez $30, L_1098
    nop
    mtc0 $zero, sp_mem_addr
    mtc0 $2, sp_dram_addr
    mtc0 $3, sp_rd_len
L_10B0:
    mfc0 $4, sp_dma_busy
    bnez $4, L_10B0
    nop
    jal check_yield
    nop
    j load_text
    nop
    nop
.close

.create DATA_BIN, 0
.close
