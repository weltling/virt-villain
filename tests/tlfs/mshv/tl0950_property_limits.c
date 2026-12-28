/* SPDX-License-Identifier: Apache-2.0 */
/* TLFS 6.0b section 14.2 describes the scheduling properties of a partition. */
#include "tlfs/parent.h"

enum { CPU_RESERVE = 0x20001, CPU_CAP = 0x20002, CPU_WEIGHT = 0x20003 };

static uint16_t set_property(struct tlfs_parent *parent, uint32_t code, uint64_t value)
{
    const struct {
        uint64_t partition;
        uint32_t code, padding;
        uint64_t value;
    } input = {.code = code, .value = value};
    return parent_hypercall(parent, -1, HVCALL_SET_PARTITION_PROPERTY, 0, &input, sizeof(input),
                            NULL, 0);
}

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
    static const struct {
        uint32_t code;
        uint64_t value;
    } invalid[] = {
        {CPU_RESERVE, 0x10001}, {CPU_CAP, 0x10001}, {CPU_WEIGHT, 0}, {CPU_WEIGHT, 10001},
    };
    unsigned accepted = 0;
    for (unsigned i = 0; i < sizeof(invalid) / sizeof(*invalid); ++i) {
        if (!set_property(parent, invalid[i].code, invalid[i].value)) {
            printf("tlfs-property 0x%x accepts 0x%" PRIx64 "\n", invalid[i].code,
                   invalid[i].value);
            ++accepted;
        }
    }
    PARENT_EQ(accepted, 0);
    /* The reserve cannot exceed the cap. */
    PARENT_EQ(set_property(parent, CPU_CAP, 0x8000), 0);
    PARENT_TRY(expect_property(parent, CPU_CAP, 0x8000));
    PARENT_EQ(set_property(parent, CPU_RESERVE, 0x8001) != 0, 1);
    return TEST_PASS;
}

TLFS_GUEST(TL0950)
{
    /* The parent checks the properties before the VP starts. */
}

TLFS_PROGRAM_TEST(TL0950, .prepare = prepare)

REGISTER_TLFS_TEST(TL0950, test,
                   "CPU reserve, cap and weight reject values out of range",
                   TLFS_SPEC_V6_0B, "14.2");
