/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 7.8.7 reads one bank mask for each valid bank. */
#include "tlfs/program.h"

TLFS_GUEST(TL0371)
{
    unsigned banks = vp_banks();
    if (vp == 0) {
        ENABLE_HYPERCALLS();
        /* Only the first of the valid banks names VPs. */
        flush_input_ex(vp, 0, SET_SPARSE, UINT64_MAX >> (64 - banks), 2);
        for (unsigned bank = 1; bank < banks; ++bank)
            store(INPUT(vp) + 32 + 8 * bank, 0);
    }
    CHECK_REMOTE_REMAP(flush_space_ex(vp, banks));
}

TLFS_PROGRAM_TEST(TL0371, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0371, test,
                   "Ex flush with every bank up to the VP limit reaches VP1",
                   TLFS_SPEC_V6_0B, "7.8.7");
