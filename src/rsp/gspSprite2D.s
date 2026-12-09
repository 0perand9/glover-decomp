; gspSprite2D -- RSP microcode, generated from the ROM by tools/rspdis.py.
; notes/MICROCODE.md has what it is and how it was identified.
; text 0xEA0 bytes at vram 0x801BDB40, data 0x800 bytes at 0x801F2E40.
; armips writes TEXT_BIN and DATA_BIN (see the Makefile).

.rsp

.create TEXT_BIN, 0

; resident image: text 0x0000..0x0EA0, runs at IMEM 0x1080
.headersize 0x04001080 - orga()
    addi $29, $zero, 0x110
    ori $2, $zero, 0x2800
    mtc0 $2, sp_status
    lqv $v31[0], 0x30($zero)
    lqv $v30[0], 0x40($zero)
    lw $4, 0xFC4($zero)
    andi $4, $4, 0x1
    bnez $4, L_126C
    nop
    lw $23, 0x28($1)
    lw $3, 0x2C($1)
    sw $zero, 0x18($29)
    sw $3, 0x30($29)
    addi $4, $zero, 0x2
    addi $23, $zero, 0x1000
    mtc0 $4, dpc_status
    mtc0 $23, dpc_start
    mtc0 $23, dpc_end
    lw $5, 0x10($1)
    lw $2, 0x8($zero)
    add $2, $2, $5
    sw $2, 0x8($zero)
    jal func_11B4
    addi $30, $zero, 0x8
    jal func_1190
    lw $26, 0x30($1)
    lw $2, 0x20($1)
    sw $2, 0x20($29)
    sw $2, 0x24($29)
    addi $2, $2, 0x280
    sw $2, 0x4C($29)
    lw $2, -0x8($zero)
    sw $2, 0x108($zero)
    jal dma_wait
    addi $27, $zero, 0x6A0
L_110C:
    lw $25, 0x0($27)
    lw $24, 0x4($27)
    srl $1, $25, 29
    andi $1, $1, 0x6
    addi $26, $26, 0x8
    addi $27, $27, 0x8
    addi $28, $28, -0x8
    bgtz $1, L_1148
    andi $18, $25, 0x1FF
    addi $22, $zero, 0x7E0
    jal dma_segmented
    add $19, $24, $zero
    add $20, $zero, $22
    jal dma_start
    addi $17, $zero, 0x0
L_1148:
    lh $2, 0xBC($1)
    jr $2
    srl $2, $25, 23
next_command:
    mfc0 $2, sp_status
    andi $2, $2, 0x80
    bnez $2, L_1234
    nop
L_1164:
    bgtz $28, L_110C
    nop
    j func_1190
    lh $31, 0x102($zero)
L_1174:
    nop
    jal dma_wait
    ori $2, $zero, 0x4000
    mtc0 $2, sp_status
    break 0
    nop
    addiu $zero, $zero, -0x4111
func_1190:
    addi $28, $zero, 0x140
    add $21, $zero, $31
    addi $20, $zero, 0x6A0
    add $19, $zero, $26
    addi $18, $zero, 0x13F
    jal dma_start
    addi $17, $zero, 0x0
    jr $21
    addi $27, $zero, 0x6A0
func_11B4:
    add $21, $zero, $31
    lw $19, 0x0($30)
    lh $18, 0x4($30)
    lh $20, 0x6($30)
    jal dma_start
    addi $17, $zero, 0x0
    jal dma_wait
    nop
    jr $21
dma_segmented:
    lw $11, 0xB8($zero)
    srl $12, $19, 22
    andi $12, $12, 0x3C
    and $19, $19, $11
    add $13, $zero, $12
    lw $12, 0x160($13)
    jr $31
    add $19, $19, $12
dma_start:
    mfc0 $11, sp_dma_full
    bnez $11, dma_start
    nop
    mtc0 $20, sp_mem_addr
    bgtz $17, L_1218
    mtc0 $19, sp_dram_addr
    jr $31
    mtc0 $18, sp_rd_len
L_1218:
    jr $31
    mtc0 $18, sp_wr_len
dma_wait:
    mfc0 $11, sp_dma_busy
    bnez $11, dma_wait
    nop
    jr $31
    nop
L_1234:
    ori $2, $zero, 0x1000
    sw $28, 0x8E4($zero)
    sw $27, 0x8E8($zero)
    sw $26, 0x8EC($zero)
    sw $23, 0x8F0($zero)
    lw $19, 0x108($zero)
    ori $20, $zero, 0x0
    ori $18, $zero, 0x8FF
    jal dma_start
    ori $17, $zero, 0x1
    jal dma_wait
    nop
    j L_1174
    mtc0 $2, sp_status
