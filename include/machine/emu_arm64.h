/* SPDX-License-Identifier: Apache-2.0 */
#ifndef MACHINE_EMU_ARM64_H
#define MACHINE_EMU_ARM64_H

/*
 * The ARM64 part of machine/emu.h, which includes this file.
 *
 * The CPU describes a stage 2 abort of a load or store of one general register
 * in ESR_EL2, so the hypervisor completes it without the instruction. Forms
 * with writeback, exclusive, atomic and SIMD forms and pairs come without that
 * description, see DDI0487 section D24.2.46. An emulator needs the instruction
 * for them and may refuse them with a fault in the guest.
 */

#define EMU_FLAGS UINT64_C(0xf0000000)
#define EMU_ADDRESS_REGISTERS 32

/* X1 holds EMU_OPERAND by default. X27 and X28 belong to the helper. */
struct emu_regs {
    uint64_t x[31], sp;
    uint64_t v[4]; /* V0 and V1, each with the lower half first */
    uint64_t flags;
};

/* The first instruction loads from a label that becomes the operand. */
enum emu_patch { EMU_PATCH_NONE, EMU_PATCH_LITERAL };

#define EMU_CODE(text) ({ \
    struct emu_code emu_code_; \
    const uint8_t *emu_end_; \
    __asm__(".pushsection .rodata.emu,\"a\",%%progbits\n\t.balign 64\n771:\n\t" text \
            "\n772:\n\t.popsection\n\t" \
            "adrp %0, 771b\n\tadd %0, %0, :lo12:771b\n\t" \
            "adrp %1, 772b\n\tadd %1, %1, :lo12:772b" \
            : "=&r"(emu_code_.bytes), "=&r"(emu_end_)); \
    emu_code_.size = (size_t)(emu_end_ - emu_code_.bytes); \
    emu_code_; \
})

#endif
