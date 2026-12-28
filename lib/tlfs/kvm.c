/* SPDX-License-Identifier: Apache-2.0 */
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/kvm.h>
#include <string.h>
#include <sys/eventfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>

#define RIG_TAG "tlfs"
#include "tlfs/kvm.h"
#include "tlfs/program.h"

#define KVM_DEVICE "/dev/kvm"
#define GUEST_PAGE 4096
#define CPUID_VMX (UINT32_C(1) << 5)
#define GUEST_CODE 0x100
#define GUEST_GP_HANDLER 0x200
#define GUEST_GP_VECTOR 13
#define GUEST_GP_PORT (TLFS_EXIT_PORT + 1)

static int checked_ioctl(int fd, unsigned long request, unsigned long arg, const char *name)
{
    int result = ioctl(fd, request, arg);
    if (result < 0)
        perror(name);
    return result;
}

#define KVM_CALL(fd, request, arg) checked_ioctl(fd, request, (unsigned long)(arg), #request)

int tlfs_preflight(void)
{
    int fd = open(KVM_DEVICE, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror(KVM_DEVICE);
        return -1;
    }
    int version = KVM_CALL(fd, KVM_GET_API_VERSION, 0);
    close(fd);
    if (version != KVM_API_VERSION) {
        fprintf(stderr, "Expected KVM API version %d, got %d\n", KVM_API_VERSION, version);
        return -1;
    }
    return 0;
}

static test_result_t configure_cpuid(int fd, int vcpu, uint32_t privileges,
                                     uint32_t call_privileges, uint32_t features, bool state,
                                     bool nested)
{
    struct {
        struct kvm_cpuid2 header;
        struct kvm_cpuid_entry2 entries[64];
    } table = {.header.nent = 60};
    int query_fd = fd;
    int supported = KVM_CALL(fd, KVM_CHECK_EXTENSION, KVM_CAP_SYS_HYPERV_CPUID);
    if (supported < 0)
        return TEST_INFRA;
    if (!supported) {
        supported = KVM_CALL(fd, KVM_CHECK_EXTENSION, KVM_CAP_HYPERV_CPUID);
        if (supported < 0)
            return TEST_INFRA;
        if (!supported) {
            puts("tlfs-skip KVM does not provide Hyper-V CPUID");
            return TEST_SKIP;
        }
        query_fd = vcpu;
    }
    if (KVM_CALL(query_fd, KVM_GET_SUPPORTED_HV_CPUID, &table.header) < 0)
        return TEST_INFRA;
    if (table.header.nent > sizeof(table.entries) / sizeof(*table.entries) - 4) {
        fprintf(stderr, "Invalid KVM Hyper-V CPUID entry count: %u\n", table.header.nent);
        return TEST_INFRA;
    }
    uint32_t available = 0;
    for (unsigned i = 0; i < table.header.nent; ++i) {
        struct kvm_cpuid_entry2 *entry = &table.entries[i];
        if (entry->function == TLFS_HV_CPUID_FEATURES) {
            available = entry->eax;
            entry->eax &= privileges;
            entry->ebx &= call_privileges;
            entry->ecx = 0;
            entry->edx &= features;
        }
    }
    if ((available & privileges) != privileges) {
        printf("tlfs-skip KVM Hyper-V CPUID lacks guest MSR access: EAX=0x%x\n", available);
        return TEST_SKIP;
    }
    struct kvm_cpuid_entry2 basic = {
        .function = 1, .ecx = UINT32_C(1) << 31,
    };
    if (state) {
        struct {
            struct kvm_cpuid2 header;
            struct kvm_cpuid_entry2 entries[256];
        } cpu = {.header.nent = 256};
        if (KVM_CALL(fd, KVM_GET_SUPPORTED_CPUID, &cpu.header) < 0)
            return TEST_INFRA;
        bool have_extended = false;
        for (unsigned i = 0; i < cpu.header.nent; ++i) {
            if (cpu.entries[i].function == 1) {
                basic = cpu.entries[i];
                basic.ecx |= UINT32_C(1) << 31;
            } else if (cpu.entries[i].function == 0x80000001) {
                table.entries[table.header.nent++] = cpu.entries[i];
                have_extended = true;
            } else if (nested && cpu.entries[i].function == 0x80000008) {
                table.entries[table.header.nent++] = cpu.entries[i];
            }
        }
        if (!have_extended) {
            fputs("KVM does not provide extended CPU features for the TLFS state guest\n", stderr);
            return TEST_INFRA;
        }
    }
    if (!nested)
        basic.ecx &= ~CPUID_VMX;
    else if (!(basic.ecx & CPUID_VMX))
        TSKIP("KVM does not offer VMX to its guests");
    table.entries[table.header.nent++] = basic;
    if (KVM_CALL(vcpu, KVM_SET_CPUID2, &table.header) < 0)
        return TEST_INFRA;
    return TEST_PASS;
}

