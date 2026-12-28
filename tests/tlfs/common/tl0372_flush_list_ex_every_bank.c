/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.7 places the list elements after the variable header. */
#include "tlfs/program.h"

TLFS_GUEST(TL0372)
{
    ENABLE_HYPERCALLS();
    /* Only the first of the valid banks names VPs. */
    unsigned banks = vp_banks();
    flush_input_ex(vp, 0, SET_SPARSE, UINT64_MAX >> (64 - banks), 1);
    for (unsigned bank = 1; bank < banks; ++bank)
        store(INPUT(vp) + 32 + 8 * bank, 0);
    store(INPUT(vp) + 32 + 8 * (uint64_t)banks, WINDOW(0));
    CHECK_LOCAL_REMAP(flush_list_ex(vp, banks, 1));
}

TLFS_PROGRAM_TEST(TL0372, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH | TLFS_CALL_EX_MASKS)

REGISTER_TLFS_TEST(TL0372, test,
                   "Ex list with every bank up to the VP limit finds its first element",
                   TLFS_SPEC_V6_0B, "3.7");
