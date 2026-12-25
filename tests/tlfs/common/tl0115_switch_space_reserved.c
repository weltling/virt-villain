/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 9.4 rejects an address space ID with reserved CR3 bits. */
#include "tlfs/program.h"

TLFS_GUEST(TL0115)
{
    uint64_t space = read_cr3();
    ENABLE_HYPERCALLS();
    CHECK_EQ(STATUS(hypercall(CALL_SWITCH_SPACE | CALL_FAST, space | UINT64_C(1) << 52, 0)),
             INVALID_PARAMETER);
    CHECK_EQ(read_cr3(), space);
}

TLFS_PROGRAM_TEST(TL0115, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_SWITCH_SPACE)

REGISTER_TLFS_TEST(TL0115, test,
                   "HvSwitchVirtualAddressSpace rejects reserved CR3 bits and keeps the old CR3",
                   TLFS_SPEC_V6_0B, "9.4");