static test_result_t enforce_cpuid(int fd, int vcpu)
{
    int supported = KVM_CALL(fd, KVM_CHECK_EXTENSION, KVM_CAP_HYPERV_ENFORCE_CPUID);
    if (supported < 0)
        return TEST_INFRA;
    if (!supported) {
        puts("tlfs-skip KVM_CAP_HYPERV_ENFORCE_CPUID unavailable");
        return TEST_SKIP;
    }
    struct kvm_enable_cap cap = {.cap = KVM_CAP_HYPERV_ENFORCE_CPUID, .args = {1}};
    return KVM_CALL(vcpu, KVM_ENABLE_CAP, &cap) < 0 ? TEST_INFRA : TEST_PASS;
}

static test_result_t probe(enum tlfs_instruction instruction, struct tlfs_registers *regs,
                           uint32_t features, int *guest_gp)
{
    int fd = open(KVM_DEVICE, O_RDWR | O_CLOEXEC);
    int vm = -1, vcpu = -1, run_size = 0;
    void *memory = MAP_FAILED;
    struct kvm_run *run = MAP_FAILED;
    test_result_t result = TEST_INFRA;
    if (fd < 0) {
        perror(KVM_DEVICE);
        goto out;
    }
    vm = KVM_CALL(fd, KVM_CREATE_VM, 0);
    if (vm < 0)
        goto out;
    memory = mmap(NULL, GUEST_PAGE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        perror("mmap KVM guest memory");
        goto out;
    }
    tlfs_install_payload((uint8_t *)memory + GUEST_CODE, instruction);
    if (guest_gp) {
        /* Real mode #GP vector and handler. A distinct I/O exit proves delivery. */
        const uint16_t vector[] = {GUEST_GP_HANDLER, 0};
        const uint8_t handler[] = {0xe6, GUEST_GP_PORT, 0xf4};
        memcpy((uint8_t *)memory + GUEST_GP_VECTOR * sizeof(vector), vector, sizeof(vector));
        memcpy((uint8_t *)memory + GUEST_GP_HANDLER, handler, sizeof(handler));
    }
    struct kvm_userspace_memory_region slot = {
        .memory_size = GUEST_PAGE, .userspace_addr = (uintptr_t)memory,
    };
    if (KVM_CALL(vm, KVM_SET_USER_MEMORY_REGION, &slot) < 0)
        goto out;
    vcpu = KVM_CALL(vm, KVM_CREATE_VCPU, 0);
    if (vcpu < 0)
        goto out;
    result = configure_cpuid(fd, vcpu, features, 0, 0, false, false);
    if (result != TEST_PASS)
        goto out;
    result = TEST_INFRA;
    if (guest_gp) {
        result = enforce_cpuid(fd, vcpu);
        if (result != TEST_PASS)
            goto out;
        result = TEST_INFRA;
    }
    printf("tlfs-profile provider=kvm target=KVM features_eax=0x%x enforce_cpuid=%d\n",
           features, guest_gp != NULL);
    run_size = KVM_CALL(fd, KVM_GET_VCPU_MMAP_SIZE, 0);
    if (run_size < (int)sizeof(*run)) {
        fprintf(stderr, "Invalid KVM vCPU mapping size: %d\n", run_size);
        goto out;
    }
    run = mmap(NULL, run_size, PROT_READ | PROT_WRITE, MAP_SHARED, vcpu, 0);
    if (run == MAP_FAILED) {
        perror("mmap KVM vCPU");
        goto out;
    }
    struct kvm_sregs sregs;
    if (KVM_CALL(vcpu, KVM_GET_SREGS, &sregs) < 0)
        goto out;
    sregs.cs.base = 0;
    sregs.cs.selector = 0;
    sregs.idt.base = 0;
    sregs.idt.limit = 0x3ff;
    struct kvm_regs gprs = {
        .rax = regs->eax, .rbx = regs->ebx, .rcx = regs->ecx, .rdx = regs->edx,
        .rip = GUEST_CODE, .rsp = GUEST_PAGE, .rflags = 2,
    };
    if (KVM_CALL(vcpu, KVM_SET_SREGS, &sregs) < 0 ||
        KVM_CALL(vcpu, KVM_SET_REGS, &gprs) < 0 ||
        KVM_CALL(vcpu, KVM_RUN, 0) < 0)
        goto out;
    if (run->exit_reason != KVM_EXIT_IO || run->io.direction != KVM_EXIT_IO_OUT ||
        (run->io.port != TLFS_EXIT_PORT && !(guest_gp && run->io.port == GUEST_GP_PORT)) ||
        run->io.size != 1 || run->io.count != 1) {
        printf("tlfs-fail missing child completion: instruction=%d KVM exit=%u\n",
               instruction, run->exit_reason);
        result = run->exit_reason == KVM_EXIT_SHUTDOWN ||
                 run->exit_reason == KVM_EXIT_EXCEPTION ? TEST_FAIL : TEST_INFRA;
        goto out;
    }
    if (KVM_CALL(vcpu, KVM_GET_REGS, &gprs) < 0)
        goto out;
    if (guest_gp)
        *guest_gp = run->io.port == GUEST_GP_PORT;
    *regs = (struct tlfs_registers){gprs.rax, gprs.rbx, gprs.rcx, gprs.rdx};
    result = TEST_PASS;
out:
    if (run != MAP_FAILED)
        munmap(run, run_size);
    if (vcpu >= 0)
        close(vcpu);
    if (vm >= 0)
        close(vm);
    if (memory != MAP_FAILED)
        munmap(memory, GUEST_PAGE);
    if (fd >= 0)
        close(fd);
    return result;
}

