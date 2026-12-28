/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.12 forbids input that crosses a page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0399)
{
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    for (unsigned i = 0; i < 3; ++i)
        store(PAGE(3) - 16 + 8 * i, load(INPUT(vp) + 8 * i));
    CHECK_EQ(STATUS(hypercall(CALL_FLUSH_SPACE, PAGE(3) - 16, 0)), INVALID_ALIGNMENT);
}

TLFS_PROGRAM_TEST(TL0399, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0399, test,
                   "Header that crosses a page fails",
                   TLFS_SPEC_V6_0B, "3.12");
