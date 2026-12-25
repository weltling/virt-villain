/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdlib.h>

/* Included for the private guest status values. */
#include "../../lib/tlfs/state.c"

static void *memory;
static unsigned order[8], runs;

test_result_t tlfs_execute_state(const struct tlfs_state_setup *setup)
{
    struct tlfs_state_entry entry[TLFS_STATE_VPS];
    return tlfs_prepare_state(memory, setup, entry);
}

/* Programs have their own selftest. */
test_result_t tlfs_prepare_program(void *base, const struct tlfs_state_setup *setup,
                                   struct tlfs_state_entry entry[TLFS_STATE_VPS])
{
    (void)base;
    (void)setup;
    (void)entry;
    return TEST_INFRA;
}

/* VP0 yields once and then completes. VP1 completes at once. */
static test_result_t run(void *context, unsigned vp, unsigned *port, uint8_t *value)
{
    (void)context;
    order[runs++] = vp;
    vp_state(memory, vp)->status = COMPLETE;
    *port = vp == 0 && runs == 1 ? TLFS_STATE_YIELD_PORT : TLFS_EXIT_PORT;
    *value = 0;
    return TEST_PASS;
}

int main(void)
{
    memory = calloc(1, TLFS_STATE_SIZE);
    assert(memory);
    unsigned cases = 0;
    for (const struct rig_test_entry *test = __start_tlfs_registry;
         test < __stop_tlfs_registry; ++test, ++cases)
        assert(test->fn(NULL) == TEST_PASS);
    assert(cases);

    assert(tlfs_schedule_state(memory, 2, run, NULL) == TEST_PASS);
    assert(runs == 3 && order[0] == 0 && order[1] == 1 && order[2] == 0);

    struct tlfs_state *state = vp_state(memory, 0);
    state->status = GP_EXPECTED;
    assert(finish_state(memory, 0, TLFS_STATE_GP_PORT, 0) == TEST_PASS);
    assert(finish_state(memory, 0, TLFS_STATE_FAULT_PORT, 14) == TEST_FAIL);
    state->status = UD_EXPECTED;
    assert(finish_state(memory, 0, TLFS_STATE_FAULT_PORT, UD_VECTOR) == TEST_PASS);
    assert(finish_state(memory, 0, TLFS_STATE_GP_PORT, 0) == TEST_FAIL);
    state->status = UD_MISSING;
    assert(finish_state(memory, 0, TLFS_EXIT_PORT, 0) == TEST_FAIL);
    state->status = GP_MISSING;
    assert(finish_state(memory, 0, TLFS_EXIT_PORT, 0) == TEST_FAIL);
    state->status = NOT_RECOMMENDED;
    assert(finish_state(memory, 0, TLFS_EXIT_PORT, 0) == TEST_SKIP);
    state->status = 0;
    assert(finish_state(memory, 0, TLFS_EXIT_PORT, 0) == TEST_INFRA);
    free(memory);
    return 0;
}