test_result_t tlfs_probe(enum tlfs_instruction instruction, struct tlfs_registers *regs)
{
    return probe(instruction, regs, TLFS_HV_ACCESS_HYPERCALL | TLFS_HV_ACCESS_VP_INDEX, NULL);
}

test_result_t tlfs_kvm_probe_vp_index(int advertise, int *guest_gp, struct tlfs_registers *regs)
{
    uint32_t features = TLFS_HV_ACCESS_HYPERCALL;
    if (advertise)
        features |= TLFS_HV_ACCESS_VP_INDEX;
    *regs = (struct tlfs_registers){.eax = UINT32_MAX, .ecx = TLFS_HV_MSR_VP_INDEX,
                                   .edx = UINT32_MAX};
    return probe(TLFS_RDMSR, regs, features, guest_gp);
}

/* Lets the guest use VMX with enlightened VMCSs. */
static test_result_t enable_nested(int fd, int vcpu)
{
    uint16_t version = 0;
    struct kvm_enable_cap cap = {
        .cap = KVM_CAP_HYPERV_ENLIGHTENED_VMCS, .args = {(uintptr_t)&version},
    };
    int supported = KVM_CALL(fd, KVM_CHECK_EXTENSION, KVM_CAP_HYPERV_ENLIGHTENED_VMCS);
    if (supported < 0)
        return TEST_INFRA;
    if (!supported)
        TSKIP("KVM does not support enlightened VMCSs");
    return KVM_CALL(vcpu, KVM_ENABLE_CAP, &cap) < 0 ? TEST_INFRA : TEST_PASS;
}

