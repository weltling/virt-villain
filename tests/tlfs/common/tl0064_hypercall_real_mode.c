/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.5 raises #UD for a hypercall in real mode. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_HYPERCALL_REAL_MODE);
}

REGISTER_TLFS_TEST(TL0064, test, "Hypercall from real mode raises #UD", TLFS_SPEC_V6_0B, "3.5");
