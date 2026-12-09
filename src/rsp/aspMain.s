; aspMain -- RSP microcode, generated from the ROM by tools/rspdis.py.
; notes/MICROCODE.md has what it is and how it was identified.
; text 0xE20 bytes at vram 0x801BE9E0, data 0x2C0 bytes at 0x801F3E00.
; armips writes TEXT_BIN and DATA_BIN (see the Makefile).

.rsp

.create TEXT_BIN, 0

; resident image: text 0x0000..0x0E20, runs at IMEM 0x1080
.headersize 0x04001080 - orga()
    addi $24, $zero, 0x360
    addi $23, $zero, 0xF90
    lw $28, 0x30($1)
    lw $27, 0x34($1)
    mfc0 $5, dpc_status
    andi $4, $5, 0x1
    beqz $4, L_10B4
    andi $4, $5, 0x100
    beqz $4, L_10B4
    nop
L_10A8:
    mfc0 $4, dpc_status
    andi $4, $4, 0x100
    bgtz $4, L_10A8
L_10B4:
    nop
    jal func_1150
    nop
    addi $2, $zero, 0xF
    addi $1, $zero, 0x320
L_10C8:
    sw $zero, 0x0($1)
    bgtz $2, L_10C8
    addi $2, $2, -0x1
L_10D4:
    mfc0 $2, sp_dma_busy
    bnez $2, L_10D4
    addi $29, $zero, 0x380
    mtc0 $zero, sp_semaphore
L_10E4:
    lw $26, 0x0($29)
    lw $25, 0x4($29)
    srl $1, $26, 23
    andi $1, $1, 0xFE
    addi $28, $28, 0x8
    addi $27, $27, -0x8
    addi $29, $29, 0x8
    addi $30, $30, -0x8
    add $2, $zero, $1
    lh $2, 0x10($2)
    jr $2
    nop
    break 0
cmd_A_SPNOOP:
    bgtz $30, L_10E4
    nop
    blez $27, L_1138
    nop
    jal func_1150
    nop
    j L_10D4
    nop
L_1138:
    ori $1, $zero, 0x4000
    mtc0 $1, sp_status
    break 0
    nop
L_1148:
    b L_1148
    nop
func_1150:
    addi $5, $31, 0x0
    add $2, $zero, $28
    addi $3, $27, 0x0
    addi $4, $3, -0x140
    blez $4, L_116C
    addi $1, $zero, 0x380
    addi $3, $zero, 0x140
L_116C:
    addi $30, $3, 0x0
    jal dma_read
    addi $3, $3, -0x1
    addi $29, $zero, 0x380
    jr $5
    nop
dma_read:
    mfc0 $4, sp_semaphore
    bnez $4, dma_read
    nop
L_1190:
    mfc0 $4, sp_dma_full
    bnez $4, L_1190
    nop
    mtc0 $1, sp_mem_addr
    mtc0 $2, sp_dram_addr
    mtc0 $3, sp_rd_len
    jr $31
    nop
dma_write:
    mfc0 $4, sp_semaphore
    bnez $4, dma_write
    nop
L_11BC:
    mfc0 $4, sp_dma_full
    bnez $4, L_11BC
    nop
    mtc0 $1, sp_mem_addr
    mtc0 $2, sp_dram_addr
    mtc0 $3, sp_wr_len
    jr $31
    nop
cmd_A_CLEARBUFF:
    andi $3, $25, 0xFFFF
    beqz $3, cmd_A_SPNOOP
    addi $4, $zero, 0x5C0
    andi $2, $26, 0xFFFF
    add $2, $2, $4
    vxor $v1, $v1, $v1
    addi $3, $3, -0x10
L_11F8:
    sdv $v1[0], 0x0($2)
    sdv $v1[0], 0x8($2)
    addi $2, $2, 0x10
    bgtz $3, L_11F8
    addi $3, $3, -0x10
    j cmd_A_SPNOOP
    nop
cmd_A_LOADBUFF:
    lhu $3, 0x4($24)
    beqz $3, cmd_A_SPNOOP
    sll $2, $25, 8
    srl $2, $2, 8
    srl $4, $25, 24
    sll $4, $4, 2
    lw $5, 0x320($4)
    add $2, $2, $5
    lhu $1, 0x0($24)
    jal dma_read
    addi $3, $3, -0x1
L_1240:
    mfc0 $1, sp_dma_busy
    bnez $1, L_1240
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_SAVEBUFF:
    lhu $3, 0x4($24)
    beqz $3, cmd_A_SPNOOP
    sll $2, $25, 8
    srl $2, $2, 8
    srl $4, $25, 24
    sll $4, $4, 2
    lw $5, 0x320($4)
    add $2, $2, $5
    lhu $1, 0x2($24)
    jal dma_write
    addi $3, $3, -0x1
L_1280:
    mfc0 $1, sp_dma_busy
    bnez $1, L_1280
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_LOADADPCM:
    sll $2, $25, 8
    srl $2, $2, 8
    srl $4, $25, 24
    sll $4, $4, 2
    lw $5, 0x320($4)
    add $2, $2, $5
    addi $1, $zero, 0x4C0
    andi $3, $26, 0xFFFF
    jal dma_read
    addi $3, $3, -0x1