struct state_vcpus {
    void *memory;
    int fd[TLFS_STATE_VPS], events;
    struct kvm_run *run[TLFS_STATE_VPS];
};

static void state_segment(struct kvm_segment *segment, uint16_t selector, bool code,
                          enum tlfs_state_mode mode)
{
    bool real = mode == TLFS_STATE_REAL, wide = code && mode == TLFS_STATE_LONG;
    *segment = (struct kvm_segment){
        .base = real ? (uint64_t)selector << 4 : 0, .limit = real ? 0xffff : UINT32_MAX,
        .selector = selector, .type = code ? 11 : 3, .present = 1, .s = 1, .l = wide,
        .db = !real && !wide, .g = !real,
    };
}

static test_result_t start_state_vp(int vcpu, bool synic, const struct tlfs_state_entry *entry)
{
    struct kvm_sregs sregs;
    if (KVM_CALL(vcpu, KVM_GET_SREGS, &sregs) < 0)
        return TEST_INFRA;
    state_segment(&sregs.cs, entry->code, true, entry->mode);
    state_segment(&sregs.ss, entry->data, false, entry->mode);
    sregs.ds = sregs.es = sregs.ss;
    sregs.gdt.base = entry->gdt;
    sregs.gdt.limit = entry->gdt_limit;
    sregs.idt.base = entry->idt;
    sregs.idt.limit = entry->idt_limit;
    sregs.cr0 = entry->cr0;
    sregs.cr3 = entry->cr3;
    sregs.cr4 = entry->cr4;
    sregs.efer = entry->efer;
    struct kvm_regs regs = {.rip = entry->rip, .rsp = entry->rsp, .rdi = entry->rdi, .rflags = 2};
    if (KVM_CALL(vcpu, KVM_SET_SREGS, &sregs) < 0 || KVM_CALL(vcpu, KVM_SET_REGS, &regs) < 0)
        return TEST_INFRA;
    if (synic) {
        struct kvm_enable_cap cap = {.cap = KVM_CAP_HYPERV_SYNIC2};
        if (KVM_CALL(vcpu, KVM_ENABLE_CAP, &cap) < 0)
            return TEST_INFRA;
    }
    return TEST_PASS;
}

/* A VMM advertises CrashNotify through the host value of the crash control MSR. */
static test_result_t enable_crash_notify(int vcpu)
{
    struct {
        struct kvm_msrs header;
        struct kvm_msr_entry entry;
    } msrs = {
        .header.nmsrs = 1,
        .entry = {.index = TLFS_HV_MSR_CRASH_CTL, .data = TLFS_HV_CRASH_NOTIFY},
    };
    if (KVM_CALL(vcpu, KVM_SET_MSRS, &msrs.header) != 1) {
        puts("tlfs-infra cannot set the KVM crash control MSR");
        return TEST_INFRA;
    }
    return TEST_PASS;
}

static test_result_t report_crash(int vcpu, void *memory, unsigned vp)
{
    struct {
        struct kvm_msrs header;
        struct kvm_msr_entry entries[TLFS_HV_CRASH_PARAMETERS];
    } msrs = {.header.nmsrs = TLFS_HV_CRASH_PARAMETERS};
    uint64_t parameters[TLFS_HV_CRASH_PARAMETERS];
    for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
        msrs.entries[i].index = TLFS_HV_MSR_CRASH_P0 + i;
    if (KVM_CALL(vcpu, KVM_GET_MSRS, &msrs.header) != TLFS_HV_CRASH_PARAMETERS) {
        puts("tlfs-infra cannot read the KVM crash parameter MSRs");
        return TEST_INFRA;
    }
    for (unsigned i = 0; i < TLFS_HV_CRASH_PARAMETERS; ++i)
        parameters[i] = msrs.entries[i].data;
    tlfs_report_crash(memory, vp, parameters);
    return TEST_PASS;
}

