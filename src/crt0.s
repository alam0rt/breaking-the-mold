/*
 * Handwritten assembly from the original: the first two functions in the game.
 *
 * No compiler wrote these. They use the trapping add and sub, which gcc never
 * emits, and the second keeps s0-s3 in the scratchpad instead of on the stack.
 * port/decomp/mem/memset_entrypoint.c and port/decomp/blbacc/DecodeRLESpriteCore.c
 * say the same in C.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

/* void memset_entrypoint(void *dst, int size, int value)
 * dst must be word aligned if size is 16 or more. When size is a multiple of
 * 16 it also writes the byte after the end: the first store of the last loop
 * sits in the delay slot of the branch that skips the loop. */
glabel memset_entrypoint
    andi   $t0, $a2, 0xFF
    sll    $a2, $t0, 8
    or     $a2, $a2, $t0
    sll    $t0, $a2, 16
    or     $a2, $a2, $t0
    ori    $t0, $zero, 0x10
    ori    $t1, $zero, 0x1
    sub    $a1, $a1, $t0
    bltz   $a1, .Lfill_rest
     nop
    /* sixteen bytes at a time */
.Lfill16:
    sw     $a2, 0x0($a0)
    sw     $a2, 0x4($a0)
    sw     $a2, 0x8($a0)
    sw     $a2, 0xC($a0)
    sub    $a1, $a1, $t0
    bgez   $a1, .Lfill16
     add    $a0, $a0, $t0
    /* then one at a time */
.Lfill_rest:
    add    $a1, $a1, $t0
    beqz   $a1, .Lfill_done
.Lfill1:
     sb     $a2, 0x0($a0)
    add    $a0, $a0, $t1
    sub    $a1, $a1, $t1
    bnez   $a1, .Lfill1
     nop
.Lfill_done:
    jr     $ra
     nop
endlabel memset_entrypoint

/* int DecodeRLESpriteCore(void *, RleState *state, u16 rows)
 * Unpacks run-length coded pixels. A token holds a new-row bit, how many
 * pixels to skip (7 bits) and how many to copy (8 bits). Returns 1 when the
 * tokens run out, or 0 after `rows` new rows, with its place kept in state. */
glabel DecodeRLESpriteCore
    lui    $v1, 0x1F80
    sw     $s0, 0x4($v1)
    sw     $s1, 0x8($v1)
    sw     $s2, 0xC($v1)
    sw     $s3, 0x10($v1)
    /* t3 tokens left, t4 next token, t0 next pixel, t1 start of row, t6 stride, a0 out */
    lw     $t3, 0x0($a1)
    lw     $t4, 0xC($a1)
    lhu    $v0, 0x14($a1)
    lw     $t0, 0x10($a1)
    lw     $t1, 0x8($a1)
    lw     $t6, 0x4($a1)
    beqz   $v0, .Lright
     addu   $a0, $t1, $zero
    ori    $t5, $zero, 0xFFFF
    /* flipped: write right to left */
.Lleft_token:
    beqz   $t3, .Lreturn
     ori    $v0, $zero, 0x1
    lhu    $v1, 0x0($t4)
    nop
    andi   $v0, $v1, 0x7F00
    andi   $t2, $v1, 0xFF
    andi   $v1, $v1, 0x8000
    beqz   $v1, .Lleft_skip
     srl    $a3, $v0, 8
    addiu  $v0, $a2, -0x1
    addu   $a2, $v0, $zero
    andi   $v0, $v0, 0xFFFF
    beq    $v0, $t5, .Lout_of_rows
     nop
    addu   $t1, $t1, $t6
    addu   $a0, $t1, $zero
.Lleft_skip:
    andi   $v0, $a3, 0xFFFF
    subu   $a0, $a0, $v0
    addiu  $v0, $t2, -0x1
    addu   $a3, $v0, $zero
    andi   $v0, $v0, 0xFFFF
    beq    $v0, $t5, .Lleft_next
     nop
    addiu  $a3, $a3, -0x8
    bltz   $a3, .Lleft8_done
     nop
    /* eight pixels at a time */
.Lleft8:
    lbu    $v1, 0x0($t0)
    lbu    $t2, 0x1($t0)
    lbu    $t8, 0x2($t0)
    lbu    $t9, 0x3($t0)
    lbu    $s0, 0x4($t0)
    lbu    $s1, 0x5($t0)
    lbu    $s2, 0x6($t0)
    lbu    $s3, 0x7($t0)
    addiu  $t0, $t0, 0x8
    addiu  $a3, $a3, -0x8
    addiu  $a0, $a0, -0x8
    sb     $s3, 0x1($a0)
    sb     $s2, 0x2($a0)
    sb     $s1, 0x3($a0)
    sb     $s0, 0x4($a0)
    sb     $t9, 0x5($a0)
    sb     $t8, 0x6($a0)
    sb     $t2, 0x7($a0)
    bgez   $a3, .Lleft8
     sb     $v1, 0x8($a0)
.Lleft8_done:
    addiu  $a3, $a3, 0x8
    addiu  $a3, $a3, -0x4
    bltz   $a3, .Lleft4_done
     nop
    /* four */
