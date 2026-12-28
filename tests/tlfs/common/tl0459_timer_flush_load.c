/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 12.1 signals the timers of both VPs while the VPs are busy. */
#include "tlfs/program.h"

TLFS_HANDLER(TL0459)
{
    uint32_t vp = state != &TLFS_DATA->vp[0];
    ++SHARED[vp];
    store32(SLOT(PAGE(vp), 1), 0);
    wrmsr(MSR_EOM, 0);
}

TLFS_GUEST(TL0459)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    synic_enable(PAGE(vp));
    wrmsr(MSR_SINT(1), VECTOR_A);
    SET_HANDLER(TL0459);
    SYNC();
    wrmsr(MSR_TIMER_COUNT(0), MS);
    wrmsr(MSR_TIMER_CONFIG(0), TIMER_SINT(1) | TIMER_PERIODIC | ENABLE);
    irq_on();
    WAIT_STATUS((flush_space(vp, read_cr3(), 0, 3), SHARED[vp] >= 100), TLFS_WAIT_TIMEOUT);
    irq_off();
    wrmsr(MSR_TIMER_CONFIG(0), 0);
    SYNC();
}

TLFS_PROGRAM_TEST(TL0459, .vps = 2, .privileges = SYNIC_TIMERS | TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0459, test,
                   "Timers of both VPs expire while both VPs flush",
                   TLFS_SPEC_V6_0B, "12.1");