static test_result_t run_state_vp(void *context, unsigned vp, unsigned *port, uint8_t *value)
{
    struct state_vcpus *vcpus = context;
    struct kvm_run *run = vcpus->run[vp];
    for (unsigned i = 0; i < 32; ++i) {
        if (KVM_CALL(vcpus->fd[vp], KVM_RUN, 0) < 0)
            return TEST_INFRA;
        if (run->exit_reason == KVM_EXIT_HYPERV && run->hyperv.type == KVM_EXIT_HYPERV_SYNIC)
            continue;
        /* Like a VMM, record the crash notification and let the VP continue. */
        if (run->exit_reason == KVM_EXIT_SYSTEM_EVENT &&
            run->system_event.type == KVM_SYSTEM_EVENT_CRASH) {
            if (report_crash(vcpus->fd[vp], vcpus->memory, vp) != TEST_PASS)
                return TEST_INFRA;
            continue;
        }
        if (run->exit_reason == KVM_EXIT_IO && run->io.direction == KVM_EXIT_IO_OUT &&
            run->io.size == 1 && run->io.count == 1) {
            *port = run->io.port;
            *value = *((uint8_t *)run + run->io.data_offset);
            return TEST_PASS;
        }
        printf("tlfs-fail missing state completion: KVM exit=%u\n", run->exit_reason);
        return TEST_FAIL;
    }
    puts("tlfs-infra too many KVM exits without a state port access");
    return TEST_INFRA;
}

/* KVM forwards HvPostMessage to the VMM. Hand the message back in the output page. */
static test_result_t receive_message(struct state_vcpus *vcpus, unsigned vp)
{
    struct kvm_run *run = vcpus->run[vp];
    uint8_t *memory = vcpus->memory;
    uint64_t input = run->hyperv.u.hcall.params[0] - TLFS_STATE_BASE;
    if ((run->hyperv.u.hcall.input & 0x1ffff) != CALL_POST_MESSAGE ||
        input > TLFS_STATE_SIZE - 256)
        TFAIL("VP%u unexpected KVM hypercall exit: input=0x%" PRIx64 " GPA=0x%" PRIx64, vp,
              (uint64_t)run->hyperv.u.hcall.input, (uint64_t)run->hyperv.u.hcall.params[0]);
    memcpy(memory + OUTPUT(vp) - TLFS_STATE_BASE, memory + input, 256);
    run->hyperv.u.hcall.result = 0;
    return TEST_PASS;
}

static test_result_t serve_program(struct state_vcpus *vcpus, uint8_t service)
{
    struct tlfs_state_data *data =
        (void *)((uint8_t *)vcpus->memory + TLFS_STATE_DATA - TLFS_STATE_BASE);
    uint64_t count = 0;
    if (service != TLFS_HOST_READ_EVENTS)
        TSKIP("KVM has no parent partition. The VMM writes messages and event flags");
    if (read(vcpus->events, &count, sizeof(count)) < 0 && errno != EAGAIN) {
        perror("read KVM connection eventfd");
        return TEST_INFRA;
    }
    data->shared[SHARED_HOST_RESULT] = count;
    return TEST_PASS;
}

