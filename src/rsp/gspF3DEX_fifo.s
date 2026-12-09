; gspF3DEX_fifo -- RSP microcode, generated from the ROM by tools/rspdis.py.
; notes/MICROCODE.md has what it is and how it was identified.
; text 0x1430 bytes at vram 0x801BC710, data 0x800 bytes at 0x801F2640.
; armips writes TEXT_BIN and DATA_BIN (see the Makefile).

.rsp

.create TEXT_BIN, 0

; resident image: text 0x0000..0x0F80, runs at IMEM 0x1080
.headersize 0x04001080 - orga()
    j init
    addi $29, $zero, 0x110
    jal dma_read
    add $20, $zero, $22
L_1090:
    lh $2, 0xB8($1)
    jr $2
    srl $2, $25, 23
next_command:
    mfc0 $2, sp_status
    andi $2, $2, 0x80
    bnez $2, L_10C0
    lh $21, 0x26($zero)
L_10AC:
    bne $28, $27, ovl0_L_1064
    lw $25, 0x0($27)
    j func_10C8
    lh $31, 0x104($zero)
L_10BC:
    lh $21, 0xB6($zero)
L_10C0:
    j L_10F0
    ori $30, $zero, 0x20
func_10C8:
    addi $28, $zero, 0xAE0
    add $21, $zero, $31
    addi $20, $zero, 0x9A0
    add $19, $zero, $26
    addi $26, $26, 0x140
    jal dma_read
    addi $18, $zero, 0x13F
    jr $21
    addi $27, $zero, 0x9A0
func_10EC:
    add $21, $zero, $31
L_10F0:
    lw $19, 0x0($30)
    lh $18, 0x4($30)
    jal dma_read
    lh $20, 0x6($30)
    jal dma_wait
    nop
    jr $21
func_110C:
    srl $12, $19, 22
    andi $12, $12, 0x3C
    lw $12, 0x160($12)
    sll $19, $19, 8
    srl $19, $19, 8
    jr $31
    add $19, $19, $12
func_1128:
    add $21, $zero, $31
    lw $19, 0x18($29)
    addi $18, $23, -0xCE0
    lw $23, 0x44($29)
    blez $18, L_11A4
    add $20, $19, $18
    sub $20, $23, $20
    bgez $20, L_1168
L_1148:
    mfc0 $20, dpc_status
    andi $20, $20, 0x400
    bnez $20, L_1148
L_1154:
    mfc0 $23, dpc_current
    lw $19, 0x40($29)
    beq $23, $19, L_1154
    nop
    mtc0 $19, dpc_start
L_1168:
    mfc0 $23, dpc_current
    sub $20, $19, $23
    bgez $20, L_1184
    add $20, $19, $18
    sub $20, $20, $23
    bgez $20, L_1168
    nop
L_1184:
    add $23, $19, $18
    addi $18, $18, -0x1
    addi $20, $zero, 0xCE0
    jal dma_start
    addi $17, $zero, 0x1
    jal dma_wait
    sw $23, 0x18($29)
    mtc0 $23, dpc_end
L_11A4:
    jr $21
    addi $23, $zero, 0xCE0
dispatch_immediate:
    andi $2, $2, 0xFE
    lh $2, 0x76($2)
    jr $2
    lbu $1, -0x1($27)
cmd_G_TRI1:
    lh $24, 0xBA($zero)
func_11C0:
    lh $31, 0x396($zero)
    lbu $1, -0x3($27)
    lbu $2, -0x2($27)
    lbu $3, -0x1($27)
L_11D0:
    lhu $1, 0x31E($1)
    lhu $2, 0x31E($2)
    lhu $3, 0x31E($3)
    jr $31
    addi $4, $1, 0x0
L_11E4:
    jal func_11C0
    addi $24, $31, 0x0
    lbu $1, -0x7($27)
    lbu $2, -0x6($27)
    lbu $3, -0x5($27)
    lh $31, 0x396($zero)
    j L_11D0
    lh $24, 0xBA($zero)
cmd_G_POPMTX:
    sbv $v31[6], 0x1C($29)
    lw $19, 0x24($29)
    lw $3, 0xFE0($zero)
    addi $20, $zero, 0x3E0
    sub $3, $3, $19
    bgez $3, next_command
    addi $19, $19, -0x40
    jal dma_read
    addi $18, $zero, 0x3F
    jal dma_wait
    addi $3, $zero, 0x460
    j L_15BC
    sw $19, 0x24($29)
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
    j L_1280
    addi $7, $29, 0x8
cmd_G_SETOTHERMODE_L:
    addi $7, $29, 0xC
L_1280:
    lw $3, 0x0($7)
    lbu $5, -0x5($27)
    lbu $6, -0x6($27)
    addi $2, $zero, 0x1
    sllv $2, $2, $5
    addi $2, $2, -0x1
    sllv $2, $2, $6
    nor $2, $2, $zero
    and $2, $2, $3
    or $3, $2, $24
    sw $3, 0x0($7)
    lw $25, 0x8($29)
    j L_1374
    lw $24, 0xC($29)
cmd_G_CULLDL:
    lhu $25, 0x31E($25)
    lhu $24, 0x31E($24)
    ori $2, $zero, 0x7070
L_12C4:
    lh $3, 0x24($25)
    and $2, $2, $3
    bne $25, $24, L_12C4
    addi $25, $25, 0x28
    beqz $2, next_command
cmd_G_ENDDL:
    lb $2, 0x38($29)
    addi $2, $2, -0x4
    bltz $2, L_10BC
    addi $3, $2, 0x398
    lw $26, 0x0($3)
    sb $2, 0x38($29)
    j next_command
    addi $28, $27, 0x0
L_12F8:
    lhu $25, 0x31E($25)
    lw $25, 0x1C($25)
    sub $25, $25, $24
    bgtz $25, next_command
    lw $24, -0x4($29)
    j L_1708
cmd_G_SETGEOMETRYMODE:
    lw $2, 0x4($29)
    or $2, $2, $24
    j next_command
    sw $2, 0x4($29)
cmd_G_CLEARGEOMETRYMODE:
    lw $2, 0x4($29)
    nor $3, $24, $zero
    and $2, $2, $3
    j next_command
    sw $2, 0x4($29)
L_1334:
    lbu $2, -0x7($27)
    lhu $3, 0x31E($25)
    add $3, $3, $2
    j next_command
    sw $24, 0x0($3)
cmd_G_RDPHALF_1:
    j L_10AC
    sw $24, -0x4($29)
cmd_G_RDPHALF_2:
    j L_1374
    lw $25, -0x4($29)
rdp_passthrough:
    sra $2, $25, 24
    addi $2, $2, 0x3
    bltz $2, L_1374
    addi $2, $2, 0x18
    jal func_110C
    add $19, $24, $zero
    add $24, $19, $zero
L_1374:
    sw $25, 0x0($23)
    sw $24, 0x4($23)
    jal func_1128
    addi $23, $23, 0x8
    bgtz $2, next_command
    nop
    j L_10AC
