/* Addresses in GE lists. A PSP address has 28 bits: 24 in the command and 4 in the BASE register. Host memory goes further (the page has
   1 GB and starts at 128 MB), so the port puts the high 8 bits into BASE, which has room for them (src/BOOT/dl.c, libgu*.c, font.c). */
#ifndef GE_ADDR_H
#define GE_ADDR_H

/* the address of a command with the argument `d`: BASE, the command and the OFFSET or ORIGIN register */
static inline unsigned int ge_address(unsigned int base, unsigned int d, unsigned int offset)
{
    return ((base & 0xFF0000) << 8 | d) + offset;
}

/* Lists that still carry 4 high bits: the rest is that of the list itself (`pc`) when both are in the same part of the memory. */
static inline unsigned int ge_complete(unsigned int a, unsigned int pc)
{
    if (!(a & 0xF0000000) && (pc & 0xF0000000) && !((pc ^ a) & 0x0F000000))
        a |= pc & 0xF0000000;
    return a;
}

#endif
