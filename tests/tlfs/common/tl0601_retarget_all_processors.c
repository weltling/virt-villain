/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 10.5 restricts the partition, the device, the target and the reserved fields.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0601)
{
    enum { CALL_RETARGET = 0x007e, DEVICE = 0x1234 };
    ENABLE_HYPERCALLS();
    store(INPUT(vp), PARTITION_SELF);
    store(INPUT(vp) + 8, DEVICE);
    /* One MSI for the APIC of VP0. */
    store(INPUT(vp) + 16, 1);
    store(INPUT(vp) + 24, (uint64_t)VECTOR_A << 32 | TLFS_PROGRAM_APIC);
    store(INPUT(vp) + 40, VECTOR_A);
    store(INPUT(vp) + 48, 1);
    /* Flag 1 selects a processor set, here in the format for all processors. */
    store(INPUT(vp) + 40, VECTOR_A | UINT64_C(2) << 32);
    store(INPUT(vp) + 48, SET_ALL);
    uint64_t result = hypercall(CALL_RETARGET, INPUT(vp), 0);
    NEED_CALL(result);
    CHECK_NE(STATUS(result), 0);
}

TLFS_PROGRAM_TEST(TL0601, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_RETARGET)

REGISTER_TLFS_TEST(TL0601, test,
                   "HvRetargetDeviceInterrupt rejects the all processors target",
                   TLFS_SPEC_V6_0B, "10.5");
