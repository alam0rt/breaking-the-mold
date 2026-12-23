#ifndef LIBS_BIOS_H
#define LIBS_BIOS_H

/*
 * A call into the console's BIOS: load the routine's number and jump to the
 * table at 0xA0, 0xB0 or 0xC0. Sony's libraries had these in
 * assembly, each padded to four instructions.
 */
#define BIOS_CALL(name, table, number)                     \
    __asm__(".text # maspsx-keep\n"                        \
            ".align 2 # maspsx-keep\n"                     \
            ".set noreorder # maspsx-keep\n"               \
            ".globl " #name " # maspsx-keep\n"             \
            ".type " #name ", @function # maspsx-keep\n"   \
            #name ": # maspsx-keep\n"                      \
            "li $10, " #table " # maspsx-keep\n"           \
            "jr $10 # maspsx-keep\n"                       \
            "li $9, " #number " # maspsx-keep\n"           \
            ".size " #name ", . - " #name " # maspsx-keep\n" \
            "nop # maspsx-keep\n"                         \
            ".set reorder # maspsx-keep\n")

#endif