L_126C:
    jal func_11B4
    addi $30, $zero, 0x8
    lw $23, 0x8F0($zero)
    lw $28, 0x8E4($zero)
    lw $27, 0x8E8($zero)
    j next_command
    lw $26, 0x8EC($zero)
func_1288:
    addi $19, $zero, 0xDE0
    add $20, $23, $18
    sub $19, $19, $20
    bgez $19, L_12BC
    nop
L_129C:
    mfc0 $19, dpc_status
    andi $19, $19, 0x400
    bnez $19, L_129C
L_12A8:
    mfc0 $19, dpc_current
    addi $23, $zero, 0x9E0
    beq $19, $23, L_12A8
    nop
    mtc0 $23, dpc_start
L_12BC:
    mfc0 $19, dpc_current
    sub $20, $23, $19
    bgez $20, L_12D8
    add $20, $23, $18
    sub $19, $20, $19
    bgez $19, L_12BC
    nop
L_12D8:
    jr $31
    nop
func_12E0:
    jr $31
    mtc0 $23, dpc_end
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
dispatch_immediate:
    andi $2, $2, 0xFE
    lh $2, 0x74($2)
    jr $2
    lbu $1, -0x1($27)
cmd_G_SPRITE2D_SCALEFLIP:
    lbu $1, -0x6($27)
    lbu $2, -0x5($27)
    lhu $3, -0x4($27)
    lhu $4, -0x2($27)
    sb $1, 0x18($22)
    sb $2, 0x19($22)
    sh $3, 0x14($22)
    sh $4, 0x16($22)
    j next_command
    nop
cmd_G_SPRITE2D_DRAW:
    lhu $1, -0x4($27)
    lhu $2, -0x2($27)
    sh $1, 0x1A($22)
    sh $2, 0x1C($22)
    lb $8, 0xE($22)
    addi $8, $8, -0x2
    bnez $8, L_1368
    vxor $v0, $v0, $v0
    j L_13E0
    nop
L_1368:
    addi $8, $zero, 0x0
L_136C:
    jal func_1394
    nop
    jal func_14D0
    nop
    jal func_1790
    sh $zero, 0xDE6($zero)
    jal func_182C
    nop
    j L_1DA8
    nop
func_1394:
    sh $31, 0xDEA($zero)
    jal func_1288
    addi $18, $zero, 0x8
    lw $11, 0x8($29)
    addi $19, $zero, -0x1
    sll $19, $19, 16
    addi $19, $19, 0x3FFF
    and $19, $11, $19
    andi $8, $8, 0xFFFF
    or $11, $19, $8
    sw $11, 0x8($29)
    sw $11, 0x0($23)
    lw $8, 0xC($29)
    sw $8, 0x4($23)
    jal func_12E0
    addi $23, $23, 0x8
    lh $31, 0xDEA($zero)
    jr $31
    nop
L_13E0:
    jal func_1288
    addi $18, $zero, 0x30
    lb $8, 0xF($22)
    addi $8, $8, -0x1
    bnez $8, L_1400
    nop
    j L_1404
    addi $16, $zero, 0xFF
L_1400:
    addi $16, $zero, 0xF
L_1404:
    addi $8, $zero, 0xFD
    sb $8, 0x0($23)
    addi $8, $zero, 0x0
    ori $8, $8, 0x2
    sll $8, $8, 3
    sb $8, 0x1($23)
    addi $8, $zero, 0x0
    sh $8, 0x2($23)
    lw $19, 0x4($22)
    jal dma_segmented
    nop
    sw $19, 0x4($23)
    lh $31, 0xDEA($zero)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE8
    sll $8, $8, 24
    sw $8, 0x0($23)
    sw $zero, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF5
    sb $8, 0x0($23)
    addi $8, $zero, 0x100
    sll $8, $8, 8
    sw $8, 0x1($23)
    addi $8, $zero, 0x7
    sll $8, $8, 24
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE6
    sll $8, $8, 24
    sw $8, 0x0($23)
    sw $zero, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF0
    sll $8, $8, 24
    sw $8, 0x0($23)
    addi $8, $zero, 0x7
    sll $8, $8, 10
    or $8, $8, $16
    sll $8, $8, 14
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE7
    sll $8, $8, 24
    sw $8, 0x0($23)
    sw $zero, 0x4($23)
    addi $23, $23, 0x8
    jal func_12E0
    addi $8, $zero, -0x8000
    j L_136C
    nop
func_14D0:
    lh $1, 0x16($22)
    lh $6, 0x1C($22)
    andi $9, $6, 0x3
    lh $16, 0xA($22)
    lb $8, 0xF($22)
    addi $8, $8, -0x3
    bnez $8, L_151C
    addi $8, $16, -0x200
    blez $8, L_151C
    addi $8, $1, -0x400
    beqz $8, L_150C
    nop
    addi $16, $zero, 0x200
    j L_151C
    sh $16, 0xA($22)
