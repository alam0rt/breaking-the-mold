/*
 * Sony's geometry library: small functions around the geometry chip, written
 * in assembly. The square roots and sines that go with them are in libgte.c.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

/* The library's stamp: "Ps", its number and its version. */
    .word  0x15097350, 0x00409F9C

/* Turns the geometry chip on and sets its usual values. */
glabel InitGeom
    lui    $at, %hi(D_800A01F0)
    sw     $ra, %lo(D_800A01F0)($at)
    jal    patch_gte
     nop
    lui    $ra, %hi(D_800A01F0)
    lw     $ra, %lo(D_800A01F0)($ra)
    nop
    mfc0   $v0, $12
    lui    $v1, (0x40000000 >> 16)
    or     $v0, $v0, $v1
    mtc0   $v0, $12
    nop
    addiu  $t0, $zero, 0x155
    ctc2   $t0, $29
    nop
    addiu  $t0, $zero, 0x100
    ctc2   $t0, $30
    nop
    addiu  $t0, $zero, 0x3E8
    ctc2   $t0, $26
    nop
    addiu  $t0, $zero, -0x1062
    ctc2   $t0, $27
    nop
    lui    $t0, (0x1400000 >> 16)
    ctc2   $t0, $28
    nop
    ctc2   $zero, $24
    ctc2   $zero, $25
    nop
    jr     $ra
     nop
endlabel InitGeom
    nop
    nop

/* void SetRotMatrix(MATRIX *m) */
glabel SetRotMatrix
    lw     $t0, 0x0($a0)
    lw     $t1, 0x4($a0)
    lw     $t2, 0x8($a0)
    lw     $t3, 0xC($a0)
    lw     $t4, 0x10($a0)
    ctc2   $t0, $0
    ctc2   $t1, $1
    ctc2   $t2, $2
    ctc2   $t3, $3
    ctc2   $t4, $4
    jr     $ra
     nop
endlabel SetRotMatrix

/* void SetTransMatrix(MATRIX *m) */
glabel SetTransMatrix
    lw     $t0, 0x14($a0)
    lw     $t1, 0x18($a0)
    lw     $t2, 0x1C($a0)
    ctc2   $t0, $5
    ctc2   $t1, $6
    ctc2   $t2, $7
    jr     $ra
     nop
endlabel SetTransMatrix

/* void LightColor(VECTOR *light, VECTOR *colour) */
glabel LightColor
    lwc2   $9, 0x0($a0)
    lwc2   $10, 0x4($a0)
    lwc2   $11, 0x8($a0)
    nop
    mvmva  1, 2, 3, 1, 1
    swc2   $9, 0x0($a1)
    swc2   $10, 0x4($a1)
    swc2   $11, 0x8($a1)
    jr     $ra
     nop
endlabel LightColor

/* void DpqColorLight(VECTOR *light, CVECTOR *colour, s32 depth, CVECTOR *out) */
glabel DpqColorLight
    lwc2   $9, 0x0($a0)
    lwc2   $10, 0x4($a0)
    lwc2   $11, 0x8($a0)
    lwc2   $6, 0x0($a1)
    mtc2   $a2, $8
    nop
    dpcl
    swc2   $22, 0x0($a3)
    jr     $ra
     nop
endlabel DpqColorLight

/* void DpqColor3(CVECTOR *a, CVECTOR *b, CVECTOR *c, s32 depth, CVECTOR *outA, CVECTOR *outB, CVECTOR *outC) */
glabel DpqColor3
    lwc2   $20, 0x0($a0)
    lwc2   $21, 0x0($a1)
    lwc2   $22, 0x0($a2)
    lwc2   $6, 0x0($a2)
    mtc2   $a3, $8
    nop
    dpct
    lw     $t0, 0x10($sp)
    lw     $t1, 0x14($sp)
    lw     $t2, 0x18($sp)
    swc2   $20, 0x0($t0)
    swc2   $21, 0x0($t1)
    swc2   $22, 0x0($t2)
    jr     $ra
     nop
endlabel DpqColor3

/* void Intpl(VECTOR *v, s32 depth, CVECTOR *out) */
glabel Intpl
    lwc2   $9, 0x0($a0)
    lwc2   $10, 0x4($a0)
    lwc2   $11, 0x8($a0)
    mtc2   $a1, $8
    nop
    intpl
    swc2   $22, 0x0($a2)
    jr     $ra
     nop