dispatch_dma:
    andi $2, $2, 0x1FE
    lh $2, 0xC0($2)
    jal dma_wait
    lbu $1, -0x7($27)
    jr $2
    andi $6, $1, 0xF
cmd_G_VTX:
    lh $8, 0xBA($zero)
    sh $8, 0x106($zero)
    lbu $9, -0x6($27)
    ldv $v2[0], 0x0($22)
    ldv $v2[8], 0x10($22)
    srl $9, $9, 2
    jal func_1660
    lhu $7, 0x31E($1)
    llv $v17[0], 0x14($29)
    jal func_1688
    llv $v17[8], 0x14($29)
L_13D4:
    vmudn $v28, $v12, $v2[0h]
    llv $v18[0], 0x8($22)
    vmadh $v28, $v8, $v2[0h]
    lw $15, 0xC($22)
    vmadn $v28, $v13, $v2[1h]
    lw $16, 0x1C($22)
    vmadh $v28, $v9, $v2[1h]
    andi $1, $3, 0x2
    vmadn $v28, $v14, $v2[2h]
    vmadh $v28, $v10, $v2[2h]
    vmadn $v28, $v15, $v31[1]
    llv $v18[8], 0x18($22)
    vmadh $v29, $v11, $v31[1]
    bnez $1, L_172C
    addi $22, $22, 0x20
L_1410:
    vmudm $v18, $v18, $v17
L_1414:
    lsv $v21[0], 0x76($zero)
    vmudn $v20, $v28, $v21[0]
    vmadh $v21, $v29, $v21[0]
    vch $v3, $v29, $v29[3h]
    vcl $v3, $v28, $v28[3h]
    cfc2 $13, $vcc
    vch $v3, $v29, $v21[3h]
    vcl $v3, $v28, $v20[3h]
    andi $8, $13, 0x707
    andi $13, $13, 0x7070
    sll $8, $8, 4
    sll $13, $13, 16
    or $13, $13, $8
    cfc2 $14, $vcc
    andi $8, $14, 0x707
    vadd $v21, $v29, $v31[0]
    andi $14, $14, 0x7070
    vadd $v20, $v28, $v31[0]
    sll $14, $14, 12
    vmudl $v28, $v28, $v19[0]
    or $8, $8, $14
    vmadm $v29, $v29, $v19[0]
    or $8, $8, $13
    vmadn $v28, $v31, $v31[0]
    jal ovl0_func_1000
    sh $8, 0x24($7)
    vge $v6, $v27, $v31[0]
    sdv $v21[0], 0x0($7)
    vmrg $v6, $v27, $v30[0]
    sdv $v20[0], 0x8($7)
    vmudl $v5, $v20, $v26[3h]
    vmadm $v5, $v21, $v26[3h]
    vmadn $v5, $v20, $v6[3h]
    vmadh $v4, $v21, $v6[3h]
    addi $9, $9, -0x2
    vmudl $v5, $v5, $v19[0]
    vmadm $v4, $v4, $v19[0]
    vmadn $v5, $v31, $v31[0]
    andi $12, $3, 0x1
    ldv $v2[0], 0x0($22)
    vmudh $v7, $v1, $v31[1]
    ldv $v2[8], 0x10($22)
    vmadn $v7, $v5, $v0
    ldv $v29[0], 0x28($zero)
    vmadh $v6, $v4, $v0
    ldv $v29[8], 0x28($zero)
    vmadn $v7, $v31, $v31[0]
    vge $v6, $v6, $v29[1q]
    sw $15, 0x10($7)
    beqz $12, L_1508
    vlt $v6, $v6, $v29[0q]
    lqv $v3[0], 0x390($zero)
    vmudn $v5, $v5, $v3[0]
    vmadh $v4, $v4, $v3[0]
    vadd $v4, $v4, $v3[1]
    vge $v4, $v4, $v31[0]
    vlt $v4, $v4, $v3[2]
    sbv $v4[5], 0x13($7)
    sw $16, 0x18($7)
    sbv $v4[13], 0x1B($7)
    lw $16, 0x18($7)
L_1508:
    slv $v18[0], 0x14($7)
    sdv $v6[0], 0x18($7)
    ssv $v7[4], 0x1E($7)
    ssv $v27[6], 0x20($7)
    bltz $9, L_154C
    ssv $v26[6], 0x22($7)
    sdv $v21[8], 0x28($7)
    sdv $v20[8], 0x30($7)
    slv $v18[8], 0x3C($7)
    sw $16, 0x38($7)
    sdv $v6[8], 0x40($7)
    ssv $v7[12], 0x46($7)
    ssv $v27[14], 0x48($7)
    ssv $v26[14], 0x4A($7)
    sw $8, 0x4C($7)
    addi $7, $7, 0x50
    bgtz $9, L_13D4
L_154C:
    lh $8, 0x106($zero)
    jr $8
cmd_G_MTX:
    andi $8, $1, 0x1
    sbv $v31[6], 0x1C($29)
    bnez $8, L_15CC
    andi $7, $1, 0x2
    addi $20, $zero, 0x3E0
    andi $8, $1, 0x4
    beqz $8, L_1598
    lqv $v26[0], 0x30($22)
    lw $19, 0x24($29)
    lw $8, 0x4C($29)
    addi $17, $zero, 0x1
    addi $1, $19, 0x40
    beq $19, $8, L_1598
    addi $12, $zero, 0x3F
    jal dma_start
    sw $1, 0x24($29)
    jal dma_wait
L_1598:
    lqv $v28[0], 0x10($22)
    beqz $7, L_15D8
    lqv $v27[0], 0x20($22)
    sqv $v26[0], 0x30($20)
    lqv $v29[0], 0x0($22)
    sqv $v28[0], 0x10($20)
L_15B0:
    addi $3, $zero, 0x460
    sqv $v27[0], 0x20($20)
    sqv $v29[0], 0x0($20)
L_15BC:
    addi $1, $zero, 0x3E0
    addi $2, $zero, 0x420
    j func_15FC
    lh $31, 0xBA($zero)
L_15CC:
    lqv $v26[0], 0x30($22)
    j L_1598
    addi $20, $zero, 0x420
L_15D8:
    addiu $3, $zero, 0xDE0
    addu $1, $zero, $22
    jal func_15FC
    addu $2, $zero, $20
    sqv $v6[0], 0x30($20)
    sqv $v5[0], 0x10($20)
    lqv $v27[0], 0x0($3)
    j L_15B0
    lqv $v29[0], -0x20($3)
func_15FC:
    addi $19, $3, 0x10
L_1600:
    vmudh $v5, $v31, $v31[0]
    addi $18, $1, 0x8
