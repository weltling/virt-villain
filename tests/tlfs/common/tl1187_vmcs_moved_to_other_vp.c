/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 16.5 lets another VP use the VMCS after VMCLEAR. */
#include "tlfs/nested.h"

TLFS_NESTED(TL1187)
{
    for (unsigned i = 0; i < 100; ++i)
        NESTED_CALL(i);
}

TLFS_GUEST(TL1187)
{
    SETUP_NESTED(TL1187);
    /* Both VPs run the nested guest of VP0 in turns. */
    vmcs = VMCS(0);
    SYNC();
    if (vp == 0)
        for (unsigned i = 0; i < 16; ++i)
            store(PAGE(0) + 8 * i, state->nested[i]);
    use_vmcs(vp, (uintptr_t)vmcs);
    for (unsigned i = 0; i < 100; ++i) {
        SYNC();
        if ((i & 1) != vp)
            continue;
        for (unsigned j = 0; j < 16; ++j)
            state->nested[j] = load(PAGE(0) + 8 * j);
        vmcs->host_gs_base = (uintptr_t)state;
        vmcs->host_tr = (uint16_t)(0x38 + 16 * vp);
        vmcs->host_tr_base = TLFS_STATE_TSS + 128 * (uint64_t)vp;
        state->launched = 0;
        EXPECT_CALL(vmcs, i);
        CHECK_EQ(vmclear((uintptr_t)vmcs), 0);
        for (unsigned j = 0; j < 16; ++j)
            store(PAGE(0) + 8 * j, state->nested[j]);
    }
}

TLFS_PROGRAM_TEST(TL1187, .nested = true, .privileges = TLFS_ACCESS_APIC, .vps = 2)

REGISTER_TLFS_TEST(TL1187, test,
                   "VMCLEAR lets the other VP use the enlightened VMCS",
                   TLFS_SPEC_V6_0B, "16.5");
