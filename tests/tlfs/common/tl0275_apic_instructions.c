/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.2.2 lists the instruction forms that access local APIC registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0275)
{
    uint64_t tpr = TLFS_PROGRAM_APIC + APIC_TPR;
    uint32_t value;
    __asm__ volatile (".byte 0x89, 0x02" :: "a"(0x10), "d"(tpr) : "memory");
    __asm__ volatile (".byte 0x8b, 0x02" : "=a"(value) : "d"(tpr) : "memory");
    CHECK_EQ(value, 0x10);
    __asm__ volatile ("movl $0x20, (%0)" :: "d"(tpr) : "memory");
    /* MOV with an absolute offset has no portable operand syntax. */
    __asm__ volatile (".byte 0xa1; .quad 0xfee00080" : "=a"(value) :: "memory");
    CHECK_EQ(value, 0x20);
    __asm__ volatile (".byte 0xa3; .quad 0xfee00080" :: "a"(0x30) : "memory");
    CHECK_EQ(apic_read(APIC_TPR), 0x30);
}

TLFS_PROGRAM_TEST(TL0275)

REGISTER_TLFS_TEST(TL0275, test,
                   "MOV forms with a register, an immediate and an offset access the APIC",
                   TLFS_SPEC_V6_0B, "10.2.2");