L_12BC:
    mfc0 $1, sp_dma_busy
    bnez $1, L_12BC
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_SEGMENT:
    sll $3, $25, 8
    srl $3, $3, 8
    srl $2, $25, 24
    sll $2, $2, 2
    add $4, $zero, $2
    j cmd_A_SPNOOP
    sw $3, 0x320($4)
cmd_A_SETBUFF:
    addi $1, $26, 0x5C0
    srl $2, $25, 16
    addi $2, $2, 0x5C0
    srl $4, $26, 16
    andi $4, $4, 0x8
    bgtz $4, L_1318
    addi $3, $25, 0x5C0
    sh $1, 0x0($24)
    sh $2, 0x2($24)
    j cmd_A_SPNOOP
    sh $25, 0x4($24)
L_1318:
    sh $3, 0xE($24)
    sh $1, 0xA($24)
    j cmd_A_SPNOOP
    sh $2, 0xC($24)
cmd_A_SETVOL:
    srl $2, $26, 16
    andi $1, $2, 0x8
    beqz $1, L_1344
    andi $1, $2, 0x4
    sh $26, 0x1C($24)
    j cmd_A_SPNOOP
    sh $25, 0x1E($24)
L_1344:
    beqz $1, L_1364
    andi $1, $2, 0x2
    beqz $1, L_135C
    nop
    j cmd_A_SPNOOP
    sh $26, 0x6($24)
L_135C:
    j cmd_A_SPNOOP
    sh $26, 0x8($24)
L_1364:
    beqz $1, L_137C
    srl $1, $25, 16
    sh $26, 0x10($24)
    sh $1, 0x12($24)
    j cmd_A_SPNOOP
    sh $25, 0x14($24)
L_137C:
    sh $26, 0x16($24)
    sh $1, 0x18($24)
    j cmd_A_SPNOOP
    sh $25, 0x1A($24)
cmd_A_INTERLEAVE:
    lhu $1, 0x4($24)
    lhu $4, 0x2($24)
    beqz $1, cmd_A_SPNOOP
    andi $3, $25, 0xFFFF
    addi $3, $3, 0x5C0
    srl $2, $25, 16
    addi $2, $2, 0x5C0
L_13A8:
    lqv $v1[0], 0x0($2)
    lqv $v2[0], 0x0($3)
    ssv $v1[0], 0x0($4)
    ssv $v2[0], 0x2($4)
    ssv $v1[2], 0x4($4)
    ssv $v2[2], 0x6($4)
    ssv $v1[4], 0x8($4)
    ssv $v2[4], 0xA($4)
    ssv $v1[6], 0xC($4)
    ssv $v2[6], 0xE($4)
    ssv $v1[8], 0x10($4)
    ssv $v2[8], 0x12($4)
    ssv $v1[10], 0x14($4)
    ssv $v2[10], 0x16($4)
    ssv $v1[12], 0x18($4)
    ssv $v2[12], 0x1A($4)
    ssv $v1[14], 0x1C($4)
    ssv $v2[14], 0x1E($4)
    addi $1, $1, -0x10
    addi $2, $2, 0x10
    addi $3, $3, 0x10
    bgtz $1, L_13A8
    addi $4, $4, 0x20
    j cmd_A_SPNOOP
    nop
cmd_A_DMEMMOVE:
    andi $1, $25, 0xFFFF
    beqz $1, cmd_A_SPNOOP
    andi $2, $26, 0xFFFF
    addi $2, $2, 0x5C0
    srl $3, $25, 16
    addi $3, $3, 0x5C0
L_1424:
    ldv $v1[0], 0x0($2)
    ldv $v2[0], 0x8($2)
    addi $1, $1, -0x10
    addi $2, $2, 0x10
    sdv $v1[0], 0x0($3)
    sdv $v2[0], 0x8($3)
    bgtz $1, L_1424
    addi $3, $3, 0x10
    j cmd_A_SPNOOP
    nop
cmd_A_SETLOOP:
    sll $1, $25, 8
    srl $1, $1, 8
    srl $3, $25, 24
    sll $3, $3, 2
    lw $2, 0x320($3)
    add $1, $1, $2
    sw $1, 0x10($24)
    j cmd_A_SPNOOP
    nop
cmd_A_ADPCM:
    lqv $v31[0], 0x0($zero)
    vxor $v27, $v27, $v27
    lhu $21, 0x0($24)
    vxor $v25, $v25, $v25
    vxor $v24, $v24, $v24
    addi $20, $21, 0x1
    lhu $19, 0x2($24)
    vxor $v13, $v13, $v13
    vxor $v14, $v14, $v14
    lhu $18, 0x4($24)
    vxor $v15, $v15, $v15
    lui $1, 0xFF
    vxor $v16, $v16, $v16
    ori $1, $1, 0xFFFF
    vxor $v17, $v17, $v17
    and $17, $25, $1
    vxor $v18, $v18, $v18
    srl $2, $25, 24
    vxor $v19, $v19, $v19
    sll $2, $2, 2
    lw $3, 0x320($2)
    add $17, $17, $3
    sqv $v27[0], 0x0($19)
    sqv $v27[0], 0x10($19)
    srl $1, $26, 16
    andi $1, $1, 0x1
    bgtz $1, L_150C
    srl $1, $26, 16
    andi $1, $1, 0x2
    beq $zero, $1, L_14F0
    addi $2, $17, 0x0
    lw $2, 0x10($24)