L_1608:
    ldv $v3[0], 0x0($2)
    ldv $v4[0], 0x20($2)
    lqv $v1[0], 0x0($1)
    lqv $v2[0], 0x20($1)
    ldv $v3[8], 0x0($2)
    ldv $v4[8], 0x20($2)
    vmadl $v6, $v4, $v2[0h]
    addi $1, $1, 0x2
    vmadm $v6, $v3, $v2[0h]
    addi $2, $2, 0x8
    vmadn $v6, $v4, $v1[0h]
    vmadh $v5, $v3, $v1[0h]
    bne $1, $18, L_1608
    vmadn $v6, $v31, $v31[0]
    addi $2, $2, -0x20
    addi $1, $1, 0x8
    sqv $v5[0], 0x0($3)
    sqv $v6[0], 0x20($3)
    bne $3, $19, L_1600
    addi $3, $3, 0x10
    jr $31
    nop
func_1660:
    addi $8, $zero, 0x380
    lqv $v3[0], 0x50($zero)
    lsv $v19[0], 0x2($29)
    lh $3, 0x4($29)
    ldv $v0[0], 0x0($8)
    ldv $v1[0], 0x8($8)
    ldv $v0[8], 0x0($8)
    ldv $v1[8], 0x8($8)
    jr $31
    vmudh $v0, $v0, $v3
func_1688:
    addi $8, $zero, 0x460
    ldv $v11[0], 0x18($8)
    ldv $v11[8], 0x18($8)
    ldv $v15[0], 0x38($8)
    ldv $v15[8], 0x38($8)
func_169C:
    ldv $v8[0], 0x0($8)
    ldv $v9[0], 0x8($8)
    ldv $v10[0], 0x10($8)
    ldv $v12[0], 0x20($8)
    ldv $v13[0], 0x28($8)
    ldv $v14[0], 0x30($8)
    ldv $v8[8], 0x0($8)
    ldv $v9[8], 0x8($8)
    ldv $v10[8], 0x10($8)
    ldv $v12[8], 0x20($8)
    ldv $v13[8], 0x28($8)
    jr $31
    ldv $v14[8], 0x30($8)
cmd_G_MOVEMEM:
    lqv $v0[0], 0x0($22)
    lh $5, 0x270($1)
    j next_command
    sqv $v0[0], 0x0($5)
cmd_G_DL:
    bgtz $1, L_1708
    lb $2, 0x38($29)
    addi $4, $2, -0x44
    bgtz $4, next_command
    addi $3, $2, 0x398
    addi $2, $2, 0x4
    add $26, $26, $27
    sub $26, $26, $28
    sw $26, 0x0($3)
    sb $2, 0x38($29)
L_1708:
    jal func_110C
    add $19, $24, $zero
    add $26, $19, $zero
    j next_command
    addi $28, $27, 0x0
    nop
L_1720:
    ori $30, $zero, 0x10
    b L_10F0
    lh $21, 0x100($zero)
L_172C:
    ori $30, $zero, 0x18
    b L_10F0
    lh $21, 0xA0($zero)
init:
    ori $2, $zero, 0x2800
    mtc0 $2, sp_status
    lqv $v31[0], 0x30($zero)
    lqv $v30[0], 0x40($zero)
    lw $4, 0xFC4($zero)
    andi $4, $4, 0x1
    bnez $4, L_182C
    sw $zero, 0xFC4($zero)
    lw $23, 0x28($1)
    lw $3, 0x2C($1)
    sw $23, 0x40($29)
    sw $3, 0x44($29)
    mfc0 $4, dpc_status
    andi $4, $4, 0x1
    bnez $4, L_179C
    mfc0 $4, dpc_end
    sub $23, $23, $4
    bgtz $23, L_179C
    mfc0 $5, dpc_current
    beqz $5, L_179C
    nop
    beq $5, $4, L_179C
    nop
    j L_17B8
    ori $3, $4, 0x0
L_179C:
    mfc0 $4, dpc_status
    andi $4, $4, 0x400
    bnez $4, L_179C
    addi $4, $zero, 0x1
    mtc0 $4, dpc_status
    mtc0 $3, dpc_start
    mtc0 $3, dpc_end
L_17B8:
    sw $3, 0x18($29)
    addi $23, $zero, 0xCE0
    lw $5, 0x10($1)
    lw $2, 0x8($zero)
    lw $3, 0x10($zero)
    lw $4, 0x18($zero)
    lw $6, 0x20($zero)
    add $2, $2, $5
    add $3, $3, $5
    add $4, $4, $5
    add $6, $6, $5
    sw $2, 0x8($zero)
    sw $3, 0x10($zero)
    sw $4, 0x18($zero)
    sw $6, 0x20($zero)
    jal func_10EC
    addi $30, $zero, 0x8
    jal func_10C8
    lw $26, 0x30($1)
    lw $2, 0x20($1)
    lw $3, 0x24($1)
    sw $2, 0x20($29)
    sw $2, 0x24($29)
    add $2, $2, $3
    sw $2, 0x4C($29)
    lw $2, -0x8($zero)
    sw $2, 0x108($zero)
    j ovl0_L_1058
    nop
L_182C:
    jal func_10EC
    addi $30, $zero, 0x8
    lw $23, 0xBF0($zero)
    lw $28, 0xBE4($zero)
    lw $27, 0xBE8($zero)
    j next_command
    lw $26, 0xBEC($zero)
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lh $11, 0x24($3)
    lh $8, 0x24($2)
    lh $9, 0x24($1)
    and $12, $11, $8
    or $11, $11, $8
    and $12, $12, $9
    andi $12, $12, 0x7070
    bnez $12, L_1F1C
    or $11, $11, $9
    andi $11, $11, 0x4343
    bnez $11, L_1720
L_196C:
    llv $v13[0], 0x18($1)
    llv $v14[0], 0x18($2)
    llv $v15[0], 0x18($3)
    lw $13, 0x4($29)
    addi $8, $zero, 0xBE0
    lsv $v21[0], 0x2($29)
    lsv $v5[0], 0x6($1)
    vsub $v10, $v14, $v13
    lsv $v6[0], 0xE($1)
    vsub $v9, $v15, $v13
    lsv $v5[2], 0x6($2)
    vsub $v12, $v13, $v14
    lsv $v6[2], 0xE($2)
    lsv $v5[4], 0x6($3)
    lsv $v6[4], 0xE($3)
    vmudh $v16, $v9, $v10[1]
    lh $9, 0x1A($1)
    vmadh $v16, $v12, $v9[1]
    lh $10, 0x1A($2)
    vsar $v28, $v28, $v28[1]
    lh $11, 0x1A($3)
    vsar $v29, $v29, $v29[0]
    sll $15, $13, 18
    mfc2 $17, $v16[0]
    sh $1, 0xBE0($zero)
    sh $2, 0xBE2($zero)
    and $15, $17, $15
    bltz $15, L_1F18
    sh $3, 0xBE4($zero)
    slt $7, $11, $10
    slt $12, $10, $9
    add $7, $7, $7
    add $7, $7, $12
    slt $12, $9, $11
    add $7, $7, $7
    add $7, $7, $12
    lbu $3, 0x360($7)
    lbu $2, 0x367($7)
    lbu $1, 0x36E($7)
    lh $3, 0xBE0($3)
    lh $2, 0xBE0($2)
    lh $1, 0xBE0($1)
    lbu $12, 0x375($7)
    llv $v15[0], 0x18($3)
    llv $v14[0], 0x18($2)
    blez $12, L_1A30
    llv $v13[0], 0x18($1)
    vsubc $v28, $v31, $v28
    vsub $v29, $v31, $v29
L_1A30:
    beqz $17, L_1F1C
    vsub $v4, $v15, $v14
    sll $14, $13, 19
    vsub $v10, $v14, $v13
    nor $14, $14, $zero
    vsub $v9, $v15, $v13
    or $14, $17, $14
    vmov $v29[3], $v29[0]
    bgez $14, L_1F18
    vmov $v28[3], $v28[0]
    ssv $v15[2], 0x2($23)
    vmov $v4[2], $v10[0]
    ssv $v14[2], 0x4($23)
    vmov $v4[3], $v10[1]
    ssv $v13[2], 0x6($23)
    vmov $v4[4], $v9[0]
    mfc2 $6, $v29[5]
    vmov $v4[5], $v9[1]
    jal ovl0_func_1000
    vmudn $v2, $v13, $v31[4]
    lb $5, 0x7($29)
    vmudm $v9, $v4, $v31[4]
    vmadn $v10, $v31, $v31[0]
    andi $6, $6, 0x80
    vrcp $v8[1], $v4[1]
    ori $5, $5, 0xC8
    vrcph $v7[1], $v31[0]
    lb $7, 0x12($29)
    vrcp $v8[3], $v4[3]
    vrcph $v7[3], $v31[0]
    vrcp $v8[5], $v4[5]
    vrcph $v7[5], $v31[0]
    or $6, $6, $7
    vmudl $v8, $v8, $v30[4]
    sb $5, 0x0($23)
    vmadm $v7, $v7, $v30[4]
    sb $6, 0x1($23)
    vmadn $v8, $v31, $v31[0]
    vmudh $v4, $v4, $v31[5]
    lsv $v12[0], 0x18($2)
    vmudl $v6, $v6, $v21[0]
    lsv $v12[4], 0x18($1)
    vmadm $v5, $v5, $v21[0]
    lsv $v12[8], 0x18($1)
    vmadn $v6, $v31, $v31[0]
    vmudl $v1, $v8, $v10[0q]
    vmadm $v1, $v7, $v10[0q]
    vmadn $v1, $v8, $v9[0q]
    vmadh $v0, $v7, $v9[0q]
    vmadn $v1, $v31, $v31[0]
    sw $3, 0x0($8)
    vmudl $v8, $v8, $v31[4]
    vmadm $v7, $v7, $v31[4]
    vmadn $v8, $v31, $v31[0]
    vmudl $v1, $v1, $v31[4]
    vmadm $v0, $v0, $v31[4]
    vmadn $v1, $v31, $v31[0]
    vand $v16, $v1, $v30[1]
    vmudm $v12, $v12, $v31[4]
    sw $2, 0x4($8)
    vmadn $v13, $v31, $v31[0]
    sw $1, 0x8($8)
    vcr $v0, $v0, $v30[6]
    ssv $v12[0], 0x8($23)
    vmudl $v11, $v16, $v2[1]
    ssv $v13[0], 0xA($23)
    vmadm $v10, $v0, $v2[1]
    ssv $v0[2], 0xC($23)
    vmadn $v11, $v31, $v31[0]
    ssv $v1[2], 0xE($23)
    andi $7, $5, 0x2
    addi $15, $8, 0x8
    addi $16, $8, 0x10
    vsubc $v3, $v13, $v11[1q]
    ssv $v0[10], 0x14($23)
    vsub $v9, $v12, $v10[1q]
    ssv $v1[10], 0x16($23)
    vsubc $v21, $v6, $v6[1]
    ssv $v0[6], 0x1C($23)
    vlt $v19, $v5, $v5[1]
    ssv $v1[6], 0x1E($23)
    vmrg $v20, $v6, $v6[1]
    ssv $v9[8], 0x10($23)
    vsubc $v21, $v20, $v6[2]
    ssv $v3[8], 0x12($23)
    vlt $v19, $v19, $v5[2]
    ssv $v9[4], 0x18($23)
    vmrg $v20, $v20, $v6[2]
    ssv $v3[4], 0x1A($23)
    addi $23, $23, 0x20
    blez $7, L_1C60
    vmudl $v20, $v20, $v30[5]
    lw $14, 0x0($15)
    vmadm $v19, $v19, $v30[5]
    lw $17, -0x4($15)
    vmadn $v20, $v31, $v31[0]
    lw $18, -0x8($15)
    llv $v9[0], 0x14($14)
    llv $v9[8], 0x14($17)
    llv $v22[0], 0x14($18)
    lsv $v11[0], 0x22($14)
    lsv $v12[0], 0x20($14)
    lsv $v11[8], 0x22($17)
    vmov $v9[2], $v30[0]
    lsv $v12[8], 0x20($17)
    vmov $v9[6], $v30[0]
    lsv $v24[0], 0x22($18)
    vmov $v22[2], $v30[0]
    lsv $v25[0], 0x20($18)
    vmudl $v6, $v11, $v20[0]
    vmadm $v6, $v12, $v20[0]
    ssv $v19[0], 0x44($8)
    vmadn $v6, $v11, $v19[0]
    ssv $v20[0], 0x4C($8)
    vmadh $v5, $v12, $v19[0]
    vmudl $v16, $v24, $v20[0]
    vmadm $v16, $v25, $v20[0]
    vmadn $v20, $v24, $v19[0]
    vmadh $v19, $v25, $v19[0]
    vmudm $v16, $v9, $v6[0h]
    vmadh $v9, $v9, $v5[0h]
    vmadn $v10, $v31, $v31[0]
    vmudm $v16, $v22, $v20[0]
    vmadh $v22, $v22, $v19[0]
    vmadn $v23, $v31, $v31[0]
    sdv $v9[8], 0x10($16)
    sdv $v10[8], 0x18($16)
    sdv $v9[0], 0x0($16)
    sdv $v10[0], 0x8($16)
    sdv $v22[0], 0x20($16)
    sdv $v23[0], 0x28($16)
    vabs $v9, $v9, $v9
    llv $v19[0], 0x10($16)
    vabs $v22, $v22, $v22
    llv $v20[0], 0x18($16)
    vabs $v19, $v19, $v19
    vge $v17, $v9, $v22
    vmrg $v18, $v10, $v23
    vge $v17, $v17, $v19
    vmrg $v18, $v18, $v20
L_1C60:
    slv $v17[0], 0x40($8)
    slv $v18[0], 0x48($8)
    andi $7, $5, 0x7
    blez $7, L_1F10
    vxor $v18, $v31, $v31
    luv $v25[0], 0x10($3)
    vadd $v16, $v18, $v30[5]
    luv $v15[0], 0x10($1)
    vadd $v24, $v18, $v30[5]
    andi $7, $13, 0x200
    vadd $v5, $v18, $v30[5]
    bgtz $7, L_1CA0
    luv $v23[0], 0x10($2)
    luv $v25[0], 0x10($4)
    luv $v15[0], 0x10($4)
    luv $v23[0], 0x10($4)
