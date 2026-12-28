/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.13 needs only a valid stack for the call. */
#include "tlfs/program.h"

TLFS_GUEST(TL0420)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    uint64_t control = CALL_UNASSIGNED, input = 0, result;
    register uint64_t r8 __asm__("r8") = 0;
    ENABLE_HYPERCALLS();
    __asm__ volatile ("lea -131(%%rsp), %%rsp\n\t"
                      "call *%[page]\n\t"
                      "lea 131(%%rsp), %%rsp"
                      : "=a"(result), "+c"(control), "+d"(input), "+r"(r8)
                      : [page] "r"((uint64_t)TLFS_HYPERCALL_PAGE)
                      : "r9", "r10", "r11", "memory", "cc");
    CHECK_EQ(STATUS(result), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0420, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0420, test,
                   "Hypercall page works with an unaligned stack",
                   TLFS_SPEC_V6_0B, "3.13");
