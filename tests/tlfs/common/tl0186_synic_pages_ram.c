/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 11.9 makes accesses to the SIM and SIEF pages behave like accesses to RAM. */
#include "tlfs/program.h"

TLFS_GUEST(TL0186)
{
    wrmsr(MSR_SIMP, PAGE(0) | ENABLE);
    wrmsr(MSR_SIEFP, PAGE(1) | ENABLE);
    fill_page(PAGE(0), MARK(0));
    fill_page(PAGE(1), MARK(0x1000));
    CHECK_PAGE(PAGE(0), MARK(0));
    CHECK_PAGE(PAGE(1), MARK(0x1000));
}

TLFS_PROGRAM_TEST(TL0186, .privileges = TLFS_ACCESS_SYNIC)

REGISTER_TLFS_TEST(TL0186, test, "SIM and SIEF pages keep guest writes across all 4096 bytes",
                   TLFS_SPEC_V6_0B, "11.9");
