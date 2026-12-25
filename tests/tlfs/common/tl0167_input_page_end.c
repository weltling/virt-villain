/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.6 forbids input that crosses a page but allows it to end with the page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0167)
{
    uint64_t input = INPUT(vp) + TLFS_STATE_PAGE - 24;
    ENABLE_HYPERCALLS();
    store(input, read_cr3());
    store(input + 8, 0);
    store(input + 16, 1);
    CHECK_LOCAL_REMAP(hypercall(CALL_FLUSH_SPACE, input, 0));
}

TLFS_PROGRAM_TEST(TL0167, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0167, test, "Input block that ends exactly at the page end is accepted",
                   TLFS_SPEC_V6_0B, "3.6");