L_1CA0:
    vmudm $v25, $v25, $v31[7]
    vmudm $v15, $v15, $v31[7]
    vmudm $v23, $v23, $v31[7]
    ldv $v16[8], 0x18($8)
    ldv $v15[8], 0x10($8)
    ldv $v24[8], 0x28($8)
    ldv $v23[8], 0x20($8)
    ldv $v5[8], 0x38($8)
    ldv $v25[8], 0x30($8)
    lsv $v16[14], 0x1E($1)
    lsv $v15[14], 0x1C($1)
    lsv $v24[14], 0x1E($2)
    lsv $v23[14], 0x1C($2)
    lsv $v5[14], 0x1E($3)
    lsv $v25[14], 0x1C($3)
    vsubc $v12, $v24, $v16
    vsub $v11, $v23, $v15
    vsubc $v20, $v16, $v5
    vsub $v19, $v15, $v25
    vsubc $v10, $v5, $v16
    vsub $v9, $v25, $v15
    vsubc $v22, $v16, $v24
    vsub $v21, $v15, $v23
    vmudn $v6, $v10, $v4[3]
    vmadh $v6, $v9, $v4[3]
    vmadn $v6, $v22, $v4[5]
    vmadh $v6, $v21, $v4[5]
    vsar $v9, $v9, $v9[0]
    vsar $v10, $v10, $v10[1]
    vmudn $v6, $v12, $v4[4]
    vmadh $v6, $v11, $v4[4]
    vmadn $v6, $v20, $v4[2]
    vmadh $v6, $v19, $v4[2]
    vsar $v11, $v11, $v11[0]
    vsar $v12, $v12, $v12[1]
    vmudl $v6, $v10, $v26[3]
    vmadm $v6, $v9, $v26[3]
    vmadn $v10, $v10, $v27[3]
    vmadh $v9, $v9, $v27[3]
    vmudl $v6, $v12, $v26[3]
    vmadm $v6, $v11, $v26[3]
    vmadn $v12, $v12, $v27[3]
    sdv $v9[0], 0x8($23)
    vmadh $v11, $v11, $v27[3]
    sdv $v10[0], 0x18($23)
    vmudn $v6, $v12, $v31[1]
    vmadh $v6, $v11, $v31[1]
    vmadl $v6, $v10, $v1[5]
    vmadm $v6, $v9, $v1[5]
    vmadn $v14, $v10, $v0[5]
    sdv $v11[0], 0x28($23)
    vmadh $v13, $v9, $v0[5]
    sdv $v12[0], 0x38($23)
    vmudl $v28, $v14, $v2[1]
    sdv $v13[0], 0x20($23)
    vmadm $v6, $v13, $v2[1]
    sdv $v14[0], 0x30($23)
    vmadn $v28, $v31, $v31[0]
    vsubc $v18, $v16, $v28
    vsub $v17, $v15, $v6
    andi $7, $5, 0x4
    blez $7, L_1DA8
    andi $7, $5, 0x2
    addi $23, $23, 0x40
    sdv $v17[0], -0x40($23)
    sdv $v18[0], -0x30($23)
L_1DA8:
    blez $7, L_1EA4
    andi $7, $5, 0x1
    addi $16, $zero, 0x800
    mtc2 $16, $v19[0]
    vabs $v24, $v9, $v9
    ldv $v20[8], 0x40($8)
    vabs $v25, $v11, $v11
    ldv $v21[8], 0x48($8)
    vmudm $v24, $v24, $v19[0]
    vmadn $v26, $v31, $v31[0]
    vmudm $v25, $v25, $v19[0]
    vmadn $v27, $v31, $v31[0]
    vmudl $v21, $v21, $v19[0]
    vmadm $v20, $v20, $v19[0]
    vmadn $v21, $v31, $v31[0]
    vmudn $v26, $v26, $v31[2]
    vmadh $v24, $v24, $v31[2]
    vmadn $v26, $v31, $v31[0]
    vmadn $v23, $v27, $v31[1]
    vmadh $v22, $v25, $v31[1]
    vmadn $v6, $v21, $v31[1]
    vmadh $v5, $v20, $v31[1]
    vsubc $v23, $v6, $v6[5]
    vge $v5, $v5, $v5[5]
    vmrg $v6, $v6, $v6[5]
    vsubc $v23, $v6, $v6[6]
    vge $v5, $v5, $v5[6]
    vmrg $v6, $v6, $v6[6]
    vmudl $v6, $v6, $v30[3]
    vmadm $v5, $v5, $v30[3]
    vmadn $v6, $v31, $v31[0]
    vrcph $v23[0], $v5[4]
    vrcpl $v6[0], $v6[4]
    vrcph $v5[0], $v31[0]
    vmudn $v6, $v6, $v31[2]
    vmadh $v5, $v5, $v31[2]
    vlt $v5, $v5, $v31[1]
    vmrg $v6, $v6, $v31[0]
    vmudl $v20, $v18, $v6[0]
    vmadm $v20, $v17, $v6[0]
    vmadn $v20, $v18, $v5[0]
    vmadh $v19, $v17, $v5[0]
    vmudl $v22, $v10, $v6[0]
    vmadm $v22, $v9, $v6[0]
    vmadn $v22, $v10, $v5[0]
    sdv $v19[8], 0x0($23)
    vmadh $v21, $v9, $v5[0]
    sdv $v20[8], 0x10($23)
    vmudl $v24, $v12, $v6[0]
    vmadm $v24, $v11, $v6[0]
    vmadn $v24, $v12, $v5[0]
    sdv $v21[8], 0x8($23)
    vmadh $v23, $v11, $v5[0]
    sdv $v22[8], 0x18($23)
    vmudl $v26, $v14, $v6[0]
    vmadm $v26, $v13, $v6[0]
    vmadn $v26, $v14, $v5[0]
    sdv $v23[8], 0x28($23)
    vmadh $v25, $v13, $v5[0]
    sdv $v24[8], 0x38($23)
    addi $23, $23, 0x40
    sdv $v25[8], -0x20($23)
    sdv $v26[8], -0x10($23)
L_1EA4:
    blez $7, L_1F10
    vmudn $v14, $v14, $v30[4]
    vmadh $v13, $v13, $v30[4]
    vmadn $v14, $v31, $v31[0]
    vmudn $v16, $v16, $v30[4]
    vmadh $v15, $v15, $v30[4]
    vmadn $v16, $v31, $v31[0]
    ssv $v13[14], 0x8($23)
    vmudn $v10, $v10, $v30[4]
    ssv $v14[14], 0xA($23)
    vmadh $v9, $v9, $v30[4]
    vmadn $v10, $v31, $v31[0]
    vmudn $v12, $v12, $v30[4]
    vmadh $v11, $v11, $v30[4]
    vmadn $v12, $v31, $v31[0]
    ssv $v9[14], 0x4($23)
    vmudl $v28, $v14, $v2[1]
    ssv $v10[14], 0x6($23)
    vmadm $v6, $v13, $v2[1]
    ssv $v11[14], 0xC($23)
    vmadn $v28, $v31, $v31[0]
    ssv $v12[14], 0xE($23)
    vsubc $v18, $v16, $v28
    vsub $v17, $v15, $v6
    addi $23, $23, 0x10
    ssv $v17[14], -0x10($23)
    ssv $v18[14], -0xE($23)
