/* SPDX-License-Identifier: Apache-2.0 */
/*
 * TLFS 6.0b section 9.4 guarantees that the flush has taken effect on the target VP when the call
 * returns.
 */
#include "tlfs/program.h"

TLFS_GUEST(TL0353)
{
    if (vp == 0)
        ENABLE_HYPERCALLS();
    if (vp == 1)
        irq_on();
    CHECK_REMOTE_REMAP(flush_space(vp, read_cr3(), 0, 2));
    irq_off();
}

TLFS_PROGRAM_TEST(TL0353, .vps = 2, .privileges = TLFS_HV_ACCESS_HYPERCALL,
                  .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0353, test,
                   "Flush reaches a VP with interrupts enabled",
                   TLFS_SPEC_V6_0B, "9.4");
