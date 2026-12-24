/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.5 raises #UD for a hypercall at CPL 3. */
#include "tlfs/state.h"

static test_result_t test(void *context)
{
    (void)context;
    return tlfs_run_state(TLFS_HYPERCALL_USER);
}

REGISTER_TLFS_TEST(TL0063, test, "Hypercall from user mode raises #UD", TLFS_SPEC_V6_0B, "3.5");
