/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 14.2 describes the scheduling properties of a partition. */
#include "tlfs/parent.h"

enum { CPU_RESERVE = 0x20001, CPU_CAP = 0x20002, CPU_WEIGHT = 0x20003 };

static test_result_t expect_property(struct tlfs_parent *parent, uint32_t code, uint64_t value)
{
    enum { CALL_GET_PARTITION_PROPERTY = 0x0044 };
    const struct {
        uint64_t partition;
        uint32_t code, padding;
    } input = {.code = code};
    uint64_t actual = 0;
    PARENT_EQ(parent_hypercall(parent, -1, CALL_GET_PARTITION_PROPERTY, 0, &input, sizeof(input),
                               &actual, sizeof(actual)), 0);
    if (actual != value)
        TFAIL("property 0x%x: actual=0x%" PRIx64 " expected=0x%" PRIx64, code, actual, value);
    return TEST_PASS;
}

static test_result_t prepare(struct tlfs_parent *parent)
{
    PARENT_TRY(expect_property(parent, CPU_RESERVE, 0));
    PARENT_TRY(expect_property(parent, CPU_CAP, 0x10000));
    return expect_property(parent, CPU_WEIGHT, 100);
}

TLFS_GUEST(TL0947)
{
    /* The parent checks the properties before the VP starts. */
}

TLFS_PROGRAM_TEST(TL0947, .prepare = prepare)

REGISTER_TLFS_TEST(TL0947, test,
                   "Default CPU reserve, cap and weight",
                   TLFS_SPEC_V6_0B, "14.2");