L_1F10:
    jal func_1128
    addi $31, $24, 0x0
L_1F18:
    addi $31, $zero, 0x0
L_1F1C:
    jr $24
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
L_1F8C:
    addi $19, $24, 0x0
    sw $24, 0xFD0($zero)
    add $26, $26, $27
    sub $26, $26, $28
    sw $26, 0xFF0($zero)
    addi $20, $zero, 0x1080
    jal dma_read
    addi $18, $zero, 0xF17
    lw $19, 0x10C($zero)
    addi $20, $zero, 0x0
    jal dma_read
    andi $18, $25, 0xFFFF
    addi $1, $zero, 0xFC0
    addi $31, $zero, 0x1080
dma_wait:
    mfc0 $11, sp_dma_busy
    bnez $11, dma_wait
    nop
    jr $31
dma_read:
    add $17, $zero, $zero
dma_start:
    mfc0 $11, sp_dma_full
    bnez $11, dma_start
    nop
    mtc0 $20, sp_mem_addr
    bgtz $17, L_1FF8
    mtc0 $19, sp_dram_addr
    jr $31
    mtc0 $18, sp_rd_len
L_1FF8:
    jr $31
    mtc0 $18, sp_wr_len

; overlay ovl0: text 0x0F80..0x1008, runs at IMEM 0x1000
.headersize 0x04001000 - orga()
ovl0_func_1000:
    vrcph $v27[3], $v29[3]
    vrcpl $v26[3], $v28[3]
    vrcph $v27[3], $v29[7]
    vrcpl $v26[7], $v28[7]
    vrcph $v27[7], $v31[0]
    vmudn $v26, $v26, $v31[2]
    vmadh $v27, $v27, $v31[2]
    vmadn $v26, $v31, $v31[0]
    lqv $v23[0], 0x60($zero)
    vxor $v22, $v31, $v31
    vmudl $v24, $v26, $v28
    vmadm $v24, $v27, $v28
    vmadn $v24, $v26, $v29
    vmadh $v25, $v27, $v29
    vsubc $v24, $v22, $v24
    vsub $v25, $v23, $v25
    vmudl $v22, $v26, $v24
    vmadm $v23, $v27, $v24
    vmadn $v26, $v26, $v25
    vmadh $v27, $v27, $v25
    jr $31
    nop
ovl0_L_1058:
    jal dma_wait
    addi $27, $zero, 0x9A0
    lw $25, 0x0($27)
ovl0_L_1064:
    lw $24, 0x4($27)
    srl $1, $25, 29
    andi $1, $1, 0x6
    addi $27, $27, 0x8
    bgtz $1, L_1090
    andi $18, $25, 0x3FF
    addi $22, $zero, 0xAE0
    jal func_110C
    add $19, $24, $zero

; overlay ovl1: text 0x1008..0x1228, runs at IMEM 0x1720
.headersize 0x04001720 - orga()
    b ovl1_L_173C
    sh $31, 0x158($zero)
    nop
    nop
    ori $30, $zero, 0x18
    b L_10F0
    lh $21, 0xA0($zero)
ovl1_L_173C:
    sh $3, 0xC40($zero)
    sh $2, 0xC42($zero)
    sh $1, 0xC44($zero)
    sh $zero, 0xC46($zero)
    ori $7, $zero, 0xDB8
    ori $30, $zero, 0xC40
    ori $6, $zero, 0xC
    or $5, $30, $30
    xori $30, $30, 0x14
ovl1_L_1760:
    beqz $6, ovl1_L_190C
    lh $11, 0xA6($6)
    addi $6, $6, -0x2
    ori $17, $zero, 0x0
    or $18, $zero, $zero
    ori $2, $5, 0x0
    j ovl1_L_178C
    addi $14, $30, 0x2
ovl1_L_1780:
    and $8, $8, $11
    beq $8, $18, ovl1_L_17BC
    addi $2, $2, 0x2
ovl1_L_178C:
    or $20, $10, $zero
    sh $10, 0x0($14)
    addi $14, $14, 0x2
ovl1_L_1798:
    lh $10, 0x0($2)
    bnez $10, ovl1_L_1780
    lh $8, 0x24($10)
    addi $8, $17, -0x2
    bgtz $8, ovl1_L_1798
    ori $2, $5, 0x0
    beqz $8, ovl1_L_1760
    nop
    jr $24
ovl1_L_17BC:
    xor $18, $18, $11
    lh $8, 0xF6($17)
    addi $17, $17, 0x2
    jr $8
    lh $8, 0x102($zero)
    mtc2 $10, $v13[0]
    or $10, $20, $zero
    mfc2 $20, $v13[0]
    ori $14, $30, 0x0
    lh $8, 0xF8($zero)
    sh $8, 0x106($zero)
    addi $7, $7, 0x28
    sh $7, 0x0($14)
    sh $zero, 0x2($14)
    ldv $v9[0], 0x0($10)
    ldv $v10[0], 0x8($10)
    ldv $v4[0], 0x0($20)
    ldv $v5[0], 0x8($20)
    sll $8, $6, 2
    ldv $v1[0], 0x70($8)
    vmudh $v0, $v1, $v31[3]
    vmudn $v12, $v5, $v1
    vmadh $v11, $v4, $v1
    vmadn $v12, $v31, $v31[0]
    vmadn $v28, $v10, $v0
    vmadh $v29, $v9, $v0
    vmadn $v28, $v31, $v31[0]
    vaddc $v26, $v28, $v28[0q]
    vadd $v27, $v29, $v29[0q]
    vaddc $v28, $v26, $v26[1h]
    vadd $v29, $v27, $v27[1h]
    mfc2 $8, $v29[6]
    vrcph $v7[3], $v29[3]
    vrcpl $v3[3], $v28[3]
    vrcph $v7[3], $v31[0]
    vmudn $v3, $v3, $v31[2]
    bgez $8, ovl1_L_185C
    vmadh $v7, $v7, $v31[2]
    vmudn $v3, $v3, $v31[3]
    vmadh $v7, $v7, $v31[3]
