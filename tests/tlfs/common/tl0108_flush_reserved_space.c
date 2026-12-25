/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 rejects an address space ID with reserved CR3 bits. */
#include "tlfs/program.h"

TLFS_GUEST(TL0108)
{
    uint64_t space = read_cr3() | UINT64_C(1) << 52;
    ENABLE_HYPERCALLS();
    flush_entry(vp, 0, WINDOW(0));
    CHECK_EQ(STATUS(flush_space(vp, space, 0, 1)), INVALID_PARAMETER);
    CHECK_EQ(STATUS(flush_list(vp, space, 0, 1, 1)), INVALID_PARAMETER);
}

TLFS_PROGRAM_TEST(TL0108, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0108, test, "Reserved CR3 bits in AddressSpace give INVALID_PARAMETER",
                   TLFS_SPEC_V6_0B, "9.4");
