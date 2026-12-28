/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 describes the target set of the Ex form with a sparse processor set. */
#include "tlfs/program.h"

TLFS_GUEST(TL0479)
{
    apic_enable();
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    if (vp == 0) {
        /* Only the first of the valid banks names VPs. */
        unsigned banks = vp_banks();
        ipi_input_ex(vp, VECTOR_A, SET_SPARSE, UINT64_MAX >> (64 - banks), 2);
        for (unsigned bank = 1; bank < banks; ++bank)
            store(INPUT(vp) + 24 + 8 * bank, 0);
        CHECK_EQ(STATUS(cluster_ipi_ex(vp, banks)), 0);
    }
    SYNC();
    irq_on();
    delay(QUIET);
    irq_off();
    CHECK_EQ(state->interrupts, vp);
}

TLFS_PROGRAM_TEST(TL0479, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_CLUSTER_IPI | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0479, test,
                   "Ex form with every bank up to the VP limit reaches VP1",
                   TLFS_SPEC_V6_0B, "7.8.7");
