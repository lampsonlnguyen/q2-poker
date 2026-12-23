/* the packed art, straight from the file */
    .section .rodata
    .globl blob
    .balign 16
blob:
    .incbin "assets.bin"
    .byte 0
#if defined(__linux__) && !defined(__mips__)
    .section .note.GNU-stack,"",%progbits
#endif
