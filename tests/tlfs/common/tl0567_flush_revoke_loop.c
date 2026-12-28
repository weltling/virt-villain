/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_GUEST(TL0567)
{
    enum { ROUNDS = 2000 };
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        map(0, PAGE(0) | PTE_RW);
    }
    SYNC();
    if (vp == 0) {
        for (unsigned round = 0; round < ROUNDS; ++round) {
            map(0, PAGE(0) | PTE_PRESENT);
            CHECK_EQ(STATUS(flush_space(vp, read_cr3(), 0, 3)), 0);
            uint64_t value = load(PAGE(0));
            delay(5000);
            CHECK_EQ(load(PAGE(0)), value);
            map(0, PAGE(0) | PTE_RW);
            /* VP1 must be able to write again before the next round. */
            WAIT(load(PAGE(0)) != value);
        }
        SHARED[0] = 1;
    } else {
        for (uint64_t value = 1; !SHARED[0]; ++value) {
            uint32_t fault = try_store(state, WINDOW(0), value);
            if (fault)
                CHECK_FAULT(fault, VECTOR_PF);
        }
    }
}

TLFS_PROGRAM_TEST(TL0567, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0567, test,
                   "Permission revocation in a loop never permits a late write",
                   TLFS_SPEC_V6_0B, "9.4");