static test_result_t run_program_vp(void *context, unsigned vp, unsigned *port, uint8_t *value)
{
    struct state_vcpus *vcpus = context;
    struct kvm_run *run = vcpus->run[vp];
    while (!tlfs_stopping()) {
        if (ioctl(vcpus->fd[vp], KVM_RUN, 0) < 0) {
            if (errno == EINTR || errno == EAGAIN)
                continue;
            perror("KVM_RUN");
            return TEST_INFRA;
        }
        if (run->exit_reason == KVM_EXIT_HYPERV && run->hyperv.type == KVM_EXIT_HYPERV_SYNIC)
            continue;
        if (run->exit_reason == KVM_EXIT_SYSTEM_EVENT &&
            run->system_event.type == KVM_SYSTEM_EVENT_CRASH) {
            if (report_crash(vcpus->fd[vp], vcpus->memory, vp) != TEST_PASS)
                return TEST_INFRA;
            continue;
        }
        if (run->exit_reason == KVM_EXIT_HYPERV && run->hyperv.type == KVM_EXIT_HYPERV_HCALL) {
            if (receive_message(vcpus, vp) != TEST_PASS)
                return TEST_FAIL;
            continue;
        }
        if (run->exit_reason == KVM_EXIT_SYSTEM_EVENT &&
            run->system_event.type == KVM_SYSTEM_EVENT_RESET) {
            tlfs_report_reset(vcpus->memory);
            continue;
        }
        if (run->exit_reason == KVM_EXIT_IO && run->io.direction == KVM_EXIT_IO_OUT &&
            run->io.size == 1 && run->io.count == 1) {
            *port = run->io.port;
            *value = *((uint8_t *)run + run->io.data_offset);
            if (*port != TLFS_STATE_HOST_PORT)
                return TEST_PASS;
            test_result_t result = serve_program(vcpus, *value);
            if (result != TEST_PASS)
                return result;
            continue;
        }
        if (run->exit_reason == KVM_EXIT_MMIO)
            printf("tlfs-fail VP%u %s GPA 0x%" PRIx64 ", which has no RAM or overlay\n", vp,
                   run->mmio.is_write ? "writes" : "reads", (uint64_t)run->mmio.phys_addr);
        else
            printf("tlfs-fail VP%u stopped with KVM exit=%u\n", vp, run->exit_reason);
        return TEST_FAIL;
    }
    return TEST_INFRA;
}