L_14F0:
    addi $1, $19, 0x0
    jal dma_read
    addi $3, $zero, 0x1F
L_14FC:
    mfc0 $5, sp_dma_busy
    bnez $5, L_14FC
    nop
    mtc0 $zero, sp_semaphore
L_150C:
    addi $16, $zero, 0x30
    addi $15, $zero, 0x4C0
    ldv $v25[0], 0x0($16)
    ldv $v24[8], 0x0($16)
    ldv $v23[0], 0x8($16)
    ldv $v23[8], 0x8($16)
    lqv $v27[0], 0x10($19)
    addi $19, $19, 0x20
    beqz $18, L_16E8
    ldv $v1[0], 0x0($20)
    lbu $1, 0x0($21)
    andi $11, $1, 0xF
    sll $11, $11, 5
    vand $v3, $v25, $v1[0]
    add $13, $11, $15
    vand $v4, $v24, $v1[1]
    srl $14, $1, 4
    vand $v5, $v25, $v1[2]
    addi $2, $zero, 0xC
    vand $v6, $v24, $v1[3]
    sub $14, $2, $14
    addi $2, $14, -0x1
    addi $3, $zero, 0x1
    sll $3, $3, 15
    srlv $4, $3, $2
    mtc2 $4, $v22[0]
    lqv $v21[0], 0x0($13)
    lqv $v20[0], 0x10($13)
    addi $13, $13, -0x2
    lrv $v19[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v18[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v17[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v16[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v15[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v14[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v13[0], 0x20($13)
L_15B4:
    addi $20, $20, 0x9
    vmudn $v30, $v3, $v23
    addi $21, $21, 0x9
    vmadn $v30, $v4, $v23
    ldv $v1[0], 0x0($20)
    vmudn $v29, $v5, $v23
    lbu $1, 0x0($21)
    vmadn $v29, $v6, $v23
    blez $14, L_15E4
    andi $11, $1, 0xF
    vmudm $v30, $v30, $v22[0]
    vmudm $v29, $v29, $v22[0]
L_15E4:
    sll $11, $11, 5
    vand $v3, $v25, $v1[0]
    add $13, $11, $15
    vand $v4, $v24, $v1[1]
    vand $v5, $v25, $v1[2]
    vand $v6, $v24, $v1[3]
    srl $14, $1, 4
    vmudh $v2, $v21, $v27[6]
    addi $2, $zero, 0xC
    vmadh $v2, $v20, $v27[7]
    sub $14, $2, $14
    vmadh $v2, $v19, $v30[0]
    addi $2, $14, -0x1
    vmadh $v2, $v18, $v30[1]
    addi $3, $zero, 0x1
    vmadh $v2, $v17, $v30[2]
    sll $3, $3, 15
    vmadh $v2, $v16, $v30[3]
    srlv $4, $3, $2
    vmadh $v28, $v15, $v30[4]
    mtc2 $4, $v22[0]
    vmadh $v2, $v14, $v30[5]
    vmadh $v2, $v13, $v30[6]
    vmadh $v2, $v30, $v31[5]
    vsar $v26, $v7, $v28[1]
    vsar $v28, $v7, $v28[0]
    vmudn $v2, $v26, $v31[4]
    vmadh $v28, $v28, $v31[4]
    vmudh $v2, $v19, $v29[0]
    addi $12, $13, -0x2
    vmadh $v2, $v18, $v29[1]
    lrv $v19[0], 0x20($12)
    vmadh $v2, $v17, $v29[2]
    addi $12, $12, -0x2
    vmadh $v2, $v16, $v29[3]
    lrv $v18[0], 0x20($12)
    vmadh $v2, $v15, $v29[4]
    addi $12, $12, -0x2
    vmadh $v2, $v14, $v29[5]
    lrv $v17[0], 0x20($12)
    vmadh $v2, $v13, $v29[6]
    addi $12, $12, -0x2
    vmadh $v2, $v29, $v31[5]
    lrv $v16[0], 0x20($12)
    vmadh $v2, $v21, $v28[6]
    addi $12, $12, -0x2
    vmadh $v2, $v20, $v28[7]
    lrv $v15[0], 0x20($12)
    vsar $v26, $v7, $v27[1]
    addi $12, $12, -0x2
    vsar $v27, $v7, $v27[0]
    lrv $v14[0], 0x20($12)
    addi $12, $12, -0x2
    lrv $v13[0], 0x20($12)
    lqv $v21[0], 0x0($13)
    vmudn $v2, $v26, $v31[4]
    lqv $v20[0], 0x10($13)
    vmadh $v27, $v27, $v31[4]
    addi $18, $18, -0x20
    sdv $v28[0], 0x0($19)
    sdv $v28[8], 0x8($19)
    sdv $v27[0], 0x10($19)
    sdv $v27[8], 0x18($19)
    bgtz $18, L_15B4
    addi $19, $19, 0x20
L_16E8:
    addi $1, $19, -0x20
    addi $2, $17, 0x0
    jal dma_write
    addi $3, $zero, 0x1F
L_16F8:
    mfc0 $5, sp_dma_busy
    bnez $5, L_16F8
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_POLEF:
    lqv $v31[0], 0x0($zero)
    vxor $v28, $v28, $v28
    lhu $21, 0x0($24)
    vxor $v17, $v17, $v17
    lhu $20, 0x2($24)
    vxor $v18, $v18, $v18
    lhu $19, 0x4($24)
    vxor $v19, $v19, $v19
    beqz $19, L_1874
    andi $14, $26, 0xFFFF
    mtc2 $14, $v31[10]
    sll $14, $14, 2
    mtc2 $14, $v16[0]
    lui $1, 0xFF
    vxor $v20, $v20, $v20
    ori $1, $1, 0xFFFF
    vxor $v21, $v21, $v21
    and $18, $25, $1
    vxor $v22, $v22, $v22
    srl $2, $25, 24
    vxor $v23, $v23, $v23
    sll $2, $2, 2
    lw $3, 0x320($2)
    add $18, $18, $3
    slv $v28[0], 0x0($23)
    srl $1, $26, 16
    andi $1, $1, 0x1
    bgtz $1, L_17A0
    nop
    addi $1, $23, 0x0
    addi $2, $18, 0x0
    jal dma_read
    addi $3, $zero, 0x7
L_1790:
    mfc0 $5, sp_dma_busy
    bnez $5, L_1790
    nop
    mtc0 $zero, sp_semaphore
L_17A0:
    addi $13, $zero, 0x4C0
    addi $1, $zero, 0x4
    mtc2 $1, $v14[0]
    lqv $v24[0], 0x10($13)
    vmudm $v16, $v24, $v16[0]
    ldv $v28[8], 0x0($23)
    sqv $v16[0], 0x10($13)
    lqv $v25[0], 0x0($13)
    addi $13, $13, -0x2
    lrv $v23[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v22[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v21[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v20[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v19[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v18[0], 0x20($13)
    addi $13, $13, -0x2
    lrv $v17[0], 0x20($13)
    ldv $v30[0], 0x0($21)
    ldv $v30[8], 0x8($21)
L_1800:
    vmudh $v16, $v25, $v28[6]
    addi $21, $21, 0x10
    vmadh $v16, $v24, $v28[7]
    addi $19, $19, -0x10
    vmadh $v16, $v23, $v30[0]
    vmadh $v16, $v22, $v30[1]
    vmadh $v16, $v21, $v30[2]
    vmadh $v16, $v20, $v30[3]
    vmadh $v28, $v19, $v30[4]
    vmadh $v16, $v18, $v30[5]
    vmadh $v16, $v17, $v30[6]
    vmadh $v16, $v30, $v31[5]
    ldv $v30[0], 0x0($21)
    vsar $v26, $v15, $v28[1]
    ldv $v30[8], 0x8($21)
    vsar $v28, $v15, $v28[0]
    vmudn $v16, $v26, $v14[0]
    vmadh $v28, $v28, $v14[0]
    sdv $v28[0], 0x0($20)
    sdv $v28[8], 0x8($20)
    bgtz $19, L_1800
    addi $20, $20, 0x10
    addi $1, $20, -0x8
    addi $2, $18, 0x0
    jal dma_write
    addi $3, $zero, 0x7
L_1868:
    mfc0 $5, sp_dma_busy
    bnez $5, L_1868
    nop
L_1874:
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_RESAMPLE:
    lh $8, 0x0($24)
    lh $19, 0x2($24)
    lh $18, 0x4($24)
    lui $4, 0xFF
    ori $4, $4, 0xFFFF
    and $2, $25, $4
    srl $5, $25, 24
    sll $5, $5, 2
    lw $6, 0x320($5)
    add $2, $2, $6
    addi $1, $23, 0x0
    sw $2, 0x40($23)
    addi $3, $zero, 0x1F
    srl $7, $26, 16
    andi $10, $7, 0x1
    bgtz $10, L_18DC
    nop
    jal dma_read
    nop
L_18C8:
    mfc0 $1, sp_dma_busy
    bnez $1, L_18C8
    nop
    j L_18E8
    mtc0 $zero, sp_semaphore
L_18DC:
    sh $zero, 0x8($23)
    vxor $v16, $v16, $v16
    sdv $v16[0], 0x0($23)
L_18E8:
    andi $10, $7, 0x2
    beqz $10, L_1908
    nop
    lh $11, 0xA($23)
    lqv $v3[0], 0x10($23)
    sdv $v3[0], -0x10($8)
    sdv $v3[8], -0x8($8)
    sub $8, $8, $11
L_1908:
    addi $8, $8, -0x8
    lsv $v23[14], 0x8($23)
    ldv $v16[0], 0x0($23)
    sdv $v16[0], 0x0($8)
    mtc2 $8, $v18[4]
    addi $10, $zero, 0xC0
    mtc2 $10, $v18[6]
    mtc2 $26, $v18[8]
    addi $10, $zero, 0x40
    mtc2 $10, $v18[10]
    addi $9, $zero, 0x40
    lqv $v31[0], 0x10($9)
    lqv $v25[0], 0x0($9)
    vsub $v25, $v25, $v31
    lqv $v30[0], 0x20($9)
    lqv $v29[0], 0x30($9)
    lqv $v28[0], 0x40($9)
    lqv $v27[0], 0x50($9)
    lqv $v26[0], 0x60($9)
    vsub $v25, $v25, $v31
    lqv $v24[0], 0x70($9)
    addi $21, $23, 0x20
    addi $20, $23, 0x30
    vxor $v22, $v22, $v22
    vmudm $v23, $v31, $v23[7]
    vmadm $v22, $v25, $v18[4]
    vmadn $v23, $v31, $v30[0]
    vmudn $v21, $v31, $v18[2]
    vmadn $v21, $v22, $v30[2]
    vmudl $v17, $v23, $v18[5]
    vmudn $v17, $v17, $v30[4]
    vmadn $v17, $v31, $v18[3]
    lqv $v25[0], 0x0($9)
    sqv $v21[0], 0x0($21)
    sqv $v17[0], 0x0($20)
    ssv $v23[7], 0x8($23)
    lh $17, 0x0($21)
    lh $9, 0x0($20)
    lh $13, 0x8($21)
    lh $5, 0x8($20)
    lh $16, 0x2($21)
    lh $8, 0x2($20)
    lh $12, 0xA($21)
    lh $4, 0xA($20)
    lh $15, 0x4($21)
    lh $7, 0x4($20)
    lh $11, 0xC($21)
    lh $3, 0xC($20)
    lh $14, 0x6($21)
    lh $6, 0x6($20)
    lh $10, 0xE($21)
    lh $2, 0xE($20)
L_19D8:
    ldv $v16[0], 0x0($17)
    vmudm $v23, $v31, $v23[7]
    ldv $v15[0], 0x0($9)
    vmadh $v23, $v31, $v22[7]
    ldv $v16[8], 0x0($13)
    vmadm $v22, $v25, $v18[4]
    ldv $v15[8], 0x0($5)
    vmadn $v23, $v31, $v30[0]
    ldv $v14[0], 0x0($16)
    vmudn $v21, $v31, $v18[2]
    ldv $v13[0], 0x0($8)
    vmadn $v21, $v22, $v30[2]
    ldv $v14[8], 0x0($12)
    vmudl $v17, $v23, $v18[5]
    ldv $v13[8], 0x0($4)
    ldv $v12[0], 0x0($15)
    ldv $v11[0], 0x0($7)
    ldv $v12[8], 0x0($11)
    vmudn $v17, $v17, $v30[4]
    ldv $v11[8], 0x0($3)
    ldv $v10[0], 0x0($14)
    ldv $v9[0], 0x0($6)
    vmadn $v17, $v31, $v18[3]
    ldv $v10[8], 0x0($10)
    vmulf $v8, $v16, $v15
    ldv $v9[8], 0x0($2)
    vmulf $v7, $v14, $v13
    sqv $v21[0], 0x0($21)
    vmulf $v6, $v12, $v11
    sqv $v17[0], 0x0($20)
    lh $17, 0x0($21)
    vmulf $v5, $v10, $v9
    lh $9, 0x0($20)
    vadd $v8, $v8, $v8[1q]
    lh $13, 0x8($21)
    vadd $v7, $v7, $v7[1q]
    lh $5, 0x8($20)
    vadd $v6, $v6, $v6[1q]
    lh $16, 0x2($21)
    vadd $v5, $v5, $v5[1q]
    lh $8, 0x2($20)
    vadd $v8, $v8, $v8[2h]
    lh $12, 0xA($21)
    vadd $v7, $v7, $v7[2h]
    lh $4, 0xA($20)
    vadd $v6, $v6, $v6[2h]
    lh $15, 0x4($21)
    vadd $v5, $v5, $v5[2h]
    lh $7, 0x4($20)
    vmudn $v4, $v29, $v8[0h]
    lh $11, 0xC($21)
    vmadn $v4, $v28, $v7[0h]
    lh $3, 0xC($20)
    vmadn $v4, $v27, $v6[0h]
    lh $14, 0x6($21)
    vmadn $v4, $v26, $v5[0h]
    lh $6, 0x6($20)
    lh $10, 0xE($21)
    addi $18, $18, -0x10
    sqv $v4[0], 0x0($19)
    blez $18, L_1AD8
    lh $2, 0xE($20)
    j L_19D8
    addi $19, $19, 0x10
L_1AD8:
    ssv $v23[0], 0x8($23)
    ldv $v16[0], 0x0($17)
    sdv $v16[0], 0x0($23)
    lh $6, 0x0($24)
    addi $17, $17, 0x8
    sub $5, $17, $6
    andi $4, $5, 0xF
    sub $17, $17, $4
    beqz $4, L_1B04
    addi $7, $zero, 0x10
    sub $4, $7, $4
L_1B04:
    sh $4, 0xA($23)
    ldv $v3[0], 0x0($17)
    ldv $v3[8], 0x8($17)
    sqv $v3[0], 0x10($23)
    lw $2, 0x40($23)
    addi $1, $23, 0x0
    jal dma_write
    addi $3, $zero, 0x1F
L_1B24:
    mfc0 $5, sp_dma_busy
    bnez $5, L_1B24
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_ENVMIXER:
    lui $4, 0xFF
    ori $4, $4, 0xFFFF
    and $2, $25, $4
    srl $5, $25, 24
    sll $5, $5, 2
    lw $6, 0x320($5)
    add $2, $2, $6
    addi $1, $23, 0x0
    addi $3, $zero, 0x4F
    vxor $v0, $v0, $v0
    addi $11, $zero, 0x40
    lqv $v31[0], 0x10($11)
    lqv $v10[0], 0x0($zero)
    srl $12, $26, 16
    andi $10, $12, 0x1
    beqz $10, L_1B84
    lqv $v24[0], 0x10($24)
    j L_1BB0
    nop
L_1B84:
    jal dma_read
    nop
L_1B8C:
    mfc0 $5, sp_dma_busy
    bnez $5, L_1B8C
    nop
    mtc0 $zero, sp_semaphore
    lqv $v20[0], 0x0($23)
    lqv $v21[0], 0x10($23)
    lqv $v18[0], 0x20($23)
    lqv $v19[0], 0x30($23)
    lqv $v24[0], 0x40($23)
L_1BB0:
    lh $13, 0x0($24)
    lh $19, 0x2($24)
    lh $18, 0xA($24)
    lh $17, 0xC($24)
    lh $16, 0xE($24)
    lh $14, 0x4($24)
    addi $15, $zero, 0x10
    mfc2 $21, $v24[2]
    mfc2 $20, $v24[8]
    andi $9, $12, 0x8
    bgtz $9, L_1BEC
    nop
    addi $17, $23, 0x50
    add $16, $zero, $17
    addi $15, $zero, 0x0
L_1BEC:
    beqz $10, L_1CF0
    lqv $v30[0], 0x70($11)
    lqv $v17[0], 0x0($13)
    lqv $v29[0], 0x0($19)
    lqv $v27[0], 0x0($17)
    vxor $v21, $v21, $v21
    lsv $v20[14], 0x6($24)
    vmudm $v23, $v20, $v24[2]
    vmadh $v22, $v20, $v24[1]
    vmadn $v23, $v31, $v0[0]
    vsubc $v23, $v23, $v21
    vsub $v22, $v22, $v20
    vmudl $v23, $v30, $v23[7]
    vmadn $v23, $v30, $v22[7]
    vmadm $v22, $v31, $v0[0]
    vmadm $v21, $v31, $v21[7]
    vmadh $v20, $v31, $v20[7]
    bgtz $21, L_1C44
    vmadn $v21, $v31, $v0[0]
    vge $v20, $v20, $v24[0]
    j L_1C48
    nop
L_1C44:
    vcl $v20, $v20, $v24[0]
L_1C48:
    vmulf $v16, $v20, $v24[6]
    vmulf $v15, $v20, $v24[7]
    vmulf $v29, $v29, $v10[6]
    vmacf $v29, $v17, $v16
    vmulf $v27, $v27, $v10[6]
    vmacf $v27, $v17, $v15
    sqv $v29[0], 0x0($19)
    sqv $v27[0], 0x0($17)
    lqv $v28[0], 0x0($18)
    lqv $v26[0], 0x0($16)
    vxor $v19, $v19, $v19
    lsv $v18[14], 0x8($24)
    vmudm $v23, $v18, $v24[5]
    vmadh $v22, $v18, $v24[4]
    vmadn $v23, $v31, $v0[0]
    vsubc $v23, $v23, $v19
    vsub $v22, $v22, $v18
    vmudl $v23, $v30, $v23[7]
    vmadn $v23, $v30, $v22[7]
    vmadm $v22, $v31, $v0[0]
    vmadm $v19, $v31, $v19[7]
    vmadh $v18, $v31, $v18[7]
    bgtz $20, L_1CB4
    vmadn $v19, $v31, $v0[0]
    vge $v18, $v18, $v24[3]
    j L_1CB8
    nop
L_1CB4:
    vcl $v18, $v18, $v24[3]
L_1CB8:
    vmulf $v16, $v18, $v24[6]
    vmulf $v15, $v18, $v24[7]
    vmulf $v28, $v28, $v10[6]
    vmacf $v28, $v17, $v16
    vmulf $v26, $v26, $v10[6]
    vmacf $v26, $v17, $v15
    sqv $v28[0], 0x0($18)
    sqv $v26[0], 0x0($16)
    addi $14, $14, -0x10
    addi $13, $13, 0x10
    addi $19, $19, 0x10
    addi $18, $18, 0x10
    add $17, $17, $15
    add $16, $16, $15
L_1CF0:
    vmudl $v23, $v21, $v24[2]
    vmadm $v23, $v20, $v24[2]
    vmadn $v23, $v21, $v24[1]
    vmadh $v20, $v20, $v24[1]
    vmadn $v21, $v31, $v0[0]
L_1D04:
    bgtz $21, L_1D30
    lqv $v17[0], 0x0($13)
    vge $v20, $v20, $v24[0]
    vmudl $v23, $v19, $v24[5]
    vmadm $v23, $v18, $v24[5]
    vmadn $v23, $v19, $v24[4]
    lqv $v29[0], 0x0($19)
    vmadh $v18, $v18, $v24[4]
    lqv $v27[0], 0x0($17)
    j L_1D50
    vmadn $v19, $v31, $v0[0]
L_1D30:
    vcl $v20, $v20, $v24[0]
    vmudl $v23, $v19, $v24[5]
    vmadm $v23, $v18, $v24[5]
    vmadn $v23, $v19, $v24[4]
    lqv $v29[0], 0x0($19)
    vmadh $v18, $v18, $v24[4]
    lqv $v27[0], 0x0($17)
    vmadn $v19, $v31, $v0[0]
L_1D50:
    vmulf $v16, $v20, $v24[6]
    sqv $v20[0], 0x0($23)
    vmulf $v15, $v20, $v24[7]
    sqv $v21[0], 0x10($23)
    vmulf $v29, $v29, $v10[6]
    vmacf $v29, $v17, $v16
    lqv $v28[0], 0x0($18)
    vmulf $v27, $v27, $v10[6]
    lqv $v26[0], 0x0($16)
    vmacf $v27, $v17, $v15
    bgtz $20, L_1DA0
    sqv $v29[0], 0x0($19)
    vge $v18, $v18, $v24[3]
    vmudl $v23, $v21, $v24[2]
    sqv $v27[0], 0x0($17)
    vmadm $v23, $v20, $v24[2]
    vmadn $v23, $v21, $v24[1]
    vmadh $v20, $v20, $v24[1]
    j L_1DBC
    vmadn $v21, $v31, $v0[0]
L_1DA0:
    vcl $v18, $v18, $v24[3]
    vmudl $v23, $v21, $v24[2]
    sqv $v27[0], 0x0($17)
    vmadm $v23, $v20, $v24[2]
    vmadn $v23, $v21, $v24[1]
    vmadh $v20, $v20, $v24[1]
    vmadn $v21, $v31, $v0[0]
L_1DBC:
    vmulf $v16, $v18, $v24[6]
    addi $14, $14, -0x10
    vmulf $v15, $v18, $v24[7]
    addi $19, $19, 0x10
    vmulf $v28, $v28, $v10[6]
    add $17, $17, $15
    vmacf $v28, $v17, $v16
    addi $13, $13, 0x10
    vmulf $v26, $v26, $v10[6]
    vmacf $v26, $v17, $v15
    sqv $v28[0], 0x0($18)
    addi $18, $18, 0x10
    blez $14, L_1DFC
    sqv $v26[0], 0x0($16)
    j L_1D04
    add $16, $16, $15
L_1DFC:
    sqv $v18[0], 0x20($23)
    sqv $v19[0], 0x30($23)
    sqv $v24[0], 0x40($23)
    jal dma_write
    addi $3, $zero, 0x4F
L_1E10:
    mfc0 $5, sp_dma_busy
    bnez $5, L_1E10
    nop
    j cmd_A_SPNOOP
    mtc0 $zero, sp_semaphore
cmd_A_MIXER:
    lqv $v31[0], 0x0($zero)
    lhu $18, 0x4($24)
    beqz $18, L_1E94
    nop
    andi $19, $25, 0xFFFF
    addi $19, $19, 0x5C0
    srl $20, $25, 16
    addi $20, $20, 0x5C0
    andi $17, $26, 0xFFFF
    mtc2 $17, $v30[0]
    lqv $v27[0], 0x0($19)
    lqv $v29[0], 0x0($20)
    lqv $v26[0], 0x10($19)
    lqv $v28[0], 0x10($20)
L_1E5C:
    vmulf $v27, $v27, $v31[6]
    addi $18, $18, -0x20
    vmacf $v27, $v29, $v30[0]
    addi $20, $20, 0x20
    sqv $v27[0], 0x0($19)
    vmulf $v26, $v26, $v31[6]
    lqv $v29[0], 0x0($20)
    vmacf $v26, $v28, $v30[0]
    lqv $v28[0], 0x10($20)
    sqv $v26[0], 0x10($19)
    addi $19, $19, 0x20
    lqv $v27[0], 0x0($19)
    bgtz $18, L_1E5C
    lqv $v26[0], 0x10($19)
L_1E94:
    j cmd_A_SPNOOP
    nop
    nop
.close

.create DATA_BIN, 0

.headersize 0x04000000 - orga()
    .word 0x00000001, 0x0002FFFF, 0x00200800, 0x7FFF4000  ; DMEM 0x000
; jump table: IMEM addresses of handlers
    .halfword cmd_A_SPNOOP  ; DMEM 0x010
    .halfword cmd_A_ADPCM  ; DMEM 0x012
    .halfword cmd_A_CLEARBUFF  ; DMEM 0x014
    .halfword cmd_A_ENVMIXER  ; DMEM 0x016
    .halfword cmd_A_LOADBUFF  ; DMEM 0x018
    .halfword cmd_A_RESAMPLE  ; DMEM 0x01A
    .halfword cmd_A_SAVEBUFF  ; DMEM 0x01C
    .halfword cmd_A_SEGMENT  ; DMEM 0x01E
    .halfword cmd_A_SETBUFF  ; DMEM 0x020
    .halfword cmd_A_SETVOL  ; DMEM 0x022
    .halfword cmd_A_DMEMMOVE  ; DMEM 0x024
    .halfword cmd_A_LOADADPCM  ; DMEM 0x026
    .halfword cmd_A_MIXER  ; DMEM 0x028
    .halfword cmd_A_INTERLEAVE  ; DMEM 0x02A
    .halfword cmd_A_POLEF  ; DMEM 0x02C
    .halfword cmd_A_SETLOOP  ; DMEM 0x02E
    .word 0xF0000F00, 0x00F0000F, 0x00010010, 0x01001000  ; DMEM 0x030
    .word 0x00020004, 0x00060008, 0x000A000C, 0x000E0010  ; DMEM 0x040
    .word 0x00010001, 0x00010001, 0x00010001, 0x00010001  ; DMEM 0x050
    .word 0x00000001, 0x00020004, 0x00080010, 0x01000200  ; DMEM 0x060
    .word 0x00010000, 0x00000000, 0x00010000, 0x00000000  ; DMEM 0x070
    .word 0x00000001, 0x00000000, 0x00000001, 0x00000000  ; DMEM 0x080
    .word 0x00000000, 0x00010000, 0x00000000, 0x00010000  ; DMEM 0x090
    .word 0x00000000, 0x00000001, 0x00000000, 0x00000001  ; DMEM 0x0A0
    .word 0x20004000, 0x60008000, 0xA000C000, 0xE000FFFF  ; DMEM 0x0B0
    .word 0x0C3966AD, 0x0D46FFDF, 0x0B396696, 0x0E5FFFD8  ; DMEM 0x0C0
    .word 0x0A446669, 0x0F83FFD0, 0x095A6626, 0x10B4FFC8  ; DMEM 0x0D0
    .word 0x087D65CD, 0x11F0FFBF, 0x07AB655E, 0x1338FFB6  ; DMEM 0x0E0
    .word 0x06E464D9, 0x148CFFAC, 0x0628643F, 0x15EBFFA1  ; DMEM 0x0F0
    .word 0x0577638F, 0x1756FF96, 0x04D162CB, 0x18CBFF8A  ; DMEM 0x100
    .word 0x043561F3, 0x1A4CFF7E, 0x03A46106, 0x1BD7FF71  ; DMEM 0x110
    .word 0x031C6007, 0x1D6CFF64, 0x029F5EF5, 0x1F0BFF56  ; DMEM 0x120
    .word 0x022A5DD0, 0x20B3FF48, 0x01BE5C9A, 0x2264FF3A  ; DMEM 0x130
    .word 0x015B5B53, 0x241EFF2C, 0x010159FC, 0x25E0FF1E  ; DMEM 0x140
    .word 0x00AE5896, 0x27A9FF10, 0x00635720, 0x297AFF02  ; DMEM 0x150
    .word 0x001F559D, 0x2B50FEF4, 0xFFE2540D, 0x2D2CFEE8  ; DMEM 0x160
    .word 0xFFAC5270, 0x2F0DFEDB, 0xFF7C50C7, 0x30F3FED0  ; DMEM 0x170
    .word 0xFF534F14, 0x32DCFEC6, 0xFF2E4D57, 0x34C8FEBD  ; DMEM 0x180
    .word 0xFF0F4B91, 0x36B6FEB6, 0xFEF549C2, 0x38A5FEB0  ; DMEM 0x190
    .word 0xFEDF47ED, 0x3A95FEAC, 0xFECE4611, 0x3C85FEAB  ; DMEM 0x1A0
    .word 0xFEC04430, 0x3E74FEAC, 0xFEB6424A, 0x4060FEAF  ; DMEM 0x1B0
    .word 0xFEAF4060, 0x424AFEB6, 0xFEAC3E74, 0x4430FEC0  ; DMEM 0x1C0
    .word 0xFEAB3C85, 0x4611FECE, 0xFEAC3A95, 0x47EDFEDF  ; DMEM 0x1D0
    .word 0xFEB038A5, 0x49C2FEF5, 0xFEB636B6, 0x4B91FF0F  ; DMEM 0x1E0
    .word 0xFEBD34C8, 0x4D57FF2E, 0xFEC632DC, 0x4F14FF53  ; DMEM 0x1F0
    .word 0xFED030F3, 0x50C7FF7C, 0xFEDB2F0D, 0x5270FFAC  ; DMEM 0x200
    .word 0xFEE82D2C, 0x540DFFE2, 0xFEF42B50, 0x559D001F  ; DMEM 0x210
    .word 0xFF02297A, 0x57200063, 0xFF1027A9, 0x589600AE  ; DMEM 0x220
    .word 0xFF1E25E0, 0x59FC0101, 0xFF2C241E, 0x5B53015B  ; DMEM 0x230
    .word 0xFF3A2264, 0x5C9A01BE, 0xFF4820B3, 0x5DD0022A  ; DMEM 0x240
    .word 0xFF561F0B, 0x5EF5029F, 0xFF641D6C, 0x6007031C  ; DMEM 0x250
    .word 0xFF711BD7, 0x610603A4, 0xFF7E1A4C, 0x61F30435  ; DMEM 0x260
    .word 0xFF8A18CB, 0x62CB04D1, 0xFF961756, 0x638F0577  ; DMEM 0x270
    .word 0xFFA115EB, 0x643F0628, 0xFFAC148C, 0x64D906E4  ; DMEM 0x280
    .word 0xFFB61338, 0x655E07AB, 0xFFBF11F0, 0x65CD087D  ; DMEM 0x290
    .word 0xFFC810B4, 0x6626095A, 0xFFD00F83, 0x66690A44  ; DMEM 0x2A0
    .word 0xFFD80E5F, 0x66960B39, 0xFFDF0D46, 0x66AD0C39  ; DMEM 0x2B0
.close
