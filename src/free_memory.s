/*
 * Handwritten assembly from the original.
 *
 * ProgEnd returns the address of D_800AE3E0, the end of the program and the
 * start of free memory (the prototype prints a "ProgEnd"). The original
 * has no instruction for the delay slot of its jr: the slot is the first
 * instruction of the next function, a load into $v0. A load is not visible
 * until one instruction later, so the caller still reads the address.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

glabel ProgEnd
    lui    $v0, %hi(D_800AE3E0)
    addiu  $v0, $v0, %lo(D_800AE3E0)
    jr     $ra
endlabel ProgEnd
