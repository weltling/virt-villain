/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 rejects a hypercall code that is not recognized. */
#include "tlfs/program.h"

TLFS_GUEST(TL0413)
{
    /* Appendix A reserves 0x0005 to 0x0007 and 0x0016 to 0x003f. */
    ENABLE_HYPERCALLS();
    for (uint64_t code = 0x0005; code <= 0x003f; ++code)
        if (code < 0x0008 || code > 0x0015)
            CHECK_EQ(STATUS(hypercall(code, INPUT(vp), OUTPUT(vp))), INVALID_CODE);
}

TLFS_PROGRAM_TEST(TL0413, .privileges = TLFS_HV_ACCESS_HYPERCALL)

REGISTER_TLFS_TEST(TL0413, test,
                   "Every reserved call code below 0x40 fails",
                   TLFS_SPEC_V6_0B, "3.12");
