/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 2.6 disables the hypercall interface while the guest OS ID is zero. */
#include "tlfs/program.h"

TLFS_GUEST(TL0571)
{
    enum { CALL_UNASSIGNED = 0x0005 };
    /* A machine check would shut the VP down without a report. */
    write_cr4(read_cr4() | 1U << 6);
    volatile uint64_t block[14];
    uint32_t calls = 0, fault;
    /* The page holds UD2 in the uncovered RAM. */
    if (vp == 0)
        for (unsigned i = 0; i < TLFS_STATE_PAGE; i += 8)
            store(TLFS_HYPERCALL_PAGE + i, UINT64_C(0x0b0f0b0f0b0f0b0f));
    SYNC();
    if (vp == 0) {
        for (unsigned i = 0; i < 2000; ++i) {
            ENABLE_HYPERCALLS();
            delay(2000);
            wrmsr(MSR_GUEST_OS_ID, 0);
        }
        ENABLE_HYPERCALLS();
        SHARED[0] = 1;
    } else {
        while (!SHARED[0] || !calls) {
            for (unsigned i = 0; i < 14; ++i)
                block[i] = 0;
            uint64_t result = hypercall_xmm(state, CALL_UNASSIGNED, block, &fault);
            if (fault) {
                CHECK_FAULT(fault, VECTOR_UD);
            } else {
                CHECK_EQ(STATUS(result), INVALID_CODE);
                ++calls;
            }
        }
    }
}

TLFS_PROGRAM_TEST(TL0571, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0571, test,
                   "Guest OS ID cleared in a loop leaves VP1 calls failing cleanly",
                   TLFS_SPEC_V6_0B, "2.6");
