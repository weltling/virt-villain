/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 10.5 lets only the parent assert virtual interrupts in a partition. */
#include "tlfs/program.h"

TLFS_GUEST(TL0137)
{
    enum { CALL_ASSERT_INTERRUPT = 0x0094 };
    ENABLE_HYPERCALLS();
    apic_enable();
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, 0);
    store(INPUT(vp) + 16, 0);
    store(INPUT(vp) + 24, VECTOR_A);
    uint64_t result = hypercall(CALL_ASSERT_INTERRUPT, INPUT(vp), 0);
    NEED_CALL(result);
    CHECK_EQ(STATUS(result), ACCESS_DENIED);
    CHECK_EQ(apic_pending(VECTOR_A), 0);
    EXPECT_QUIET();
}

TLFS_PROGRAM_TEST(TL0137, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0137, test, "HvAssertVirtualInterrupt from a child returns ACCESS_DENIED",
                   TLFS_SPEC_V6_0B, "10.5");