ovl1_L_185C:
    veq $v7, $v7, $v31[0]
    vmrg $v3, $v3, $v31[3]
    vmudl $v28, $v28, $v3[3]
    vmadm $v29, $v29, $v3[3]
    jal ovl0_func_1000
    vmadn $v28, $v31, $v31[0]
    vaddc $v28, $v12, $v12[0q]
    vadd $v29, $v11, $v11[0q]
    vaddc $v12, $v28, $v28[1h]
    vadd $v11, $v29, $v29[1h]
    vmudl $v15, $v12, $v26
    vmadm $v15, $v11, $v26
    vmadn $v15, $v12, $v27
    vmadh $v8, $v11, $v27
    vmudl $v28, $v31, $v31[5]
    vmadl $v15, $v15, $v3[3]
    vmadm $v8, $v8, $v3[3]
    vmadn $v15, $v31, $v31[0]
    veq $v8, $v8, $v31[0]
    vmrg $v15, $v15, $v31[3]
    vne $v15, $v15, $v31[0]
    vmrg $v15, $v15, $v31[1]
    vnxor $v8, $v15, $v31[0]
    vaddc $v8, $v8, $v31[1]
    vadd $v29, $v29, $v29
    vmudl $v28, $v5, $v8[3h]
    vmadm $v29, $v4, $v8[3h]
    vmadl $v28, $v10, $v15[3h]
    vmadm $v29, $v9, $v15[3h]
    vmadn $v28, $v31, $v31[0]
    luv $v12[0], 0x10($10)
    luv $v11[0], 0x10($20)
    llv $v12[8], 0x14($10)
    llv $v11[8], 0x14($20)
    vmudm $v18, $v12, $v15[3]
    vmadm $v18, $v11, $v8[3]
    suv $v18[0], 0x0($7)
    sdv $v18[8], 0x8($7)
    ldv $v18[0], 0x8($7)
    jal func_1660
    lw $15, 0x0($7)
    mfc2 $10, $v13[0]
    j L_1414
    ori $9, $zero, 0x1
ovl1_L_190C:
    lh $8, 0x0($5)
    sh $5, 0x106($zero)
    addi $30, $24, 0x0
    lh $24, 0xFE($zero)
    sh $8, 0xB4($zero)
    lh $8, 0x106($zero)
    lh $3, 0xB4($zero)
    lh $2, 0x2($8)
    lh $1, 0x4($8)
    addi $8, $8, 0x2
    bnez $1, L_196C
    sh $8, 0x106($zero)
    jalr $30

; overlay ovl2: text 0x1228..0x13C0, runs at IMEM 0x1720
.headersize 0x04001720 - orga()
    ori $30, $zero, 0x10
    b L_10F0
    lh $21, 0x100($zero)
    lw $1, 0x12C($zero)
    sw $15, 0x0($7)
    sw $16, 0x4($7)
    bltz $1, ovl2_L_17C4
    lpv $v4[0], 0x0($7)
    luv $v7[0], 0x1D0($1)
    vxor $v27, $v27, $v27
ovl2_L_1748:
    vge $v7, $v7, $v31[0]
    lpv $v5[0], 0x1C0($1)
    vadd $v27, $v27, $v7
    luv $v7[0], 0x1B0($1)
    vor $v20, $v6, $v31[0]
    vmulf $v6, $v4, $v5
    vadd $v3, $v6, $v6[1q]
    vadd $v6, $v3, $v6[2h]
    vmulf $v7, $v7, $v6[0h]
    bgtz $1, ovl2_L_1748
    addi $1, $1, -0x20
    suv $v27[0], 0x0($7)
    andi $8, $3, 0x4
    sb $15, 0x3($7)
    sb $16, 0x7($7)
    lw $15, 0x0($7)
    beqz $8, L_1410
    lw $16, 0x4($7)
    andi $8, $3, 0x8
    lpv $v7[0], 0x90($29)
    ldv $v6[0], 0xA0($zero)
    vmadn $v20, $v7, $v20[0h]
    beqz $8, ovl2_L_17BC
    vmadm $v18, $v31, $v31[0]
    vmulf $v7, $v18, $v18
    vmulf $v7, $v7, $v18
    vmulf $v20, $v7, $v6[1]
    vmacf $v20, $v7, $v6[3]
    vmacf $v18, $v18, $v6[2]
ovl2_L_17BC:
    j L_1410
    vadd $v18, $v18, $v31[4]
ovl2_L_17C4:
    andi $1, $1, 0xFFF
    sw $1, 0x12C($zero)
    jal func_169C
    addi $8, $zero, 0x3E0
    ori $8, $zero, 0xDE0
    stv $v8[2], 0x10($8)
    stv $v8[4], 0x20($8)
    stv $v8[12], 0x30($8)
    stv $v8[14], 0x40($8)
    ltv $v8[14], 0x10($8)
    ltv $v8[12], 0x20($8)
    ltv $v8[4], 0x30($8)
    ltv $v8[2], 0x40($8)
    sdv $v12[8], 0x10($8)
    sdv $v13[8], 0x20($8)
    sdv $v14[8], 0x30($8)
    ldv $v12[0], 0x10($8)
    ldv $v13[0], 0x20($8)
    ldv $v14[0], 0x30($8)
ovl2_L_1810:
    lpv $v5[0], 0x1B8($1)
    vmulf $v5, $v5, $v31[4]
    vmudn $v6, $v12, $v5[0h]
    vmadn $v6, $v13, $v5[1h]
    vmadn $v6, $v14, $v5[2h]
    vmadm $v3, $v31, $v31[0]
    vmudm $v6, $v3, $v31[2]
    vmacf $v3, $v8, $v5[0h]
    vmacf $v3, $v9, $v5[1h]
    vmacf $v3, $v10, $v5[2h]
    vmadn $v6, $v31, $v31[0]
    vmudl $v5, $v6, $v6
    vmadm $v5, $v3, $v6
    vmadn $v5, $v6, $v3
    vmadh $v26, $v3, $v3
    vaddc $v7, $v5, $v5[1q]
    vadd $v4, $v26, $v26[1q]
    vaddc $v7, $v5, $v7[0h]
    vadd $v4, $v26, $v4[0h]
    vrsqh $v11[0], $v4[2]
    vrsql $v15[0], $v7[2]
    vrsqh $v11[0], $v31[0]
    vmudl $v15, $v15, $v30[3]
    vmadm $v11, $v11, $v30[3]
    vmadn $v15, $v31, $v31[0]
    vmudl $v7, $v6, $v15[0]
    vmadm $v7, $v3, $v15[0]
    vmadn $v7, $v6, $v11[0]
    vmadh $v4, $v3, $v11[0]
    vmadn $v7, $v31, $v31[0]
    ldv $v2[0], 0xF8($29)
    vge $v7, $v7, $v2[0]
    vlt $v7, $v7, $v2[1]
    vmudn $v7, $v7, $v2[2]
    spv $v7[0], 0x1C0($1)
    lw $8, 0x1C0($1)
    sw $8, 0x1C4($1)
    bgtz $1, ovl2_L_1810
    addi $1, $1, -0x20
    j func_1688
    lh $31, 0xA0($zero)
    nop

