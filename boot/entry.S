.set MB_ALIGN,    1<<0
.set MB_MEMINFO,  1<<1
.set MB_VIDEO,    1<<2
.set MB_FLAGS,    MB_ALIGN | MB_MEMINFO | MB_VIDEO
.set MB_MAGIC,    0x1BADB002
.set MB_CHECKSUM, -(MB_MAGIC + MB_FLAGS)

.section .multiboot
.align 4
.long MB_MAGIC
.long MB_FLAGS
.long MB_CHECKSUM
.long 0
.long 1024
.long 768
.long 32

.section .bss
.align 16
stack_bottom:
.skip 16384
stack_top:

.section .text
.global _start
.type _start, @function
_start:
    cli
    mov $stack_top, %esp
    xor %ebp, %ebp
    push %ebx
    push %eax
    call kernel_main
halt_loop:
    cli
    hlt
    jmp halt_loop
.size _start, . - _start