test_result_t tlfs_execute_state(const struct tlfs_state_setup *setup)
{
    struct state_vcpus vcpus = {.fd = {-1, -1}, .events = -1, .run = {MAP_FAILED, MAP_FAILED}};
    int fd, vm = -1, run_size = 0;
    void *memory = MAP_FAILED;
    test_result_t result = TEST_INFRA;
    bool synic = setup->privileges & TLFS_ACCESS_SYNIC;
    if ((setup->call_privileges & (TLFS_ACCESS_POST_MESSAGES | TLFS_ACCESS_SIGNAL_EVENTS) &&
        !setup->connection) ||
        setup->connection == TLFS_CONNECTION_CHECKED_MESSAGE) {
        puts("tlfs-skip KVM hands HvPostMessage and HvSignalEvent for unknown connections "
             "to the VMM");
        return TEST_SKIP;
    }
    if (setup->synic_overlay)
        TSKIP("KVM leaves the SIM and SIEF overlays to the VMM");
    if (setup->call_privileges & TLFS_ACCESS_EXTENDED_CALLS)
        TSKIP("KVM hands extended hypercalls to the VMM");
    fd = open(KVM_DEVICE, O_RDWR | O_CLOEXEC);
    if (fd < 0) {
        perror(KVM_DEVICE);
        return TEST_INFRA;
    }
    vm = KVM_CALL(fd, KVM_CREATE_VM, 0);
    if (vm < 0)
        goto out;
    if (synic) {
        int supported = KVM_CALL(fd, KVM_CHECK_EXTENSION, KVM_CAP_HYPERV_SYNIC2);
        if (supported <= 0) {
            if (!supported) {
                puts("tlfs-skip KVM_CAP_HYPERV_SYNIC2 unavailable");
                result = TEST_SKIP;
            }
            goto out;
        }
    }
    /* KVM implements the SynIC, the APIC MSRs and synthetic IPIs only with an in-kernel APIC. */
    if (setup->lapic) {
        struct kvm_enable_cap cap = {.cap = KVM_CAP_SPLIT_IRQCHIP};
        if (KVM_CALL(vm, KVM_ENABLE_CAP, &cap) < 0)
            goto out;
    }
    if (setup->connection == TLFS_CONNECTION_EVENT) {
        vcpus.events = eventfd(0, EFD_CLOEXEC | EFD_NONBLOCK);
        struct kvm_hyperv_eventfd assign = {.conn_id = TLFS_CONNECTION_ID, .fd = vcpus.events};
        if (vcpus.events < 0 || KVM_CALL(vm, KVM_HYPERV_EVENTFD, &assign) < 0)
            goto out;
    }
    memory = mmap(NULL, TLFS_STATE_SIZE, PROT_READ | PROT_WRITE,
                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        perror("mmap KVM state guest memory");
        goto out;
    }
    vcpus.memory = memory;
    struct tlfs_state_entry entry[TLFS_STATE_VPS];
    if (tlfs_prepare_state(memory, setup, entry) != TEST_PASS)
        goto out;
    struct kvm_userspace_memory_region slot = {
        .guest_phys_addr = TLFS_STATE_BASE, .memory_size = TLFS_STATE_SIZE,
        .userspace_addr = (uintptr_t)memory,
    };
    if (KVM_CALL(vm, KVM_SET_USER_MEMORY_REGION, &slot) < 0)
        goto out;
    run_size = KVM_CALL(fd, KVM_GET_VCPU_MMAP_SIZE, 0);
    if (run_size < (int)sizeof(struct kvm_run)) {
        fprintf(stderr, "Invalid KVM vCPU mapping size: %d\n", run_size);
        goto out;
    }
    for (unsigned i = 0; i < setup->vps; ++i) {
        vcpus.fd[i] = KVM_CALL(vm, KVM_CREATE_VCPU, i);
        if (vcpus.fd[i] < 0)
            goto out;
        result = setup->nested ? enable_nested(fd, vcpus.fd[i]) : TEST_PASS;
        if (result == TEST_PASS)
            result = configure_cpuid(fd, vcpus.fd[i], setup->privileges, setup->call_privileges,
                                     setup->features, true, setup->nested);
        if (result == TEST_PASS &&
            (setup->withheld || setup->withheld_calls || setup->withheld_features))
            result = enforce_cpuid(fd, vcpus.fd[i]);
        if (result != TEST_PASS)
            goto out;
        result = TEST_INFRA;
        if (i && setup->lapic) {
            struct kvm_mp_state mp = {.mp_state = KVM_MP_STATE_RUNNABLE};
            if (KVM_CALL(vcpus.fd[i], KVM_SET_MP_STATE, &mp) < 0)
                goto out;
        }
        if (i == 0 && (setup->features & TLFS_FEATURE_CRASH_MSRS) &&
            enable_crash_notify(vcpus.fd[i]) != TEST_PASS)
            goto out;
        if (start_state_vp(vcpus.fd[i], synic, &entry[i]) != TEST_PASS)
            goto out;
        vcpus.run[i] = mmap(NULL, run_size, PROT_READ | PROT_WRITE, MAP_SHARED, vcpus.fd[i], 0);
        if (vcpus.run[i] == MAP_FAILED) {
            perror("mmap KVM state vCPU");
            goto out;
        }
    }
    if (setup->scenario == TLFS_PROGRAM)
        result = tlfs_schedule_program(memory, setup, run_program_vp, &vcpus);
    else
        result = tlfs_schedule_state(memory, setup->vps, run_state_vp, &vcpus);
out:
    for (unsigned i = 0; i < TLFS_STATE_VPS; ++i) {
        if (vcpus.run[i] != MAP_FAILED && munmap(vcpus.run[i], run_size) != 0) {
            perror("munmap KVM state vCPU");
            result = TEST_INFRA;
        }
        if (vcpus.fd[i] >= 0)
            close(vcpus.fd[i]);
    }
    if (vcpus.events >= 0)
        close(vcpus.events);
    if (vm >= 0)
        close(vm);
    if (memory != MAP_FAILED && munmap(memory, TLFS_STATE_SIZE) != 0) {
        perror("munmap KVM state guest memory");
        result = TEST_INFRA;
    }
    close(fd);
    return result;
}
