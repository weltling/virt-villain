/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 accepts every canonical address in a list. */
#include "tlfs/program.h"

TLFS_GUEST(TL0367)
{
    /* Entry 256 of the top level maps the same tables in the upper half. */
    uint64_t kernel = UINT64_C(0xffff800000000000) + WINDOW(0);
    ENABLE_HYPERCALLS();
    store(TLFS_STATE_BASE + 8 * 256, load(TLFS_STATE_BASE));
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    map(0, PAGE(0) | PTE_RW);
    CHECK_EQ(load(kernel), MARK(0));
    map(0, PAGE(1) | PTE_RW);
    flush_entry(vp, 0, kernel);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(kernel), MARK(1));
}

TLFS_PROGRAM_TEST(TL0367, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0367, test,
                   "Kernel half addresses are flushed like user half addresses",
                   TLFS_SPEC_V6_0B, "9.4");