; overlay ovl3: text 0x13C0..0x1430, runs at IMEM 0x1720
.headersize 0x04001720 - orga()
    j ovl3_L_1740
    nop
    nop
    jal dma_wait
    ori $2, $zero, 0x4000
    mtc0 $2, sp_status
    break 0
    nop
ovl3_L_1740:
    ori $2, $zero, 0x1000
    lw $6, 0xFD0($zero)
    sw $28, 0xBE4($zero)
    sw $27, 0xBE8($zero)
    sw $26, 0xBEC($zero)
    sw $23, 0xBF0($zero)
    sw $6, 0xBFC($zero)
    lw $19, 0x108($zero)
    ori $20, $zero, 0x0
    ori $18, $zero, 0xBFF
    jal dma_start
    ori $17, $zero, 0x1
    jal dma_wait
    nop
    j L_10BC
    mtc0 $2, sp_status
    nop
    nop
    addiu $zero, $zero, -0x4111
    nop
.close

.create DATA_BIN, 0

.headersize 0x04000000 - orga()
    .word 0x00000000, 0x0F7F1080, 0x00000F80, 0x00871000  ; DMEM 0x000
    .word 0x00001008, 0x021F1720, 0x00001228, 0x01971720  ; DMEM 0x010
    .word 0x000013C0, 0x006F1720, 0x0FFAF006, 0x7FFF0000  ; DMEM 0x020
    .word 0x00000001, 0x0002FFFF, 0x40000004, 0x06330200  ; DMEM 0x030
    .word 0x7FFFFFF8, 0x00080040, 0x00208000, 0x01CCCCCC  ; DMEM 0x040
    .word 0x0001FFFF, 0x00010001, 0x0001FFFF, 0x00010001  ; DMEM 0x050
    .word 0x00020002, 0x00020002, 0x00020002, 0x00020002  ; DMEM 0x060
    .word 0x00010000, 0x00000001, 0x00000001, 0x00000001  ; DMEM 0x070
    .word 0x00010000, 0x0000FFFF, 0x00000001, 0x0000FFFF  ; DMEM 0x080
    .word 0x00000000, 0x0001FFFF, 0x00000000, 0x00010001  ; DMEM 0x090
    .word 0x172C7FFF, 0x571D3A0C, 0x00010002, 0x01000200  ; DMEM 0x0A0
    .word 0x40000040, 0x00001728  ; DMEM 0x0B0
; jump table: IMEM addresses of handlers
    .halfword dispatch_dma  ; DMEM 0x0B8
    .halfword next_command  ; DMEM 0x0BA
    .halfword dispatch_immediate  ; DMEM 0x0BC
    .halfword rdp_passthrough  ; DMEM 0x0BE
    .halfword next_command  ; DMEM 0x0C0
    .halfword cmd_G_MTX  ; DMEM 0x0C2
    .halfword next_command  ; DMEM 0x0C4
    .halfword cmd_G_MOVEMEM  ; DMEM 0x0C6
    .halfword cmd_G_VTX  ; DMEM 0x0C8
    .halfword next_command  ; DMEM 0x0CA
    .halfword cmd_G_DL  ; DMEM 0x0CC
    .halfword next_command  ; DMEM 0x0CE
    .halfword next_command  ; DMEM 0x0D0
    .halfword next_command  ; DMEM 0x0D2
    .halfword L_1F8C  ; DMEM 0x0D4
    .halfword L_12F8  ; DMEM 0x0D6
    .halfword L_11E4  ; DMEM 0x0D8
    .halfword L_1334  ; DMEM 0x0DA
    .halfword cmd_G_RDPHALF_2  ; DMEM 0x0DC
    .halfword cmd_G_RDPHALF_1  ; DMEM 0x0DE
    .halfword next_command  ; DMEM 0x0E0
    .halfword cmd_G_CLEARGEOMETRYMODE  ; DMEM 0x0E2
    .halfword cmd_G_SETGEOMETRYMODE  ; DMEM 0x0E4
    .halfword cmd_G_ENDDL  ; DMEM 0x0E6
    .halfword cmd_G_SETOTHERMODE_L  ; DMEM 0x0E8
    .halfword cmd_G_SETOTHERMODE_H  ; DMEM 0x0EA
    .halfword cmd_G_TEXTURE  ; DMEM 0x0EC
    .halfword cmd_G_MOVEWORD  ; DMEM 0x0EE
    .halfword cmd_G_POPMTX  ; DMEM 0x0F0
    .halfword cmd_G_CULLDL  ; DMEM 0x0F2
    .halfword cmd_G_TRI1  ; DMEM 0x0F4
    .halfword 0x1774  ; DMEM 0x0F6
    .word 0x177817D0, 0x17E41920, 0x173C1758, 0x10580000  ; DMEM 0x0F8
    .word 0x00000000, 0x00000000, 0x0000FFFF, 0x00000000  ; DMEM 0x108
    .word 0xEF080CFF  ; DMEM 0x118
    .fill 0x10  ; DMEM 0x11C
    .word 0x80000040, 0x00000000, 0x00000000, 0x40004000  ; DMEM 0x12C
    .fill 0x64  ; DMEM 0x13C
    .word 0x80000000, 0x80000000, 0x00000000, 0x00000000  ; DMEM 0x1A0
    .word 0x00800000, 0x00800000, 0x7F000000  ; DMEM 0x1B0
    .fill 0x1C  ; DMEM 0x1BC
    .word 0x007F0000  ; DMEM 0x1D8
    .fill 0x2C  ; DMEM 0x1DC
    .word 0xE0011FFF, 0x00040000, 0xFF000000, 0xFF000000  ; DMEM 0x208
    .fill 0x98  ; DMEM 0x218
    .ascii "RSP Gfx ucode F3DEX         1.21 Yoshitaka Yasumoto Nintendo."  ; DMEM 0x2B0
    .byte 0x00  ; DMEM 0x2ED
    .halfword 0x0000  ; DMEM 0x2EE
    .word 0x038001B0, 0x01D001F0, 0x02100230, 0x02500270  ; DMEM 0x2F0
    .word 0x029002B0, 0x02D00138, 0x04700480, 0x04900460  ; DMEM 0x300
    .word 0x012C0070, 0x01600390, 0x01F004A0, 0x011004A0  ; DMEM 0x310
    .word 0x04C804F0, 0x05180540, 0x05680590, 0x05B805E0  ; DMEM 0x320
    .word 0x06080630, 0x06580680, 0x06A806D0, 0x06F80720  ; DMEM 0x330
    .word 0x07480770, 0x079807C0, 0x07E80810, 0x08380860  ; DMEM 0x340
    .word 0x088808B0, 0x08D80900, 0x09280950, 0x09780000  ; DMEM 0x350
    .word 0x04040004, 0x02020002, 0x02040000, 0x04020000  ; DMEM 0x360
    .word 0x02020400, 0x04000000, 0x01000101  ; DMEM 0x370
    .fill 0x14  ; DMEM 0x37C
    .word 0x01000000, 0x00FF1940  ; DMEM 0x390
    .fill 0x468  ; DMEM 0x398
.close
