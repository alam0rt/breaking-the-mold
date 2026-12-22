/*
 * Calls into the console's BIOS, from Sony's C library. Each one loads the
 * number of a routine and jumps to the BIOS at 0xA0; the library shipped these
 * as assembly.
 */
.include "macro.inc"
.set noat
.set noreorder
.section .text, "ax"

glabel strcmp
    addiu  $t2, $zero, 0xA0
    jr     $t2
     addiu  $t1, $zero, 0x17
endlabel strcmp
    nop

glabel memcpy
    addiu  $t2, $zero, 0xA0
    jr     $t2
     addiu  $t1, $zero, 0x2A
endlabel memcpy
    nop

glabel rand
    addiu  $t2, $zero, 0xA0
    jr     $t2
     addiu  $t1, $zero, 0x2F
endlabel rand
    nop

glabel srand
    addiu  $t2, $zero, 0xA0
    jr     $t2
     addiu  $t1, $zero, 0x30
endlabel srand
    nop

