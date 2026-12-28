/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 flushes the entire large page that contains a listed address. */
#include "tlfs/program.h"

TLFS_GUEST(TL0348)
{
    /* The 1 GiB page at 2 GiB maps the first guest RAM. */
    uint64_t huge = 0x80000000, directory = PAGE(8), table = PAGE(9);
    uint64_t entry = TLFS_STATE_BASE + TLFS_STATE_PAGE + 8 * (huge >> 30);
    uint32_t regs[4];
    cpuid(0x80000001, regs);
    /* EDX bit 26 reports 1 GiB pages. */
    if (!(regs[3] >> 26 & 1))
        UNSUPPORTED();
    ENABLE_HYPERCALLS();
    store(PAGE(0), MARK(0));
    store(PAGE(1), MARK(1));
    store(entry, PTE_LARGE | PTE_RW);
    CHECK_EQ(load(huge + PAGE(0)), MARK(0));
    store(table + 8 * (PAGE(0) >> 12), PAGE(1) | PTE_RW);
    store(directory, table | PTE_RW);
    store(entry, directory | PTE_RW);
    flush_entry(vp, 0, huge + 0x30000000);
    CHECK_EQ(STATUS(flush_list(vp, read_cr3(), 0, 1, 1)), 0);
    CHECK_EQ(load(huge + PAGE(0)), MARK(1));
}

TLFS_PROGRAM_TEST(TL0348, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0348, test,
                   "Address list flush removes a 1 GiB page",
                   TLFS_SPEC_V6_0B, "9.4");