L_150C:
    beqz $9, L_151C
    nop
    addi $9, $zero, 0x0
    andi $6, $6, 0xFFFC
L_151C:
    mtc2 $1, $v4[0]
    lh $8, 0x14($22)
    mtc2 $8, $v4[2]
    vxor $v3, $v3, $v3
    vrcph $v10[0], $v3[0]
    vrcpl $v11[0], $v4[0]
    vrcph $v10[0], $v3[1]
    vrcpl $v11[1], $v4[1]
    vrcph $v10[1], $v0[0]
    vmudn $v11, $v11, $v31[2]
    vmadh $v10, $v10, $v31[2]
    vmadn $v11, $v0, $v0[0]
    lqv $v1[0], 0x60($zero)
    vxor $v2, $v2, $v2
    vmudl $v13, $v11, $v4
    vmadm $v13, $v10, $v4
    vmadn $v13, $v11, $v3
    vmadh $v12, $v10, $v3
    vsubc $v13, $v2, $v13
    vsub $v12, $v1, $v12
    vmudl $v2, $v11, $v13
    vmadm $v1, $v10, $v13
    vmadn $v11, $v11, $v12
    vmadh $v10, $v10, $v12
    vadd $v3, $v0, $v10
    vadd $v4, $v0, $v11
    vmudl $v4, $v4, $v30[1]
    vmadm $v3, $v3, $v30[1]
    vmadn $v4, $v0, $v0[0]
    lh $8, 0xA($22)
    mtc2 $8, $v1[0]
    vmudn $v4, $v4, $v1[0]
    vmadh $v3, $v3, $v1[0]
    vmadn $v4, $v0, $v0[0]
    mfc2 $8, $v3[2]
    sh $8, 0xDE0($zero)
    lb $8, 0xE($22)
    addi $8, $8, -0x2
    beqz $8, L_15D0
    lb $8, 0xF($22)
    addi $8, $8, -0x3
    beqz $8, L_15D0
    nop
    j L_15D4
    addi $11, $zero, 0x200
L_15D0:
    addi $11, $zero, 0x100
L_15D4:
    lb $8, 0xF($22)
    bnez $8, L_160C
    nop
    addi $12, $16, 0x0
    sll $16, $16, 2
    andi $8, $12, 0x1
    sll $8, $8, 2
    add $16, $16, $8
    lh $8, 0x10($22)
    add $8, $8, $12
    andi $8, $8, 0x1
    sll $8, $8, 2
    j L_1624
    add $16, $16, $8
L_160C:
    addi $8, $8, -0x1
    beqz $8, L_1620
    nop
    j L_1624
    sll $16, $16, 4
L_1620:
    sll $16, $16, 3
L_1624:
    addi $16, $16, 0x3F
    srl $16, $16, 6
    mtc2 $16, $v15[0]
    vxor $v14, $v14, $v14
    vrcph $v3[0], $v14[0]
    vrcpl $v4[0], $v15[0]
    vrcph $v3[0], $v0[0]
    vmudn $v4, $v4, $v31[2]
    vmadh $v3, $v3, $v31[2]
    vmadn $v4, $v0, $v0[0]
    lqv $v1[0], 0x60($zero)
    vxor $v2, $v2, $v2
    vmudl $v13, $v4, $v15
    vmadm $v13, $v3, $v15
    vmadn $v13, $v4, $v14
    vmadh $v12, $v3, $v14
    vsubc $v13, $v2, $v13
    vsub $v12, $v1, $v12
    vmudl $v2, $v4, $v13
    vmadm $v1, $v3, $v13
    vmadn $v4, $v4, $v12
    vmadh $v3, $v3, $v12
    mtc2 $11, $v2[0]
    vmudl $v1, $v4, $v2[0]
    vmadm $v5, $v3, $v2[0]
    mfc2 $10, $v5[0]
    beqz $10, L_1698
    addi $8, $10, 0x0
    addi $8, $10, -0x1
L_1698:
    lh $14, 0xC($22)
    mtc2 $8, $v1[0]
    vrcp $v8[0], $v1[0]
    vrcph $v7[0], $v31[0]
    sll $8, $14, 1
    mtc2 $8, $v2[0]
    vmudl $v1, $v8, $v2[0]
    vmadm $v9, $v7, $v2[0]
    lb $12, 0xF($22)
    bnez $12, L_16CC
    addi $12, $zero, 0x0
    lh $12, 0x10($22)
    andi $12, $12, 0x1
L_16CC:
    lb $8, 0x18($22)
    beqz $8, L_16E4
    addi $8, $12, 0x0
    lh $12, 0xA($22)
    addi $12, $12, -0x1
    add $8, $8, $12
