/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 3.6 needs only read access to the input page. */
#include "tlfs/program.h"

TLFS_GUEST(TL0415)
{
    /* The page tables grant no write access. The GPA itself stays writable. */
    ENABLE_HYPERCALLS();
    flush_input(vp, read_cr3(), 0, 1);
    map(1, INPUT(vp) | PTE_PRESENT);
    CHECK_FAULT(try_store(state, WINDOW(1), 0), VECTOR_PF);
    CHECK_LOCAL_REMAP(hypercall(CALL_FLUSH_SPACE, INPUT(vp), 0));
}

TLFS_PROGRAM_TEST(TL0415, .privileges = TLFS_HV_ACCESS_HYPERCALL, .hypercalls = TLFS_CALL_FLUSH)

REGISTER_TLFS_TEST(TL0415, test,
                   "Input page without a writable mapping is accepted",
                   TLFS_SPEC_V6_0B, "3.6");
