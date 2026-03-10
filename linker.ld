/* JokelaOS Linker Script — i686, Multiboot2 */

ENTRY(_start)

SECTIONS
{
    /* Kernel loads at 1 MB — standard for x86 protected mode kernels */
    . = 1M;

    /* Multiboot header must be early in the binary */
    .multiboot ALIGN(8) :
    {
        *(.multiboot)
    }

    /* Code */
    .text ALIGN(4K) :
    {
        *(.text)
    }

    /* Read-only data */
    .rodata ALIGN(4K) :
    {
        *(.rodata)
    }

    /* Initialized data */
    .data ALIGN(4K) :
    {
        *(.data)
    }

    /* Uninitialized data (BSS) */
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss)
    }

    /* End of kernel — used by bump allocator */
    _kernel_end = .;
}