L_16E4:
    sll $8, $8, 5
    sh $8, 0xDE2($zero)
    lh $12, 0x1A($22)
    bgtz $12, L_174C
    nop
    lh $8, 0xDE0($zero)
    add $8, $8, $12
    sh $8, 0xDE0($zero)
    lb $8, 0x18($22)
    beqz $8, L_1714
    nop
    sub $12, $zero, $12
L_1714:
    mtc2 $12, $v1[0]
    lh $12, 0x14($22)
    mtc2 $12, $v2[0]
    vmudh $v2, $v1, $v2[0]
    vsar $v2, $v1, $v2[0]
    vsar $v12, $v1, $v2[1]
    vmudl $v12, $v12, $v31[7]
    vmadm $v2, $v2, $v31[7]
    vmadn $v12, $v0, $v0[0]
    mfc2 $12, $v12[0]
    lh $8, 0xDE2($zero)
    sub $8, $8, $12
    sh $8, 0xDE2($zero)
    sh $zero, 0x1A($22)
L_174C:
    addi $8, $zero, 0xFFF
    lh $12, 0x1A($22)
    sub $12, $8, $12
    lh $8, 0xDE0($zero)
    sub $8, $8, $12
    blez $8, L_176C
    nop
    sh $12, 0xDE0($zero)
L_176C:
    lh $8, 0x1A($22)
    lh $12, 0xDE0($zero)
    add $8, $8, $12
    bgtz $8, L_1788
    nop
    j L_1DA8
    nop
L_1788:
    jr $31
    nop
func_1790:
    lh $15, 0x12($22)
    add $17, $zero, $15
    lb $8, 0x19($22)
    beqz $8, L_181C
    addi $3, $6, 0x0
    mtc2 $9, $v1[0]
    mtc2 $1, $v2[0]
    vmudh $v1, $v1, $v2[0]
    mfc2 $4, $v1[0]
    mfc2 $5, $v1[0]
    sra $4, $4, 6
    sub $4, $zero, $4
    beqz $9, L_17D0
    addi $8, $9, -0x2
    sll $8, $8, 4
    add $4, $4, $8
L_17D0:
    bnez $4, L_17DC
    addi $8, $4, 0x0
    addi $4, $4, -0x20
L_17DC:
    sub $5, $zero, $5
    sra $5, $5, 7
    bnez $8, L_17F0
    addi $17, $17, -0x1
    addi $17, $17, 0x1
L_17F0:
    beqz $9, L_17FC
    add $17, $17, $14
    addi $17, $17, 0x1
L_17FC:
    bnez $8, L_1814
    nop
    addi $8, $1, -0x400
    beqz $8, L_1814
    nop
    addi $17, $17, 0x1
L_1814:
    j L_1820
    nop
L_181C:
    addi $4, $zero, 0x0
L_1820:
    sh $17, 0xDF2($zero)
    jr $31
    nop
func_182C:
    lh $17, 0xDF2($zero)
    lh $8, 0xDE6($zero)
    bgtz $8, L_1AB4
    addi $21, $3, 0x0
    addi $8, $21, -0xFFE
    bgez $8, L_1DA8
    andi $9, $21, 0x3
    sub $2, $21, $9
    lb $8, 0x19($22)
    beqz $8, L_1898
    nop
    andi $8, $5, 0x1F
    bnez $8, L_1868
    addi $20, $zero, -0x1
    addi $20, $20, 0x1
L_1868:
    add $20, $20, $10
    sll $20, $20, 5
    add $20, $20, $4
    add $8, $zero, $10
    addi $8, $8, -0x1
    sll $8, $8, 5
    sub $8, $8, $20
    bgez $8, L_1890
    nop
    addi $20, $20, -0x20
L_1890:
    j L_18A0
    nop
L_1898:
    j L_18A0
    andi $20, $4, 0x1F
L_18A0:
    mtc2 $9, $v1[0]
    mtc2 $1, $v2[0]
    vmudh $v1, $v1, $v2[0]
    vmudm $v1, $v1, $v31[7]
    mfc2 $12, $v1[0]
    lb $8, 0x19($22)
    beqz $8, L_18C8
    add $7, $20, $12
    j L_18DC
    addi $8, $7, 0x1
L_18C8:
    sub $7, $20, $12
    addi $8, $10, -0x1
    sll $8, $8, 5
    j L_18DC
    sub $8, $8, $20
