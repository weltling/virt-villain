/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdlib.h>

/* Included for the private scheduler and result functions. */
#include "../../lib/tlfs/program.c"

static void *memory;
static struct tlfs_state_setup last;

test_result_t tlfs_execute_state(const struct tlfs_state_setup *setup)
{
    struct tlfs_state_entry entry[TLFS_STATE_VPS];
    last = *setup;
    return tlfs_prepare_program(memory, setup, entry);
}

/* Each VP waits for the other one, so the VPs must run at the same time. */
static test_result_t meet(void *context, unsigned vp, unsigned *port, uint8_t *value)
{
    atomic_uint *arrived = context;
    atomic_fetch_add(arrived, 1);
    while (atomic_load(arrived) < TLFS_STATE_VPS)
        if (tlfs_stopping())
            return TEST_INFRA;
    program_data(memory)->vp[vp].status = TLFS_COMPLETE;
    *port = TLFS_EXIT_PORT;
    *value = 0;
    return TEST_PASS;
}

/* VP0 fails its check while VP1 blocks until the scheduler stops it. */
static test_result_t fail_one(void *context, unsigned vp, unsigned *port, uint8_t *value)
{
    const struct timespec pause = {.tv_sec = 60};
    (void)context;
    while (vp == 1 && !tlfs_stopping())
        nanosleep(&pause, NULL);
    if (vp == 1)
        return TEST_INFRA;
    program_data(memory)->vp[vp].status = TLFS_CHECK_FAILED;
    *port = TLFS_EXIT_PORT;
    *value = 0;
    return TEST_PASS;
}

int main(void)
{
    memory = calloc(1, TLFS_STATE_SIZE);
    assert(memory);
    unsigned programs = 0;
    for (const struct rig_test_entry *test = __start_tlfs_registry;
         test < __stop_tlfs_registry; ++test, ++programs) {
        assert(test->fn(NULL) == TEST_PASS);
        /* A withheld privilege that is also requested could never be met. */
        assert(!(last.privileges & last.withheld));
        assert(!(last.call_privileges & last.withheld_calls));
        assert(!(last.features & last.withheld_features));
        assert(last.vps >= 1 && last.vps <= TLFS_STATE_VPS);
    }
    assert(programs);

    struct tlfs_state_setup setup = {.vps = 2, .file = "directory/program.c"};
    atomic_uint arrived = 0;
    assert(tlfs_schedule_program(memory, &setup, meet, &arrived) == TEST_PASS);
    assert(tlfs_schedule_program(memory, &setup, fail_one, NULL) == TEST_FAIL);

    struct tlfs_state *state = &program_data(memory)->vp[0];
    const struct {
        uint32_t status;
        test_result_t result;
    } results[] = {
        {TLFS_COMPLETE, TEST_PASS}, {TLFS_CHECK_FAILED, TEST_FAIL},
        {TLFS_FAULT_MISSING, TEST_FAIL}, {TLFS_WRONG_FAULT, TEST_FAIL},
        {TLFS_UNEXPECTED_FAULT, TEST_FAIL}, {TLFS_WAIT_TIMEOUT, TEST_FAIL},
        {TLFS_PEER_TIMEOUT, TEST_FAIL}, {TLFS_FEATURE_MISSING, TEST_SKIP},
        {TLFS_FEATURE_PRESENT, TEST_SKIP}, {TLFS_NOT_IMPLEMENTED, TEST_SKIP},
        {TLFS_UNSUPPORTED, TEST_SKIP}, {0, TEST_INFRA},
    };
    for (unsigned i = 0; i < sizeof(results) / sizeof(*results); ++i) {
        state->status = results[i].status;
        assert(finish_program(memory, &setup, 0, TLFS_EXIT_PORT) == results[i].result);
    }
    state->status = TLFS_COMPLETE;
    assert(finish_program(memory, &setup, 0, TLFS_STATE_GP_PORT) == TEST_INFRA);
    free(memory);
    return 0;
}
