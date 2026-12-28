/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 3.13 lets the guest treat the hypercall page like a function that returns
 * with RET.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0418)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    uint64_t control = CALL_UNASSIGNED, input = 0, result;
    register uint64_t r8 __asm__("r8") = 0;
    ENABLE_HYPERCALLS();
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "pushfq\n\t"
                      "orq $0x100, (%%rsp)\n\t"
                      "popfq\n\t"
                      "call *%[page]\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8)
                      : [page] "r"((uint64_t)TLFS_HYPERCALL_PAGE)
                      : "r9", "r10", "r11", "memory", "cc");
    CHECK_EQ(STATUS(result), INVALID_CODE);
    /* The CALL and the RET each end with a trap. */
    CHECK_GE(state->steps, 2);
}

TLFS_PROGRAM_TEST(TL0418, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0418, test,
                   "Hypercall page can be single stepped",
                   TLFS_SPEC_V6_0B, "3.13");