L_18DC:
    sh $8, 0xDE4($zero)
    vadd $v7, $v10, $v0
    vadd $v8, $v11, $v0
    vmudl $v8, $v8, $v30[6]
    vmadm $v7, $v7, $v30[6]
    vmadn $v8, $v0, $v0[0]
    lh $8, 0xDE4($zero)
    mtc2 $8, $v1[0]
    vmudm $v8, $v1, $v8
    vmadh $v7, $v1, $v7
    vmadn $v8, $v0, $v0[0]
    vadd $v7, $v7, $v31[5]
    mfc2 $3, $v7[0]
    add $3, $21, $3
    srl $3, $3, 2
    sll $3, $3, 2
    addi $8, $3, -0xFFF
    bgez $8, L_1DA8
    sub $8, $3, $21
    mtc2 $8, $v7[0]
    lb $8, 0x19($22)
    beqz $8, L_1A04
    nop
    sub $5, $2, $3
    mtc2 $1, $v1[0]
    mtc2 $5, $v2[0]
    vmudh $v2, $v1, $v2[0]
    vsar $v2, $v1, $v2[0]
    vsar $v12, $v1, $v2[1]
    vmudl $v12, $v12, $v31[7]
    vmadm $v2, $v2, $v31[7]
    vmadn $v12, $v0, $v0[0]
    mfc2 $5, $v12[0]
    add $5, $5, $7
    or $8, $4, $9
    andi $8, $8, 0x1F
    beqz $8, L_198C
    addi $18, $17, 0x0
    andi $8, $4, 0x1F
    bnez $8, L_1990
    nop
    addi $8, $1, -0x400
    beqz $8, L_1990
    nop
L_198C:
    addi $18, $18, -0x1
L_1990:
    addi $17, $18, 0x1
    sub $17, $17, $10
    add $4, $zero, $5
    sub $8, $17, $15
    bgtz $8, L_1ABC
    nop
    sub $8, $15, $17
    sll $8, $8, 5
    sub $7, $7, $8
    mtc2 $7, $v14[0]
    vadd $v1, $v0, $v30[6]
    vmudh $v12, $v1, $v14[0]
    vsar $v12, $v1, $v14[0]
    vsar $v14, $v1, $v14[1]
    vmudl $v2, $v14, $v11[0]
    vmadm $v2, $v12, $v11[0]
    vmadn $v2, $v14, $v10[0]
    vmadh $v1, $v12, $v10[0]
    vmadn $v2, $v0, $v0[0]
    mfc2 $3, $v1[0]
    add $3, $3, $21
    addi $8, $1, -0x400
    bnez $8, L_19F4
    nop
    addi $3, $3, 0x4
L_19F4:
    addi $8, $zero, 0x1
    sh $8, 0xDE6($zero)
    j L_1ABC
    addi $17, $15, 0x0
L_1A04:
    addi $8, $4, 0x0
    srl $8, $8, 5
    add $17, $17, $8
    addi $18, $10, -0x1
    add $18, $18, $17
    mtc2 $1, $v1[0]
    vmudh $v7, $v1, $v7[0]
    vsar $v7, $v1, $v7[0]
    vsar $v8, $v1, $v7[1]
    vmudl $v8, $v8, $v31[7]
    vmadm $v7, $v7, $v31[7]
    vmadn $v8, $v0, $v0[0]
    mfc2 $8, $v8[0]
    add $4, $8, $20
    addi $8, $4, 0x0
    srl $8, $8, 5
    add $8, $8, $17
    sub $8, $8, $15
    sub $8, $8, $14
    bltz $8, L_1ABC
    nop
    lh $18, 0xC($22)
    lh $8, 0x12($22)
    bnez $9, L_1A78
    add $18, $18, $8
    addi $8, $1, -0x400
    bltz $8, L_1A78
    nop
    addi $18, $18, -0x1
L_1A78:
    mtc2 $14, $v14[0]
    vadd $v1, $v0, $v30[1]
    vmudh $v12, $v1, $v14[0]
    vsar $v12, $v1, $v14[0]
    vsar $v14, $v1, $v14[1]
    vmudl $v2, $v14, $v11[0]
    vmadm $v2, $v12, $v11[0]
    vmadn $v2, $v14, $v10[0]
    vmadh $v1, $v12, $v10[0]
    vmadn $v2, $v0, $v0[0]
    mfc2 $3, $v1[0]
    add $3, $3, $6
    addi $8, $zero, 0x1
    j L_1ABC
    sh $8, 0xDE6($zero)
L_1AB4:
    jr $31
    nop
L_1ABC:
    sh $17, 0xDF2($zero)
    bltz $3, L_1DA0
    sh $31, 0xDEA($zero)
    bgez $21, L_1B0C
    sub $8, $zero, $21
    mtc2 $8, $v1[0]
    mtc2 $1, $v2[0]
    vmudh $v2, $v1, $v2[0]
    vsar $v2, $v1, $v2[0]
    vsar $v13, $v1, $v2[1]
    vmudl $v13, $v13, $v31[7]
    vmadm $v2, $v2, $v31[7]
    vmadn $v13, $v0, $v0[0]
    mfc2 $12, $v13[0]
    lb $8, 0x19($22)
    beqz $8, L_1B04
    nop
    sub $12, $zero, $12
