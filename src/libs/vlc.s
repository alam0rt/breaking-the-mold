/*
 * Unpacks the film's variable-length codes, for the decoding chip to read.
 * Sony wrote this in assembly: it uses the trapping add, which gcc never
 * emits, and keeps its variables between the functions.
 *
 * Where a call stops because the buffer is full it saves the registers in
 * vlcPlace; a call with a null first argument goes on from there.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

vlcLimit:
    .word 0x00FFFFFF

glabel DecDCTvlcSize2
    lui    $t0, %hi(vlcLimit)
    addiu  $t0, $t0, %lo(vlcLimit)
    addi   $at, $a0, -0x1
    blez   $at, .Lno_limit
     lw     $v0, 0x0($t0)
    sll    $at, $a0, 1
    jr     $ra
     sw     $at, 0x0($t0)
.Lno_limit:
    lui    $at, (0xFFFFFF >> 16)
    ori    $at, $at, (0xFFFFFF & 0xFFFF)
    jr     $ra
     sw     $at, 0x0($t0)
endlabel DecDCTvlcSize2

glabel DecDCTvlc2
    lui    $t0, %hi(vlcLimit)
    addiu  $t0, $t0, %lo(vlcLimit)
    addi   $a2, $a2, 0x800
    lui    $at, (0x10000 >> 16)
    add    $a3, $a2, $at
    bnez   $a0, .Lfirst_call
     lw     $t1, 0x0($t0)
    lui    $t0, %hi(vlcPlace)
    addiu  $t0, $t0, %lo(vlcPlace)
    lw     $a0, 0x0($t0)
    lw     $a1, 0x4($t0)
    lw     $v0, 0x8($t0)
    lw     $v1, 0xC($t0)
    lw     $t4, 0x10($t0)
    lw     $t5, 0x14($t0)
    lw     $t7, 0x18($t0)
    lw     $t8, 0x1C($t0)
    lw     $t9, 0x20($t0)
    add    $t1, $t1, $t1
    bgez   $zero, .Lnext_code
     add    $t6, $a1, $t1
.Lfirst_call:
    add    $t5, $zero, $zero
    add    $t7, $zero, $zero
    add    $t8, $zero, $zero
    add    $t9, $zero, $zero
    add    $t1, $t1, $t1
    add    $t6, $a1, $t1
    lhu    $t0, 0x0($a0)
    lhu    $t1, 0x2($a0)
    lhu    $t4, 0x4($a0)
    lhu    $t2, 0x6($a0)
    lhu    $v0, 0x8($a0)
    lhu    $v1, 0xA($a0)
    addi   $t2, $t2, -0x3
    bltz   $t2, .Lversion_two
     sll    $t4, $t4, 10
    addi   $t5, $zero, 0x1
.Lversion_two:
    addi   $a0, $a0, 0xC
    sll    $v0, $v0, 16
    or     $v0, $v0, $v1
    or     $v1, $zero, $zero
    sh     $t0, 0x0($a1)
    sh     $t1, 0x2($a1)
    addi   $a1, $a1, 0x2
.Lblock_start:
    beqz   $t5, .Lold_format
     srl    $t0, $v0, 22
    xori   $at, $t0, 0x3FF
    beqz   $at, .Lend_of_frame
     addi   $a1, $a1, 0x2
    addi   $at, $t5, -0x3
    bltz   $at, .Lpick_table
     addi   $at, $a2, -0x400
    addi   $at, $at, -0x400
.Lpick_table:
    srl    $t0, $v0, 24
    sll    $t0, $t0, 2
    add    $t0, $t0, $at
    lhu    $t1, 0x0($t0)
    lhu    $t2, 0x2($t0)
    and    $t0, $zero, $zero
    beqz   $t2, .Ldc_read
     sllv   $v0, $v0, $t1
    addi   $at, $zero, 0x20
    sub    $at, $at, $t2
    srlv   $t0, $v0, $at
    bltz   $v0, .Ladd_sign
     sllv   $v0, $v0, $t2
    addi   $t3, $zero, -0x1
    srlv   $t3, $t3, $at
    sub    $t0, $t0, $t3
.Ladd_sign:
    add    $v1, $v1, $t2
.Ldc_read:
    add    $v1, $v1, $t1
    andi   $at, $v1, 0x10
    beqz   $at, .Ldc_got_bits
     andi   $v1, $v1, 0xF
    lhu    $t1, 0x0($a0)
    addi   $a0, $a0, 0x2
    sllv   $t1, $t1, $v1
    or     $v0, $v0, $t1
.Ldc_got_bits:
    addi   $at, $t5, -0x2
    bgtz   $at, .Lluminance
     add    $t1, $t9, $t0
    beqz   $at, .Lsecond_kind
     add    $t1, $t8, $t0
    add    $t1, $t7, $t0
    bgez   $zero, .Lstore_dc
     add    $t7, $t7, $t0
.Lsecond_kind:
    bgez   $zero, .Lstore_dc
     add    $t8, $t8, $t0
.Lluminance:
    add    $t9, $t9, $t0
.Lstore_dc:
    sll    $t1, $t1, 2
    andi   $t1, $t1, 0x3FF
    or     $t1, $t4, $t1
    addi   $t5, $t5, 0x1
    addi   $at, $t5, -0x7
    bnez   $at, .Lcheck_room
     sh     $t1, 0x0($a1)
    bgez   $zero, .Lcheck_room
     addi   $t5, $t5, -0x6
.Lold_format:
    xori   $at, $t0, 0x1FF
    beqz   $at, .Lend_of_frame
     addi   $a1, $a1, 0x2
    sll    $v0, $v0, 10
    addi   $v1, $v1, 0xA
    andi   $at, $v1, 0x10
    beqz   $at, .Lold_got_bits
     andi   $v1, $v1, 0xF
    lhu    $t1, 0x0($a0)
    addi   $a0, $a0, 0x2
    sllv   $t1, $t1, $v1
    or     $v0, $v0, $t1
.Lold_got_bits:
    or     $t0, $t4, $t0
    sh     $t0, 0x0($a1)
.Lcheck_room:
    subu   $at, $a1, $t6
    bgez   $at, .Lstop_here
     addi   $a1, $a1, 0x2
.Lnext_code:
    srl    $t0, $v0, 19
    sll    $t0, $t0, 3
    add    $t0, $t0, $a2
    lw     $t1, 0x0($t0)
    nop
    bnez   $t1, .Lshort_code
     andi   $at, $t1, 0xFF
    sll    $v0, $v0, 8
    addi   $v1, $v1, 0x8
    andi   $at, $v1, 0x10
    beqz   $at, .Llong_code
     andi   $v1, $v1, 0xF
    lhu    $t0, 0x0($a0)
    addi   $a0, $a0, 0x2
    sllv   $t0, $t0, $v1
    or     $v0, $v0, $t0
.Llong_code:
    srl    $t0, $v0, 23
    sll    $t0, $t0, 2
    add    $t0, $t0, $a3
    lw     $t1, 0x0($t0)
    add    $t3, $zero, $zero
    bgez   $zero, .Lskip_code
     andi   $at, $t1, 0xFF
.Lshort_code:
    lw     $t3, 0x4($t0)
.Lskip_code:
    sllv   $v0, $v0, $at
    add    $v1, $v1, $at
    andi   $at, $v1, 0x10
    beqz   $at, .Lwrite_codes
     andi   $v1, $v1, 0xF
    lhu    $t0, 0x0($a0)
    addi   $a0, $a0, 0x2
    sllv   $t0, $t0, $v1
    or     $v0, $v0, $t0
.Lwrite_codes:
    srl    $t1, $t1, 16
    xori   $at, $t1, 0x7C1F
    beqz   $at, .Lescape
     xori   $at, $t1, 0xFE00
    beqz   $at, .Lblock_start
     sh     $t1, 0x0($a1)
    beqz   $t3, .Lnext_code
     addi   $a1, $a1, 0x2
    andi   $t2, $t3, 0xFFFF
    xori   $at, $t2, 0x7C1F
    beqz   $at, .Lescape
     xori   $at, $t2, 0xFE00
    beqz   $at, .Lblock_start
     sh     $t2, 0x0($a1)
    srl    $t2, $t3, 16
    beqz   $t2, .Lnext_code
     addi   $a1, $a1, 0x2
    xori   $at, $t2, 0x7C1F
    beqz   $at, .Lescape
     xori   $at, $t2, 0xFE00
    beqz   $at, .Lblock_start
     sh     $t2, 0x0($a1)
    bgez   $zero, .Lnext_code
     addi   $a1, $a1, 0x2
.Lescape:
    srl    $t0, $v0, 16
    sh     $t0, 0x0($a1)
    addi   $a1, $a1, 0x2
    lhu    $t0, 0x0($a0)
    addi   $a0, $a0, 0x2
    sll    $v0, $v0, 16
    sllv   $t0, $t0, $v1
    bgez   $zero, .Lnext_code
     or     $v0, $v0, $t0
.Lend_of_frame:
    ori    $t0, $zero, 0xFE00
    addi   $v0, $zero, 0x40
.Lpad_frame:
    sh     $t0, 0x0($a1)
    addi   $a1, $a1, 0x2
    bnez   $v0, .Lpad_frame
     addi   $v0, $v0, -0x1
    mfc0   $t1, $12
    nop
    lui    $at, (0x20000 >> 16)
    or     $t1, $t1, $at
    mtc0   $t1, $12
    jr     $ra
     add    $v0, $zero, $zero
.Lstop_here:
    lui    $t0, %hi(vlcPlace)
    addiu  $t0, $t0, %lo(vlcPlace)
    sw     $a0, 0x0($t0)
    sw     $a1, 0x4($t0)
    sw     $v0, 0x8($t0)
    sw     $v1, 0xC($t0)
    sw     $t4, 0x10($t0)
    sw     $t5, 0x14($t0)
    sw     $t7, 0x18($t0)
    sw     $t8, 0x1C($t0)
    sw     $t9, 0x20($t0)
    jr     $ra
     addi   $v0, $zero, 0x1
endlabel DecDCTvlc2
vlcPlace:
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
