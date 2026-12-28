/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.9 lets a hypercall modify only the documented registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0419)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    /* DF, AC and ID are neither arithmetic nor control flags of this test. */
    const uint64_t flags = 1U << 10 | 1U << 18 | 1U << 21;
    uint64_t control = CALL_UNASSIGNED, input = 0, result, after;
    register uint64_t r8 __asm__("r8") = 0;
    ENABLE_HYPERCALLS();
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "pushfq\n\t"
                      "or %[flags], (%%rsp)\n\t"
                      "popfq\n\t"
                      "call *%[page]\n\t"
                      "pushfq\n\t"
                      "pop %[after]\n\t"
                      "push %[after]\n\t"
                      "andq $~0x240400, (%%rsp)\n\t"
                      "popfq\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8), [after] "=&r"(after)
                      : [page] "r"((uint64_t)TLFS_HYPERCALL_PAGE), [flags] "r"(flags)
                      : "r9", "r10", "r11", "memory", "cc");
    CHECK_EQ(STATUS(result), INVALID_CODE);
    CHECK_EQ(after & flags, flags);
}

TLFS_PROGRAM_TEST(TL0419, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0419, test,
                   "Hypercall page keeps the DF, AC and ID flags",
                   TLFS_SPEC_V6_0B, "3.9");
