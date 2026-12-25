/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7.2 passes list elements after the header in the XMM registers. */
#include "tlfs/program.h"

TLFS_GUEST(TL0162)
{
    volatile uint64_t block[14];
    uint32_t fault;
    ENABLE_HYPERCALLS();
    for (unsigned i = 0; i < 14; ++i)
        block[i] = 0;
    for (unsigned i = 0; i < 4; ++i)
        store(PAGE(i), MARK(i));
    for (unsigned i = 0; i < 2; ++i) {
        map(i, PAGE(i) | PTE_RW);
        CHECK_EQ(load(WINDOW(i)), MARK(i));
        map(i, PAGE(i + 2) | PTE_RW);
        block[3 + i] = WINDOW(i);
    }
    block[0] = read_cr3();
    block[2] = 1;
    uint64_t result = hypercall_xmm(state, CALL_FLUSH_LIST | CALL_FAST | CALL_REPS(2), block,
                                    &fault);
    CHECK_EQ(fault, 0);
    CHECK_EQ(STATUS(result), 0);
    CHECK_EQ(REPS(result), 2);
    for (unsigned i = 0; i < 2; ++i)
        CHECK_EQ(load(WINDOW(i)), MARK(i + 2));
}

TLFS_PROGRAM_TEST(TL0162, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH,
                  .features = TLFS_FEATURE_XMM_INPUT)

REGISTER_TLFS_TEST(TL0162, test,
                   "XMM fast input runs an address list flush with entries in XMM registers",
                   TLFS_SPEC_V6_0B, "3.7.2");
