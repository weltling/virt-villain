/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TLFS_STATE_H
#define TLFS_STATE_H

#include <stdbool.h>
#include "tlfs/guest.h"

enum tlfs_state_case {
    TLFS_HYPERCALL_LIFECYCLE, TLFS_OS_ID_SHARED, TLFS_CLOCK_PROGRESS,
    TLFS_SINT_DEFAULT, TLFS_TIMER_DEFAULT, TLFS_CLOCK_READ_ONLY,
    TLFS_HYPERCALL_SHARED, TLFS_HYPERCALL_LOCK, TLFS_SYNIC_DEFAULT,
    TLFS_SINT_LOCAL, TLFS_TIMER_AUTOENABLE, TLFS_TIMER_STOP,
    TLFS_TIMER_ONESHOT, TLFS_TIMER_PERIODIC, TLFS_REFERENCE_TSC,
    TLFS_SPIN_WAIT, TLFS_FLUSH_SPACE, TLFS_FLUSH_LIST,
    TLFS_SYNIC_VERSION, TLFS_SYNIC_VERSION_READ_ONLY, TLFS_SYNIC_PAGE_DEFAULT,
    TLFS_SYNIC_PAGE_LOCAL, TLFS_EOM_READ, TLFS_TIMER_DIRECT,
    TLFS_SINT_AUTO_EOI, TLFS_TPR_ALIAS, TLFS_EOI_WRITE_ONLY,
    TLFS_VP_RUNTIME, TLFS_TSC_PAGE_CONTROL,
    TLFS_INPUT_RESERVED, TLFS_INPUT_CODE, TLFS_INPUT_SIMPLE_REPS,
    TLFS_INPUT_ZERO_REPS, TLFS_INPUT_START_INDEX, TLFS_INPUT_RESUME,
    TLFS_INPUT_VARIABLE_HEADER, TLFS_INPUT_ALIGNMENT, TLFS_INPUT_PAGE_SPAN,
    TLFS_INPUT_GPA_RANGE, TLFS_HYPERCALL_USER, TLFS_HYPERCALL_REAL_MODE,
    TLFS_IPI_SELF, TLFS_IPI_REMOTE, TLFS_IPI_VECTOR,
    TLFS_IPI_RESERVED, TLFS_IPI_EX_SPARSE, TLFS_IPI_EX_ALL,
    TLFS_IPI_EX_FORMAT, TLFS_FLUSH_SPACE_EX, TLFS_FLUSH_LIST_EX,
    TLFS_POST_MESSAGE, TLFS_SIGNAL_EVENT, TLFS_CRASH_PARAMETERS,
    TLFS_CRASH_CONTROL, TLFS_CRASH_NOTIFY, TLFS_GUEST_IDLE,
};

/* Guest RAM. The first 2 MiB are identity mapped for long mode scenarios. */
enum {
    TLFS_STATE_PAGE = 4096,
    TLFS_STATE_VPS = 2,
    TLFS_STATE_BASE = 0x10000,
    TLFS_STATE_PT = TLFS_STATE_BASE + 3 * TLFS_STATE_PAGE,
    TLFS_STATE_IDT = TLFS_STATE_BASE + 5 * TLFS_STATE_PAGE,
    TLFS_STATE_GDT = TLFS_STATE_BASE + 6 * TLFS_STATE_PAGE,
    TLFS_STATE_TSS = TLFS_STATE_GDT + 256,
    TLFS_STATE_IVT = TLFS_STATE_GDT + 512,
    TLFS_STATE_IDT32 = TLFS_STATE_GDT + TLFS_STATE_PAGE / 2,
    /* Each VP has its own part of the stack page, VP0 at the top. */
    TLFS_STATE_STACK = TLFS_STATE_BASE + 8 * TLFS_STATE_PAGE,
    TLFS_STATE_STACK_SIZE = TLFS_STATE_PAGE / TLFS_STATE_VPS,
    TLFS_STATE_DATA = TLFS_STATE_STACK,
    TLFS_STATE_SCRATCH = TLFS_STATE_DATA + TLFS_STATE_PAGE,
    TLFS_STATE_SCRATCH_PAGES = 6,
    TLFS_STATE_CODE = TLFS_STATE_SCRATCH + TLFS_STATE_SCRATCH_PAGES * TLFS_STATE_PAGE,
    TLFS_STATE_CODE_SIZE = 4 * TLFS_STATE_PAGE,
    TLFS_STATE_SIZE = TLFS_STATE_CODE + TLFS_STATE_CODE_SIZE - TLFS_STATE_BASE,
    TLFS_STATE_GP_PORT = TLFS_EXIT_PORT + 1,
    TLFS_STATE_FAULT_PORT = TLFS_EXIT_PORT + 2,
    /* The VP continues after the OUT once every other unfinished VP has run. */
    TLFS_STATE_YIELD_PORT = TLFS_EXIT_PORT + 3,
    TLFS_STATE_VECTOR = 0x40,
};