L_1B04:
    add $7, $7, $12
    addi $21, $zero, 0x0
L_1B0C:
    sh $18, 0xDE8($zero)
    jal func_1288
    addi $18, $zero, 0x48
    lh $18, 0xDE8($zero)
    addi $11, $zero, 0x2
    lb $9, 0xF($22)
    beqz $9, L_1B4C
    lh $13, 0x8($22)
    addi $8, $zero, 0x1
    beq $9, $8, L_1B3C
    lh $9, 0xA($22)
    sll $9, $9, 1
L_1B3C:
    addi $9, $9, 0x7
    srl $9, $9, 3
    j L_1B6C
    lb $19, 0xF($22)
L_1B4C:
    lh $9, 0xA($22)
    sll $9, $9, 2
    addi $9, $9, 0x3F
    srl $9, $9, 6
    addi $19, $zero, 0x1
    addi $11, $11, -0x1
    addi $13, $13, 0x1
    srl $13, $13, 1
L_1B6C:
    addi $8, $zero, 0xFD
    sb $8, 0x0($23)
    lb $8, 0xE($22)
    sll $8, $8, 2
    or $8, $8, $19
    sll $8, $8, 3
    sb $8, 0x1($23)
    addi $8, $13, -0x1
    sh $8, 0x2($23)
    sh $19, 0xDEC($zero)
    sh $13, 0xDEE($zero)
    sh $11, 0xDF0($zero)
    lw $19, 0x0($22)
    jal dma_segmented
    nop
    sw $19, 0x4($23)
    lh $31, 0xDEA($zero)
    lh $19, 0xDEC($zero)
    lh $13, 0xDEE($zero)
    lh $11, 0xDF0($zero)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF5
    sb $8, 0x0($23)
    lb $8, 0xE($22)
    sll $8, $8, 2
    or $8, $8, $19
    sll $8, $8, 27
    add $12, $zero, $9
    sll $12, $12, 17
    or $8, $8, $12
    sw $8, 0x1($23)
    addi $8, $zero, 0x7
    sll $8, $8, 24
    addi $12, $zero, 0x2
    sll $12, $12, 18
    or $8, $8, $12
    addi $12, $zero, 0x2
    sll $12, $12, 8
    or $8, $8, $12
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE6
    sll $8, $8, 24
    sw $8, 0x0($23)
    sw $zero, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF4
    sb $8, 0x0($23)
    lh $16, 0x10($22)
    sllv $8, $16, $11
    sll $8, $8, 20
    add $12, $zero, $17
    sll $12, $12, 10
    or $8, $12, $8
    sw $8, 0x1($23)
    addi $8, $zero, 0x7
    sll $8, $8, 24
    lh $12, 0xA($22)
    add $12, $12, $16
    addi $12, $12, -0x1
    sllv $12, $12, $11
    sll $12, $12, 12
    or $8, $12, $8
    add $12, $zero, $18
    sll $12, $12, 2
    or $8, $12, $8
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE7
    sll $8, $8, 24
    sw $8, 0x0($23)
    sw $zero, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF5
    sb $8, 0x0($23)
    lb $8, 0xE($22)
    sll $8, $8, 2
    lb $12, 0xF($22)
    or $8, $8, $12
    sll $8, $8, 27
    add $12, $zero, $9
    sll $12, $12, 17
    or $8, $8, $12
    sw $8, 0x1($23)
    addi $8, $zero, 0x0
    sll $8, $8, 24
    addi $12, $zero, 0x2
    sll $12, $12, 18
    or $8, $8, $12
    addi $12, $zero, 0x2
    sll $12, $12, 8
    or $8, $8, $12
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xF2
    sb $8, 0x0($23)
    sw $zero, 0x1($23)
    addi $8, $zero, 0x0
    sll $8, $8, 24
    lh $12, 0xA($22)
    addi $12, $12, -0x1
    sll $12, $12, 14
    or $8, $12, $8
    add $12, $zero, $18
    sub $12, $12, $17
    sll $12, $12, 2
    or $8, $12, $8
    sw $8, 0x4($23)
    addi $23, $23, 0x8
    addi $8, $zero, 0xE4
    sb $8, 0x0($23)
    lh $8, 0xDE0($zero)
    lh $16, 0x1A($22)
    add $8, $8, $16
    sll $8, $8, 20
    add $12, $zero, $3
    sll $12, $12, 8
    or $8, $8, $12
    sw $8, 0x1($23)
    addi $8, $zero, 0x0
    sll $8, $8, 24
    sll $16, $16, 12
    or $8, $8, $16
    or $8, $8, $21
    sw $8, 0x4($23)
    lh $8, 0xDE2($zero)
    sh $8, 0x8($23)
    lh $8, 0x14($22)
    lb $12, 0x18($22)
    beqz $12, L_1D7C
    sh $7, 0xA($23)
    sub $8, $zero, $8
