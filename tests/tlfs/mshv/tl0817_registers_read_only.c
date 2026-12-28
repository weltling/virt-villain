/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.10.2 describes the checks of the register values. */
#include "tlfs/parent.h"

static test_result_t call(struct tlfs_parent *parent, unsigned vp, unsigned code)
{
    (void)code;
    static const uint32_t names[] = {
        REG_SVERSION, REG_CLOCK, MSHV_VP_INDEX,
    };
    unsigned accepted = 0;
    for (unsigned i = 0; i < sizeof(names) / sizeof(*names); ++i) {
        uint64_t value;
        PARENT_TRY(parent_get(parent, vp, names[i], &value));
        if (!parent_write(parent, vp, names[i], value + 1)) {
            printf("tlfs-register 0x%x accepts a write\n", names[i]);
            ++accepted;
        }
    }
    PARENT_EQ(accepted, 0);
    return TEST_PASS;
}

TLFS_GUEST(TL0817)
{
    PARENT_CALL(0);
}

TLFS_PROGRAM_TEST(TL0817, .privileges = SYNIC_TIMERS, .call = call)

REGISTER_TLFS_TEST(TL0817, test,
                   "Read only registers reject writes",
                   TLFS_SPEC_V6_0B, "7.10.2");