endlabel Intpl

/* VECTOR *Square12(VECTOR *v, VECTOR *out) */
glabel Square12
    lwc2   $9, 0x0($a0)
    lwc2   $10, 0x4($a0)
    lwc2   $11, 0x8($a0)
    nop
    sqr    1
    swc2   $25, 0x0($a1)
    swc2   $26, 0x4($a1)
    swc2   $27, 0x8($a1)
    jr     $ra
     addu   $v0, $a1, $zero
endlabel Square12

/* VECTOR *Square0(VECTOR *v, VECTOR *out) */
glabel Square0
    lwc2   $9, 0x0($a0)
    lwc2   $10, 0x4($a0)
    lwc2   $11, 0x8($a0)
    nop
    sqr    0
    swc2   $25, 0x0($a1)
    swc2   $26, 0x4($a1)
    swc2   $27, 0x8($a1)
    jr     $ra
     addu   $v0, $a1, $zero
endlabel Square0

/* s32 AverageZ3(s32 z0, s32 z1, s32 z2) */
glabel AverageZ3
    mtc2   $a0, $17
    mtc2   $a1, $18
    mtc2   $a2, $19
    nop
    avsz3
    mfc2   $v0, $7
    jr     $ra
     nop
endlabel AverageZ3

/* s32 AverageZ4(s32 z0, s32 z1, s32 z2, s32 z3) */
glabel AverageZ4
    mtc2   $a0, $16
    mtc2   $a1, $17
    mtc2   $a2, $18
    mtc2   $a3, $19
    nop
    avsz4
    mfc2   $v0, $7
    jr     $ra
     nop
endlabel AverageZ4

/* void OuterProduct12(VECTOR *a, VECTOR *b, VECTOR *out) */
glabel OuterProduct12
    cfc2   $t5, $0
    cfc2   $t6, $2
    cfc2   $t7, $4
    lw     $t0, 0x0($a0)
    lw     $t1, 0x4($a0)
    lw     $t2, 0x8($a0)
    ctc2   $t0, $0
    ctc2   $t1, $2
    ctc2   $t2, $4
    lwc2   $11, 0x8($a1)
    lwc2   $9, 0x0($a1)
    lwc2   $10, 0x4($a1)
    nop
    op     1
    swc2   $25, 0x0($a2)
    swc2   $26, 0x4($a2)
    swc2   $27, 0x8($a2)
    ctc2   $t5, $0
    ctc2   $t6, $2
    ctc2   $t7, $4
    jr     $ra
     nop
endlabel OuterProduct12

/* void OuterProduct0(VECTOR *a, VECTOR *b, VECTOR *out) */
glabel OuterProduct0
    cfc2   $t5, $0
    cfc2   $t6, $2
    cfc2   $t7, $4
    lw     $t0, 0x0($a0)
    lw     $t1, 0x4($a0)
    lw     $t2, 0x8($a0)
    ctc2   $t0, $0
    ctc2   $t1, $2
    ctc2   $t2, $4
    lwc2   $11, 0x8($a1)
    lwc2   $9, 0x0($a1)
    lwc2   $10, 0x4($a1)
    nop
    op     0
    swc2   $25, 0x0($a2)
    swc2   $26, 0x4($a2)
    swc2   $27, 0x8($a2)
    ctc2   $t5, $0
    ctc2   $t6, $2
    ctc2   $t7, $4
    jr     $ra
     nop
endlabel OuterProduct0

/* s32 Lzc(s32 x): how many of the top bits are the same as the first */
glabel Lzc
    mtc2   $a0, $30
    nop
    nop
    mfc2   $v0, $31
    jr     $ra
     nop
endlabel Lzc
    nop

/* void RotTrans(SVECTOR *v, VECTOR *out, s32 *flags) */
glabel RotTrans
    lwc2   $0, 0x0($a0)
    lwc2   $1, 0x4($a0)
    nop
    mvmva  1, 0, 0, 0, 0
    swc2   $25, 0x0($a1)
    swc2   $26, 0x4($a1)
    swc2   $27, 0x8($a1)
    cfc2   $v0, $31
    jr     $ra
     sw     $v0, 0x0($a2)
endlabel RotTrans
    nop
    nop