L_1D7C:
    sh $8, 0xC($23)
    lb $12, 0x19($22)
    beqz $12, L_1D90
    addi $8, $1, 0x0
    sub $8, $zero, $1
L_1D90:
    sh $8, 0xE($23)
    sh $31, 0xDEA($zero)
    jal func_12E0
    addi $23, $23, 0x10
L_1DA0:
    j func_182C
    lh $31, 0xDEA($zero)
L_1DA8:
    j next_command
    nop
cmd_G_MOVEWORD:
    lbu $1, -0x5($27)
    lhu $2, -0x7($27)
    lh $5, 0x30E($1)
    add $5, $5, $2
    j next_command
    sw $24, 0x0($5)
cmd_G_TEXTURE:
    sw $25, 0x10($29)
    sw $24, 0x14($29)
    lh $2, 0x6($29)
    andi $2, $2, 0xFFFD
    andi $3, $25, 0x1
    sll $3, $3, 1
    or $2, $2, $3
    j next_command
    sh $2, 0x6($29)
cmd_G_SETOTHERMODE_H:
    j L_1DF8
    addi $7, $29, 0x8
cmd_G_SETOTHERMODE_L:
    addi $7, $29, 0xC
L_1DF8:
    lw $3, 0x0($7)
    addi $8, $zero, -0x1
    lbu $5, -0x5($27)
    lbu $6, -0x6($27)
    addi $2, $zero, 0x1
    sllv $2, $2, $5
    addi $2, $2, -0x1
    sllv $2, $2, $6
    xor $2, $2, $8
    and $2, $2, $3
    or $3, $2, $24
    sw $3, 0x0($7)
    lw $25, 0x8($29)
    j L_1EAC
    lw $24, 0xC($29)
cmd_G_ENDDL:
    lb $2, 0x4A($29)
    addi $2, $2, -0x4
    bltz $2, L_1174
    addi $3, $2, 0x336
    lw $26, 0x0($3)
    sb $2, 0x4A($29)
    j next_command
    addi $28, $zero, 0x0
cmd_G_SETGEOMETRYMODE:
    lw $2, 0x4($29)
    or $2, $2, $24
    j next_command
    sw $2, 0x4($29)
cmd_G_CLEARGEOMETRYMODE:
    lw $2, 0x4($29)
    addi $3, $zero, -0x1
    xor $3, $3, $24
    and $2, $2, $3
    j next_command
    sw $2, 0x4($29)
cmd_G_RDPHALF_1:
    j L_1164
    sw $24, -0x4($29)
L_1E84:
    ori $2, $zero, 0x0
cmd_G_RDPHALF_2:
    j L_1EAC
    lw $25, -0x4($29)
rdp_passthrough:
    sra $2, $25, 24
    addi $2, $2, 0x3
    bltz $2, L_1EAC
    addi $2, $2, 0x18
    jal dma_segmented
    add $19, $24, $zero
    add $24, $19, $zero
L_1EAC:
    jal func_1288
    addi $18, $zero, 0x8
    sw $25, 0x0($23)
    sw $24, 0x4($23)
    jal func_12E0
    addi $23, $23, 0x8
    bgtz $2, next_command
    nop
    j L_1164
dispatch_dma:
    andi $2, $2, 0x1FE
    lh $2, 0xC4($2)
    jal dma_wait
    lbu $1, -0x7($27)
    jr $2
    andi $6, $1, 0xF
cmd_G_DL:
    bgtz $1, L_1F08
    lb $2, 0x4A($29)
    addi $4, $2, -0x24
    bgtz $4, next_command
    addi $3, $2, 0x336
    addi $2, $2, 0x4
    sw $26, 0x0($3)
    sb $2, 0x4A($29)
L_1F08:
    jal dma_segmented
    add $19, $24, $zero
    add $26, $19, $zero
    j next_command
    addi $28, $zero, 0x0
    nop
.close

.create DATA_BIN, 0

.headersize 0x04000000 - orga()
    .word 0x00000000, 0x00001080, 0x00000000, 0x00001000  ; DMEM 0x000
    .fill 0x18  ; DMEM 0x010
    .word 0x0FFAF006, 0x7FFF0000, 0x00000001, 0x0002FFFF  ; DMEM 0x028
    .word 0x40000004, 0x06330200, 0x7FFF1000, 0x00080400  ; DMEM 0x038
    .word 0x00208000, 0x0080CCCC, 0x0001FFFF, 0x00010001  ; DMEM 0x048
    .word 0x0001FFFF, 0x00010001, 0x00020002, 0x00020002  ; DMEM 0x058
    .word 0x00020002, 0x00020002, 0x00010000, 0x00000001  ; DMEM 0x068
    .word 0x00000001, 0x00000001, 0x00010000, 0x0000FFFF  ; DMEM 0x078
    .word 0x00000001, 0x0000FFFF, 0x00000000, 0x0001FFFF  ; DMEM 0x088
    .word 0x00000000, 0x00010001, 0x00007FFF, 0x571D3A0C  ; DMEM 0x098
    .word 0x00010002, 0x01000200, 0x40000040, 0x00000000  ; DMEM 0x0A8
    .word 0x00FFFFFF  ; DMEM 0x0B8
; jump table: IMEM addresses of handlers
    .halfword dispatch_dma  ; DMEM 0x0BC
    .halfword next_command  ; DMEM 0x0BE
    .halfword dispatch_immediate  ; DMEM 0x0C0
    .halfword rdp_passthrough  ; DMEM 0x0C2
    .halfword next_command  ; DMEM 0x0C4
    .halfword next_command  ; DMEM 0x0C6
    .halfword next_command  ; DMEM 0x0C8
    .halfword next_command  ; DMEM 0x0CA
    .halfword next_command  ; DMEM 0x0CC
    .halfword next_command  ; DMEM 0x0CE
    .halfword cmd_G_DL  ; DMEM 0x0D0
    .halfword next_command  ; DMEM 0x0D2
    .halfword next_command  ; DMEM 0x0D4
    .halfword next_command  ; DMEM 0x0D6
    .halfword L_1E84  ; DMEM 0x0D8
    .halfword cmd_G_RDPHALF_2  ; DMEM 0x0DA
    .halfword cmd_G_RDPHALF_1  ; DMEM 0x0DC
    .halfword next_command  ; DMEM 0x0DE
    .halfword cmd_G_CLEARGEOMETRYMODE  ; DMEM 0x0E0
    .halfword cmd_G_SETGEOMETRYMODE  ; DMEM 0x0E2
    .halfword cmd_G_ENDDL  ; DMEM 0x0E4
    .halfword cmd_G_SETOTHERMODE_L  ; DMEM 0x0E6
    .halfword cmd_G_SETOTHERMODE_H  ; DMEM 0x0E8
    .halfword cmd_G_TEXTURE  ; DMEM 0x0EA
    .halfword cmd_G_MOVEWORD  ; DMEM 0x0EC
    .halfword cmd_G_SPRITE2D_DRAW  ; DMEM 0x0EE
    .halfword cmd_G_SPRITE2D_SCALEFLIP  ; DMEM 0x0F0
    .halfword next_command  ; DMEM 0x0F2
    .word 0x00000000, 0x00000000, 0x00000000, 0x00001104  ; DMEM 0x0F4
    .word 0x00000000, 0x00000000, 0x00000000, 0x0000FFFF  ; DMEM 0x104
    .word 0x00000000, 0xEF080CFF  ; DMEM 0x114
    .fill 0x10  ; DMEM 0x11C
    .word 0x80000040, 0x00000000, 0x00000000, 0x40004000  ; DMEM 0x12C
    .fill 0x64  ; DMEM 0x13C
    .word 0x80000000, 0x80000000, 0x00000000, 0x00000000  ; DMEM 0x1A0
    .word 0x00800000, 0x00800000, 0x7F000000  ; DMEM 0x1B0
    .fill 0x1C  ; DMEM 0x1BC
    .word 0x007F0000  ; DMEM 0x1D8
    .fill 0x2C  ; DMEM 0x1DC
    .word 0xE0011FFF, 0x00040000, 0xFF000000, 0xFF000000  ; DMEM 0x208
    .fill 0x58  ; DMEM 0x218
    .ascii "RSP SW Version: 2.0H, 02-12-97"  ; DMEM 0x270
    .halfword 0x0053  ; DMEM 0x28E
    .ascii "GI U64 GFX SW TEAM: S Anderson, S Carr, H Cheng, K Luster, R Moore, N Pooley, A Srinivasan"  ; DMEM 0x290
    .halfword 0x0A00  ; DMEM 0x2EA
    .word 0x00000000, 0x032001B0, 0x01D001F0, 0x02100230  ; DMEM 0x2EC
    .word 0x02500270, 0x029002B0, 0x02D00138, 0x03F00400  ; DMEM 0x2FC
    .word 0x041003E0, 0x012C0070, 0x01600330, 0x01F00420  ; DMEM 0x30C
    .word 0x01100000  ; DMEM 0x31C
    .fill 0x10  ; DMEM 0x320
    .word 0x01000000, 0x00FF0000  ; DMEM 0x330
    .fill 0x4C8  ; DMEM 0x338
.close