/* CPUID 0x40000003 EAX privileges. */
#define TLFS_ACCESS_VP_RUNTIME (1U << 0)
#define TLFS_ACCESS_CLOCK (1U << 1)
#define TLFS_ACCESS_SYNIC (1U << 2)
#define TLFS_ACCESS_TIMER (1U << 3)
#define TLFS_ACCESS_APIC (1U << 4)
#define TLFS_ACCESS_TSC_PAGE (1U << 9)
#define TLFS_ACCESS_GUEST_IDLE (1U << 10)
/* CPUID 0x40000003 EBX privileges. */
#define TLFS_ACCESS_POST_MESSAGES (1U << 4)
#define TLFS_ACCESS_SIGNAL_EVENTS (1U << 5)
/* CPUID 0x40000003 EDX features. */
#define TLFS_FEATURE_GUEST_IDLE (1U << 5)
#define TLFS_FEATURE_CRASH_MSRS (1U << 10)
#define TLFS_FEATURE_HYPERCALL_LOCK (1U << 18)
#define TLFS_FEATURE_DIRECT_TIMERS (1U << 19)
/* Hypercalls that require a CPUID 0x40000004 recommendation. */
#define TLFS_CALL_FLUSH (1U << 0)
#define TLFS_CALL_SPIN_WAIT (1U << 1)
#define TLFS_CALL_CLUSTER_IPI (1U << 2)
#define TLFS_CALL_EX_MASKS (1U << 3)

enum tlfs_state_mode {
    TLFS_STATE_LONG,
    /* Flat 32 bit code without paging. */
    TLFS_STATE_PROTECTED,
    /* Segment bases are the selectors shifted left by four bits. */
    TLFS_STATE_REAL,
};

struct tlfs_state_setup {
    enum tlfs_state_case scenario;
    uint32_t privileges;
    uint32_t call_privileges;
    uint32_t features;
    uint32_t hypercalls;
    unsigned vps;
    enum tlfs_state_mode mode;
    /* The VPs have local APICs that accept fixed interrupts. */
    bool lapic;
    /* The identity mapped pages allow user mode access. */
    bool user;
};

/* Initial VP state. RDI holds the VP index for the long mode entry. */
struct tlfs_state_entry {
    uint64_t rip, rsp, rdi, cr0, cr3, cr4, efer, gdt, idt;
    uint16_t gdt_limit, idt_limit, code, data;
    enum tlfs_state_mode mode;
};

/* Guest state of one VP. Guest exception and interrupt handlers address it through GS. */
struct tlfs_state {
    uint32_t status;
    uint32_t step;
    uint32_t missing_leaf;
    uint32_t missing_register;
    uint64_t actual;
    uint64_t expected;
    uint64_t gp_resume;
    uint64_t interrupt_time;
    volatile uint32_t interrupts;
    volatile uint32_t in_service;
    /* Written by the provider for each crash notification that the parent receives. */
    volatile uint32_t crash_notifications;
    uint64_t crash[TLFS_HV_CRASH_PARAMETERS];
};

struct tlfs_state_data {
    volatile enum tlfs_state_case scenario;
    uint32_t privileges;
    uint32_t call_privileges;
    uint32_t features;
    uint32_t hypercalls;
    struct tlfs_state vp[TLFS_STATE_VPS];
};

/* Provider hook. Runs VP index vp until its next OUT to a state port. */
typedef test_result_t (*tlfs_state_run)(void *context, unsigned vp, unsigned *port,
                                        uint8_t *value);

test_result_t tlfs_run_state(enum tlfs_state_case scenario);
/* Provider hook. Prepares the guest, starts the VPs and calls tlfs_schedule_state. */
test_result_t tlfs_execute_state(const struct tlfs_state_setup *setup);
test_result_t tlfs_prepare_state(void *memory, const struct tlfs_state_setup *setup,
                                 struct tlfs_state_entry entry[TLFS_STATE_VPS]);
/* Runs the VPs in index order until each exits. A VP that yields runs again in the next round. */
test_result_t tlfs_schedule_state(void *memory, unsigned vps, tlfs_state_run run, void *context);
void tlfs_report_crash(void *memory, unsigned vp,
                       const uint64_t parameters[TLFS_HV_CRASH_PARAMETERS]);

#endif
