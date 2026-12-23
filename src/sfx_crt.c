/* Program entry for q2-poker-sfx, which links the Q2's glibc 2.28 directly.
 * Debian's crt1.o is not built for the Q2's NaN-2008 ABI, so this does its one
 * job: the kernel leaves argc at 0($sp) and argv after it, the dynamic loader
 * leaves its finaliser in $v0, and glibc's __libc_start_main(main, argc, argv,
 * init, fini, rtld_fini, stack_end) does the rest (o32: the first four in
 * $a0-$a3, the rest on the stack from 16($sp)). No init: nothing here needs
 * constructors. */
__asm__(".set noreorder\n"
        ".globl __start\n"
        "__start:\n"
        "  lui   $28, %hi(_gp)\n"
        "  addiu $28, $28, %lo(_gp)\n"
        "  move  $31, $0\n"            /* no return address: the bottom of the stack */
        "  lw    $5, 0($29)\n"         /* argc */
        "  addiu $6, $29, 4\n"         /* argv */
        "  li    $8, -8\n"
        "  and   $29, $29, $8\n"       /* 8-byte aligned */
        "  addiu $29, $29, -32\n"      /* argument area */
        "  lui   $4, %hi(main)\n"
        "  addiu $4, $4, %lo(main)\n"
        "  move  $7, $0\n"             /* init */
        "  sw    $0, 16($29)\n"        /* fini */
        "  sw    $2, 20($29)\n"        /* rtld_fini */
        "  sw    $29, 24($29)\n"       /* stack_end */
        "  lw    $25, %call16(__libc_start_main)($28)\n"
        "  jalr  $25\n"
        "  nop\n"
        "1: b 1b\n"
        "  nop\n"
        ".set reorder\n");
/* glibc reads this marker from crt1.o to pick its current stdio ABI */
const int _IO_stdin_used = 0x20001;
