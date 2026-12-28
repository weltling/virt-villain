/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 requires that other VPs see the new mapping once a flush has returned. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0562)
{
    uint32_t vp = state != &TLFS_DATA->vp[0];
    if (vector == VECTOR_B) {
        ++SHARED[vp];
    } else {
        ++SHARED[2 + vp];
        store32(SLOT(PAGE(8 + vp), 1), 0);
        wrmsr(MSR_EOM, 0);
    }
}

TLFS_GUEST(TL0562)
{
    enum { ROUNDS = 1000 };
    synic_enable(PAGE(8 + vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SET_HANDLER(TL0562);
    if (vp == 0)
        ENABLE_HYPERCALLS();
    SYNC();
    wrmsr(MSR_TIMER_COUNT(0), MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    for (uint64_t i = 1; i <= ROUNDS; ++i) {
        CHECK_REMOTE_REMAP(flush_space(vp, read_cr3(), 0, 3));
        CHECK_EQ(STATUS(cluster_ipi(VECTOR_B, vp ? 1 : 2)), 0);
        WAIT(SHARED[vp] >= i);
    }
    WAIT(SHARED[2 + vp]);
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    CHECK_EQ(SHARED[vp], ROUNDS);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0562, .vps = 2, .privileges = SYNIC_TIMERS | TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_CLUSTER_IPI)

REGISTER_TLFS_TEST(TL0562, test,
                   "Flush, IPI and timer load on both VPs keeps every mapping correct",
                   TLFS_SPEC_V6_0B, "9.4");
