/*
 * What runs before main(), written in assembly by Sony.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

/* Where the BIOS starts the game: clears the variables, sets up the stack and
 * the heap, and calls main(). */
glabel start
    lui    $v0, %hi(g_pCurrentInputState)
    addiu  $v0, $v0, %lo(g_pCurrentInputState)
    lui    $v1, %hi(D_800AE3E0)
    addiu  $v1, $v1, %lo(D_800AE3E0)
.Lclear_bss:
    sw     $zero, 0x0($v0)
    addiu  $v0, $v0, 0x4
    sltu   $at, $v0, $v1
    bnez   $at, .Lclear_bss
     nop
    lui    $v0, %hi(_ramsize)
    lw     $v0, %lo(_ramsize)($v0)
    nop
    addi   $v0, $v0, -0x8
    lui    $t0, %hi(0x80000004)
    or     $sp, $v0, $t0
    lui    $a0, %hi(D_800AE3E0)
    addiu  $a0, $a0, %lo(D_800AE3E0)
    sll    $a0, $a0, 3
    srl    $a0, $a0, 3
    lui    $v1, %hi(_stacksize)
    lw     $v1, %lo(_stacksize)($v1)
    nop
    subu   $a1, $v0, $v1
    subu   $a1, $a1, $a0
    lui    $at, %hi(D_800A5164)
    sw     $a1, %lo(D_800A5164)($at)
    or     $a0, $a0, $t0
    lui    $at, %hi(D_800A5160)
    sw     $a0, %lo(D_800A5160)($at)
    lui    $at, %hi(D_800A6164)
    sw     $ra, %lo(D_800A6164)($at)
    lui    $gp, %hi(_gp)
    addiu  $gp, $gp, %lo(_gp)
    addu   $fp, $sp, $zero
    jal    InitHeap
     addi   $a0, $a0, %lo(0x80000004)
    lui    $ra, %hi(D_800A6164)
    lw     $ra, %lo(D_800A6164)($ra)
    nop
    jal    main
     nop
    break  0, 1
endlabel start

/* main() calls this first: runs the constructors of the global objects, once. */
glabel __main
    lui    $t0, %hi(D_800A515C)
    lw     $t0, %lo(D_800A515C)($t0)
    addiu  $sp, $sp, -0x10
    sw     $s0, 0x4($sp)
    sw     $s1, 0x8($sp)
    sw     $ra, 0xC($sp)
    bnez   $t0, .Lconstructed
     ori    $t0, $zero, 0x1
    lui    $at, %hi(D_800A515C)
    sw     $t0, %lo(D_800A515C)($at)
    lui    $s0, %hi(globalConstructors)
    addiu  $s0, $s0, %lo(globalConstructors)
    lui    $s1, %hi(4)
    addiu  $s1, $s1, %lo(4)
    beqz   $s1, .Lconstructed
     nop
.Lconstruct:
    lw     $t0, 0x0($s0)
    addiu  $s0, $s0, 0x4
    jalr   $t0
     addiu  $s1, $s1, -0x1
    bnez   $s1, .Lconstruct
     nop
.Lconstructed:
    lw     $ra, 0xC($sp)
    lw     $s1, 0x8($sp)
    lw     $s0, 0x4($sp)
    addiu  $sp, $sp, 0x10
    jr     $ra
     nop
endlabel __main

/* And the destructors, at the end. */
glabel do_global_dtors
    lui    $t0, %hi(D_800A515C)
    lw     $t0, %lo(D_800A515C)($t0)
    addiu  $sp, $sp, -0x10
    sw     $s0, 0x4($sp)
    sw     $s1, 0x8($sp)
    sw     $ra, 0xC($sp)
    beqz   $t0, .Ldestroyed
     nop
    lui    $s0, %hi(globalDestructors)
    addiu  $s0, $s0, %lo(globalDestructors)
    lui    $s1, %hi(3)
    addiu  $s1, $s1, %lo(3)
    beqz   $s1, .Ldestroyed
     nop
.Ldestroy:
    lw     $t0, 0x0($s0)
    addiu  $s0, $s0, 0x4
    jalr   $t0
     addiu  $s1, $s1, -0x1
    bnez   $s1, .Ldestroy
     nop
.Ldestroyed:
    lw     $ra, 0xC($sp)
    lw     $s1, 0x8($sp)
    lw     $s0, 0x4($sp)
    addiu  $sp, $sp, 0x10
    jr     $ra
     nop
endlabel do_global_dtors
