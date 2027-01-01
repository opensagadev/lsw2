#pragma once

/* A marker for the program that protects the disc: it finds the tag and the number in the finished program. The first
 * two bytes jump over the rest. Every use puts inline assembly into a function, so only the functions that have the
 * markers in the original may use it. */
#define PROTECT_TAG                                                                                                                        \
    __asm _emit 'M' __asm _emit 'a' __asm _emit '0' __asm _emit 'W' __asm _emit 'y' __asm _emit 'G' __asm _emit '1' __asm _emit 'k' __asm _emit 'm'
#define PROTECT_MARK(kind, number)                                                                                                         \
    __asm _emit 0xeb __asm _emit 0x0e PROTECT_TAG __asm _emit kind __asm _emit number __asm _emit 0 __asm _emit 0 __asm _emit 0
#define PROTECT_BEGIN(number) PROTECT_MARK('!', number)
#define PROTECT_END(number) PROTECT_MARK('"', number)