/* MATRIX *RotMatrixZ(s32 angle, MATRIX *m): 4096 is a full turn */
glabel RotMatrixZ
    addu   $t7, $a0, $zero
    addu   $v0, $a1, $zero
    bgez   $t7, .Lpositive_angle
     andi   $t9, $t7, 0xFFF
    negu   $t7, $t7
    bgez   $t7, .Lnegative_angle
     andi   $t7, $t7, 0xFFF
.Lnegative_angle:
    sll    $t8, $t7, 2
    lui    $t9, %hi(D_800A0200)
    addu   $t9, $t9, $t8
    lw     $t9, %lo(D_800A0200)($t9)
    nop
    sll    $t6, $t9, 16
    sra    $t6, $t6, 16
    negu   $t1, $t6
    j      .Lturn
     sra    $t0, $t9, 16
.Lpositive_angle:
    sll    $t8, $t9, 2
    lui    $t9, %hi(D_800A0200)
    addu   $t9, $t9, $t8
    lw     $t9, %lo(D_800A0200)($t9)
    nop
    sll    $t8, $t9, 16
    sra    $t1, $t8, 16
    sra    $t0, $t9, 16
.Lturn:
    lh     $t2, 0x0($a1)
    lh     $t5, 0x6($a1)
    multu  $t0, $t2
    lh     $t3, 0x2($a1)
    lh     $t6, 0x8($a1)
    mflo   $t8
    lh     $t4, 0x4($a1)
    lh     $t7, 0xA($a1)
    multu  $t1, $t5
    nop
    nop
    mflo   $t9
    subu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    multu  $t0, $t3
    sh     $t8, 0x0($a1)
    nop
    mflo   $t8
    nop
    nop
    multu  $t1, $t6
    nop
    nop
    mflo   $t9
    subu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    multu  $t0, $t4
    sh     $t8, 0x2($a1)
    nop
    mflo   $t8
    nop
    nop
    multu  $t1, $t7
    nop
    nop
    mflo   $t9
    subu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    multu  $t1, $t2
    sh     $t8, 0x4($a1)
    nop
    mflo   $t8
    nop
    nop
    multu  $t0, $t5
    nop
    nop
    mflo   $t9
    addu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    multu  $t1, $t3
    sh     $t8, 0x6($a1)
    nop
    mflo   $t8
    nop
    nop
    multu  $t0, $t6
    nop
    nop
    mflo   $t9
    addu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    multu  $t1, $t4
    sh     $t8, 0x8($a1)
    nop
    mflo   $t8
    nop
    nop
    multu  $t0, $t7
    nop
    nop
    mflo   $t9
    addu   $t9, $t8, $t9
    sra    $t8, $t9, 12
    sh     $t8, 0xA($a1)
    jr     $ra
     nop
    nop
    nop
endlabel RotMatrixZ

/* Copies gtePatch into the BIOS exception handler (table 0xB0, routine 0x56). */
glabel patch_gte
    lui    $at, %hi(D_800A6154)
    sw     $ra, %lo(D_800A6154)($at)
    jal    EnterCriticalSection
     nop
    addiu  $t2, $zero, 0xB0
    jalr   $t2
     addiu  $t1, $zero, 0x56
    lui    $t2, %hi(gtePatch)
    lui    $t1, %hi(gtePatchEnd)
    lw     $v0, 0x18($v0)
    addiu  $t2, $t2, %lo(gtePatch)
    addiu  $t1, $t1, %lo(gtePatchEnd)
.Lcopy_patch:
    lw     $v1, 0x0($t2)
    addiu  $t2, $t2, 0x4
    addiu  $v0, $v0, 0x4
    bne    $t2, $t1, .Lcopy_patch
     sw     $v1, -0x4($v0)
    jal    FlushCache
     nop
    jal    ExitCriticalSection
     nop
    lui    $ra, %hi(D_800A6154)
    lw     $ra, %lo(D_800A6154)($ra)
    nop
    jr     $ra
     nop
endlabel patch_gte

/* What patch_gte copies over the start of the BIOS exception handler. */
gtePatch:
    nop
    nop
    addiu  $k0, $zero, 0x100
    lw     $k0, 0x8($k0)
    nop
    lw     $k0, 0x0($k0)
    nop
    addi   $k0, $k0, 0x8
    sw     $at, 0x4($k0)
    sw     $v0, 0x8($k0)
    sw     $v1, 0xC($k0)
    sw     $ra, 0x7C($k0)
    mfc0   $v0, $13
    nop
gtePatchEnd:
