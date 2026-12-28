/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.3 describes virtual interrupts that the parent requests. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    const uint64_t target = parent->data->shared[8 + 1];
    (void)vp;
    if (code)
        PARENT_EQ(parent_assert(parent, INTERRUPT_SIPI, target, PAGE(0) >> 12), 0);
    else
        PARENT_EQ(parent_assert(parent, INTERRUPT_INIT | INTERRUPT_LEVEL, target, 0), 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0901)
{
    apic_enable();
    share_apic_id(vp);
    SYNC();
    if (vp == 1) {
        for (;;)
            ++SHARED[0];
    }
    /* The startup code writes the result of VP1 and leaves the guest in real mode. */
    store(PAGE(0), UINT64_C(0x90909090909080e6));
    WAIT(SHARED[0] > 1000);
    PARENT_CALL(0);
    uint64_t before = SHARED[0];
    delay(QUIET);
    CHECK_EQ(SHARED[0], before);
    TLFS_DATA->vp[1].status = TLFS_COMPLETE;
    PARENT_CALL(1);
    delay(QUIET);
    CHECK_EQ(SHARED[0], before);
}

TLFS_PROGRAM_TEST(TL0901, .vps = 2, .lapic = true, .call = call)

REGISTER_TLFS_TEST(TL0901, test,
                   "INIT stops a VP and SIPI starts it in real mode at the vector",
                   TLFS_SPEC_V6_0B, "10.3");