.Lleft4:
    lbu    $v1, 0x0($t0)
    lbu    $t2, 0x1($t0)
    lbu    $t8, 0x2($t0)
    lbu    $t9, 0x3($t0)
    addiu  $t0, $t0, 0x4
    addiu  $a0, $a0, -0x4
    addiu  $a3, $a3, -0x4
    sb     $t9, 0x1($a0)
    sb     $t8, 0x2($a0)
    sb     $t2, 0x3($a0)
    bgez   $a3, .Lleft4
     sb     $v1, 0x4($a0)
.Lleft4_done:
    addiu  $a3, $a3, 0x4
    /* one */
.Lleft1:
    lbu    $v1, 0x0($t0)
    addiu  $t0, $t0, 0x1
    addiu  $a3, $a3, -0x1
    sb     $v1, 0x0($a0)
    bgez   $a3, .Lleft1
     addiu  $a0, $a0, -0x1
.Lleft_next:
    addiu  $t4, $t4, 0x2
    j      .Lleft_token
     addiu  $t3, $t3, -0x1
    /* not flipped: the same, left to right */
.Lright:
    ori    $t5, $zero, 0xFFFF
.Lright_token:
    beqz   $t3, .Lreturn
     ori    $v0, $zero, 0x1
    lhu    $v1, 0x0($t4)
    nop
    andi   $v0, $v1, 0x7F00
    andi   $t2, $v1, 0xFF
    andi   $v1, $v1, 0x8000
    beqz   $v1, .Lright_skip
     srl    $a3, $v0, 8
    addiu  $v0, $a2, -0x1
    addu   $a2, $v0, $zero
    andi   $v0, $v0, 0xFFFF
    beq    $v0, $t5, .Lout_of_rows
     nop
    addu   $t1, $t1, $t6
    addu   $a0, $t1, $zero
.Lright_skip:
    andi   $v0, $a3, 0xFFFF
    addu   $a0, $a0, $v0
    addiu  $v0, $t2, -0x1
    addu   $a3, $v0, $zero
    andi   $v0, $v0, 0xFFFF
    beq    $v0, $t5, .Lright_next
     nop
    addiu  $a3, $a3, -0x8
    bltz   $a3, .Lright8_done
     nop
.Lright8:
    lbu    $v1, 0x0($t0)
    lbu    $t2, 0x1($t0)
    lbu    $t8, 0x2($t0)
    lbu    $t9, 0x3($t0)
    lbu    $s0, 0x4($t0)
    lbu    $s1, 0x5($t0)
    lbu    $s2, 0x6($t0)
    lbu    $s3, 0x7($t0)
    addiu  $t0, $t0, 0x8
    addiu  $a3, $a3, -0x8
    sb     $v1, 0x0($a0)
    sb     $t2, 0x1($a0)
    sb     $t8, 0x2($a0)
    sb     $t9, 0x3($a0)
    sb     $s0, 0x4($a0)
    sb     $s1, 0x5($a0)
    sb     $s2, 0x6($a0)
    sb     $s3, 0x7($a0)
    bgez   $a3, .Lright8
     addiu  $a0, $a0, 0x8
.Lright8_done:
    addiu  $a3, $a3, 0x8
    addiu  $a3, $a3, -0x4
    bltz   $a3, .Lright4_done
     nop
.Lright4:
    lbu    $v1, 0x0($t0)
    lbu    $t2, 0x1($t0)
    lbu    $t8, 0x2($t0)
    lbu    $t9, 0x3($t0)
    addiu  $t0, $t0, 0x4
    addiu  $a3, $a3, -0x4
    sb     $v1, 0x0($a0)
    sb     $t2, 0x1($a0)
    sb     $t8, 0x2($a0)
    sb     $t9, 0x3($a0)
    bgez   $a3, .Lright4
     addiu  $a0, $a0, 0x4
.Lright4_done:
    addiu  $a3, $a3, 0x4
.Lright1:
    lbu    $v1, 0x0($t0)
    addiu  $t0, $t0, 0x1
    addiu  $a3, $a3, -0x1
    sb     $v1, 0x0($a0)
    bgez   $a3, .Lright1
     addiu  $a0, $a0, 0x1
.Lright_next:
    addiu  $t4, $t4, 0x2
    j      .Lright_token
     addiu  $t3, $t3, -0x1
    /* asked-for rows are done: save the place and return 0 if there is more */
.Lout_of_rows:
    beqz   $t3, .Lfinished
     addu   $v0, $zero, $zero
    sw     $t3, 0x0($a1)
    sw     $t4, 0xC($a1)
    sw     $t0, 0x10($a1)
    j      .Lreturn
     sw     $t1, 0x8($a1)
.Lfinished:
    ori    $v0, $zero, 0x1
.Lreturn:
    lui    $v1, 0x1F80
    lw     $s0, 0x4($v1)
    lw     $s1, 0x8($v1)
    lw     $s2, 0xC($v1)
    jr     $ra
     lw     $s3, 0x10($v1)
endlabel DecodeRLESpriteCore

/* An empty function; nothing calls it. */
glabel early_stub
    jr     $ra
     nop
endlabel early_stub
