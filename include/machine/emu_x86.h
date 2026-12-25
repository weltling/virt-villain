/* SPDX-License-Identifier: Apache-2.0 */
#ifndef MACHINE_EMU_X86_H
#define MACHINE_EMU_X86_H

/* The x86_64 part of machine/emu.h, which includes this file. */

/* Status flags and the direction flag */
#define EMU_CF 0x001
#define EMU_PF 0x004
#define EMU_AF 0x010
#define EMU_ZF 0x040
#define EMU_SF 0x080
#define EMU_DF 0x400
#define EMU_OF 0x800
#define EMU_FLAGS (EMU_CF | EMU_PF | EMU_AF | EMU_ZF | EMU_SF | EMU_DF | EMU_OF)

/* Exception vectors */
#define EMU_INVALID_OPCODE 6
#define EMU_PAGE_FAULT 14

#define EMU_USER_DS 0x2b
#define EMU_ADDRESS_REGISTERS 16

/* RDI holds EMU_OPERAND by default and RSI the scratch page. */
struct emu_regs {
    uint64_t rax, rbx, rcx, rdx, rsi, rdi, rbp, rsp, r8, r9, r10, r11, r12, r13, r14, r15;
    uint64_t flags;
};

/* The operand address at patch_offset. RIP is that after the whole code. */
enum emu_patch { EMU_PATCH_NONE, EMU_PATCH_ABS64, EMU_PATCH_ABS32, EMU_PATCH_REL32 };

/* Assemble text in Intel syntax. A .balign counts from the start of the code. */
#define EMU_CODE(text) ({ \
    struct emu_code emu_code_; \
    const uint8_t *emu_end_; \
    __asm__(".pushsection .rodata.emu,\"a\",@progbits\n\t.balign 64\n771:\n\t" \
            ".intel_syntax noprefix\n\t" text "\n\t.att_syntax prefix\n772:\n\t.popsection\n\t" \
            "leaq 771b(%%rip), %0\n\tleaq 772b(%%rip), %1" \
            : "=r"(emu_code_.bytes), "=r"(emu_end_)); \
    emu_code_.size = (size_t)(emu_end_ - emu_code_.bytes); \
    emu_code_; \
})

/* Code for emu_narrow_case */
#define EMU_NARROW_CODE(text) EMU_CODE( \
    "lea r15d, [rbx + 64]\n\tmov [rsp - 64], r15d\n\tmov dword ptr [rsp - 60], 0x23\n\t" \
    "lea r15d, [rbx + 128]\n\tmov [rsp - 56], r15d\n\tmov dword ptr [rsp - 52], 0x33\n\t" \
    "jmp fword ptr [rsp - 64]\n\t.balign 64\n\t.code32\n\t" text "\n\t" \
    "jmp fword ptr [esp - 56]\n\t.code64\n\t.balign 64\n\tnop")

/* 64 bit code ignores the bases of DS and ES, but 32 bit code needs usable segments. */
void emu_load_segments(unsigned ds, unsigned es);

#endif
