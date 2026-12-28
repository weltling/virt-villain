/* SPDX-License-Identifier: Apache-2.0 */
#ifndef TLFS_NESTED_H
#define TLFS_NESTED_H

/*
 * Nested hypervisor for guest programs. The test sets .nested = true and requests
 * TLFS_ACCESS_APIC for the VP assist page. TLFS_NESTED(id) defines the code of the nested
 * guest, which shares the page tables, descriptor tables and RAM of the VP that runs it. It
 * calls its hypervisor with NESTED_CALL(). A return from it arrives as NESTED_DONE.
 */

#include "tlfs/program.h"

/* Heap pages in use. Tests are free to use pages 0 to 15 and 26 to 31. */
#define VMCS(vp) ((struct tlfs_vmcs *)(uintptr_t)PAGE(16 + (vp)))
#define VMXON_REGION(vp) PAGE(18 + (vp))
#define NESTED_STACK(vp) PAGE(20 + (vp))
#define NESTED_ASSIST(vp) PAGE(22 + (vp))
#define PARTITION_ASSIST PAGE(24)
/* All zero, so that the nested guest accesses MSRs without an exit. */
#define NESTED_MSR_BITMAP PAGE(25)

/* Enlightened VMCS version 1. TLFS 6.0b section 16.11.2. */
struct tlfs_vmcs {
    uint32_t version, abort;
    uint16_t host_es, host_cs, host_ss, host_ds, host_fs, host_gs, host_tr;
    uint64_t host_pat, host_efer, host_cr0, host_cr3, host_cr4;
    uint64_t host_sysenter_esp, host_sysenter_eip, host_rip;
    uint32_t host_sysenter_cs, pin_controls, exit_controls, secondary_controls;
    uint64_t io_bitmap_a, io_bitmap_b, msr_bitmap;
    /* Segments in the order ES, CS, SS, DS, FS, GS, LDTR and TR. */
    uint16_t guest_selector[8];
    uint32_t guest_limit[8], guest_gdtr_limit, guest_idtr_limit, guest_attributes[8];
    uint64_t guest_base[8], guest_gdtr_base, guest_idtr_base;
    uint64_t reserved1[3];
    uint64_t exit_msr_store, exit_msr_load, entry_msr_load, cr3_target[4];
    uint32_t fault_mask, fault_match, cr3_target_count;
    uint32_t exit_msr_store_count, exit_msr_load_count, entry_msr_load_count;
    uint64_t tsc_offset, virtual_apic, working_vmcs;
    uint64_t guest_debug_ctl, guest_pat, guest_efer, guest_pdpte[4], guest_pending_debug;
    uint64_t guest_sysenter_esp, guest_sysenter_eip;
    uint32_t guest_activity, guest_sysenter_cs;
    uint64_t cr0_mask, cr4_mask, cr0_shadow, cr4_shadow;
    uint64_t guest_cr0, guest_cr3, guest_cr4, guest_dr7;
    uint64_t host_fs_base, host_gs_base, host_tr_base, host_gdtr_base, host_idtr_base, host_rsp;
    uint64_t ept_root;
    uint16_t vpid, reserved2[3];
    uint64_t reserved3[5];
    uint64_t exit_gpa;
    uint32_t instruction_error, exit_reason, exit_interruption, exit_error_code;
    uint32_t vectoring_info, vectoring_error_code, exit_length, exit_instruction_info;
    uint64_t exit_qualification, exit_io[4], exit_gva;
    uint64_t guest_rsp, guest_rflags;
    uint32_t guest_interruptibility, processor_controls, exception_bitmap, entry_controls;
    uint32_t entry_interruption, entry_error_code, entry_length, tpr_threshold;
    uint64_t guest_rip;
    uint32_t clean_fields, reserved4, synthetic_controls, enlightenments, vp_id;
    uint64_t vm_id, partition_assist, reserved5[4];
    uint64_t guest_bndcfgs, reserved6[7];
    uint64_t xss_bitmap, encls_bitmap, reserved7[6];
};
_Static_assert(offsetof(struct tlfs_vmcs, host_pat) == 24 &&
               offsetof(struct tlfs_vmcs, guest_rip) % 8 == 0 &&
               sizeof(struct tlfs_vmcs) <= TLFS_STATE_PAGE, "enlightened VMCS ABI");

enum { SEGMENT_ES, SEGMENT_CS, SEGMENT_SS, SEGMENT_DS, SEGMENT_FS, SEGMENT_GS, SEGMENT_LDTR,
       SEGMENT_TR };
enum { NESTED_RAX, NESTED_RCX, NESTED_RDX, NESTED_RBX, NESTED_RBP = 5, NESTED_RSI, NESTED_RDI };

/* Bits of enlightenments. */
#define VMCS_DIRECT_FLUSH 1U
#define VMCS_MSR_BITMAP 2U

/* Clean fields. */
enum {
    CLEAN_IO_BITMAP = 1 << 0, CLEAN_MSR_BITMAP = 1 << 1, CLEAN_CONTROL_GRP2 = 1 << 2,
    CLEAN_CONTROL_GRP1 = 1 << 3, CLEAN_CONTROL_PROC = 1 << 4, CLEAN_CONTROL_EVENT = 1 << 5,
    CLEAN_CONTROL_ENTRY = 1 << 6, CLEAN_CONTROL_EXCPN = 1 << 7, CLEAN_CRDR = 1 << 8,
    CLEAN_CONTROL_XLAT = 1 << 9, CLEAN_GUEST_BASIC = 1 << 10, CLEAN_GUEST_GRP1 = 1 << 11,
    CLEAN_GUEST_GRP2 = 1 << 12, CLEAN_HOST_POINTER = 1 << 13, CLEAN_HOST_GRP1 = 1 << 14,
    CLEAN_ENLIGHTENMENTS = 1 << 15, CLEAN_ALL = 0xffff,
};

enum {
    PIN_EXTERNAL_INTERRUPT = 1 << 0,
    PROC_TSC_OFFSET = 1 << 3, PROC_HLT = 1 << 7, PROC_TPR_SHADOW = 1 << 21,
    PROC_IO_BITMAPS = 1 << 25, PROC_MSR_BITMAPS = 1 << 28,
    SECONDARY_EPT = 1 << 1, SECONDARY_VPID = 1 << 5,
};
#define PROC_SECONDARY (1U << 31)

enum {
    EXIT_EXCEPTION = 0, EXIT_EXTERNAL_INTERRUPT = 1, EXIT_CPUID = 10, EXIT_HLT = 12,
    EXIT_VMCALL = 18, EXIT_CR_ACCESS = 28, EXIT_IO = 30, EXIT_MSR_READ = 31, EXIT_MSR_WRITE = 32,
    EXIT_TPR = 43, EXIT_EPT_VIOLATION = 48,
};
#define EXIT_AFTER_FLUSH 0x10000031U

/* Interruption information. */
#define EVENT(type, vector) (1U << 31 | (uint32_t)(type) << 8 | (vector))
#define EVENT_ERROR_CODE (1U << 11)
enum { EVENT_INTERRUPT = 0, EVENT_NMI = 2, EVENT_EXCEPTION = 3, EVENT_SOFTWARE_INTERRUPT = 4 };

/* Defines the function that the nested guest runs. Place it before TLFS_GUEST(). */
#define TLFS_NESTED(id) \
    TLFS_GUEST_CODE \
    __attribute__((used, noinline, no_stack_protector, section("tlfs_" #id))) \
    static void nested_##id(struct tlfs_state *state __attribute__((unused)), \
                            uint32_t vp __attribute__((unused)))
#define NESTED_ENTRY(id) __extension__ ({ \
    uint64_t entry_; \
    __asm__ ("lea %c1(%%rip), %0" : "=r"(entry_) : "i"(nested_##id)); \
    entry_; \
})
#define NESTED_DONE 0x7fffffff
/* RCX is zero, because the outer hypervisor takes the flush calls when it handles them. */
#define NESTED_CALL(code) \
    __asm__ volatile ("vmcall" :: "a"((uint64_t)(code)), "c"(UINT64_C(0)) : "memory", "cc")

/* Adds the wanted bits to the ones that the control MSR requires. */
TLFS_INLINE uint32_t vmx_control(struct tlfs_state *state, uint32_t msr, uint32_t wanted)
{
    uint64_t allowed = rdmsr(msr);
    if (~(allowed >> 32) & wanted)
        UNSUPPORTED();
    return (uint32_t)allowed | wanted;
}
#define MSR_VMX_PIN UINT32_C(0x48d)
#define MSR_VMX_PROC UINT32_C(0x48e)
#define MSR_VMX_EXIT UINT32_C(0x48f)
#define MSR_VMX_ENTRY UINT32_C(0x490)
#define MSR_VMX_SECONDARY UINT32_C(0x48b)

/* Makes the VMCS the current enlightened one of the VP. */
TLFS_INLINE void use_vmcs(uint32_t vp, uint64_t vmcs)
{
    store(NESTED_ASSIST(vp) + 40, 1);
    store(NESTED_ASSIST(vp) + 48, vmcs);
}

/* Enters VMX operation with enlightened VMCSs. */
TLFS_INLINE void enable_vmx(struct tlfs_state *state, uint32_t vp)
{
    enum { FEATURE_CONTROL = 0x3a, LOCKED_VMX = 5, VMXE = 1 << 13, VMX_BASIC = 0x480 };
    uint64_t region = VMXON_REGION(vp);
    uint8_t failed;
    if ((rdmsr(FEATURE_CONTROL) & LOCKED_VMX) != LOCKED_VMX)
        wrmsr(FEATURE_CONTROL, LOCKED_VMX);
    write_cr4(read_cr4() | VMXE);
    store32(region, (uint32_t)rdmsr(VMX_BASIC) & 0x7fffffff);
    __asm__ volatile ("vmxon %1; setna %0" : "=qm"(failed) : "m"(region) : "memory", "cc");
    CHECK_EQ(failed, 0);
    wrmsr(MSR_ASSIST, NESTED_ASSIST(vp) | ENABLE);
    use_vmcs(vp, (uintptr_t)VMCS(vp));
}

TLFS_INLINE uint8_t vmclear(uint64_t vmcs)
{
    uint8_t failed;
    __asm__ volatile ("vmclear %1; setna %0" : "=qm"(failed) : "m"(vmcs) : "memory", "cc");
    return failed;
}

/* Fills the VMCS from the state of the VP. The nested guest starts at entry. */
TLFS_INLINE void build_vmcs(struct tlfs_state *state, uint32_t vp, struct tlfs_vmcs *vmcs,
                            uint64_t stack, uint64_t entry)
{
    enum { EXIT_HOST_64 = 1 << 9, EXIT_LOAD_PAT = 1 << 19, EXIT_LOAD_EFER = 1 << 21,
           ENTRY_GUEST_64 = 1 << 9, ENTRY_LOAD_PAT = 1 << 14, ENTRY_LOAD_EFER = 1 << 15,
           UNUSABLE = 1 << 16 };
    uint64_t cr0, tss = TLFS_STATE_TSS + 128 * (uint64_t)vp;
    uint16_t tr;
    __asm__ volatile ("mov %%cr0, %0; str %1" : "=r"(cr0), "=m"(tr));
    for (unsigned i = 0; i < sizeof(*vmcs); i += 8)
        store((uintptr_t)vmcs + i, 0);
    vmcs->version = 1;
    vmcs->pin_controls = vmx_control(state, MSR_VMX_PIN, 0);
    vmcs->processor_controls = vmx_control(state, MSR_VMX_PROC, PROC_MSR_BITMAPS);
    vmcs->msr_bitmap = NESTED_MSR_BITMAP;
    vmcs->exit_controls = vmx_control(state, MSR_VMX_EXIT,
                                      EXIT_HOST_64 | EXIT_LOAD_PAT | EXIT_LOAD_EFER);
    vmcs->entry_controls = vmx_control(state, MSR_VMX_ENTRY,
                                       ENTRY_GUEST_64 | ENTRY_LOAD_PAT | ENTRY_LOAD_EFER);
    vmcs->host_es = vmcs->host_ss = vmcs->host_ds = 0x10;
    vmcs->host_cs = 0x08;
    vmcs->host_tr = tr;
    vmcs->host_pat = vmcs->guest_pat = rdmsr(MSR_PAT);
    vmcs->host_efer = vmcs->guest_efer = rdmsr(MSR_EFER);
    vmcs->host_cr0 = vmcs->guest_cr0 = cr0;
    vmcs->host_cr3 = vmcs->guest_cr3 = read_cr3();
    vmcs->host_cr4 = vmcs->guest_cr4 = read_cr4();
    vmcs->host_gs_base = (uintptr_t)state;
    vmcs->host_tr_base = tss;
    vmcs->host_gdtr_base = vmcs->guest_gdtr_base = TLFS_STATE_GDT;
    vmcs->host_idtr_base = vmcs->guest_idtr_base = TLFS_STATE_IDT;
    vmcs->guest_gdtr_limit = 87;
    vmcs->guest_idtr_limit = 0xfff;
    for (unsigned i = 0; i < 6; ++i) {
        vmcs->guest_selector[i] = 0x10;
        vmcs->guest_limit[i] = UINT32_MAX;
        vmcs->guest_attributes[i] = 0xc093;
    }
    vmcs->guest_selector[SEGMENT_CS] = 0x08;
    vmcs->guest_attributes[SEGMENT_CS] = 0xa09b;
    vmcs->guest_base[SEGMENT_GS] = (uintptr_t)state;
    vmcs->guest_attributes[SEGMENT_LDTR] = UNUSABLE;
    vmcs->guest_selector[SEGMENT_TR] = tr;
    vmcs->guest_limit[SEGMENT_TR] = 103;
    vmcs->guest_attributes[SEGMENT_TR] = 0x8b;
    vmcs->guest_base[SEGMENT_TR] = tss;
    vmcs->guest_dr7 = 0x400;
    vmcs->guest_rflags = 2;
    vmcs->working_vmcs = UINT64_MAX;
    /* A return from the nested function repeats NESTED_CALL(NESTED_DONE). */
    store(stack, UINT64_C(0x0fc9317fffffffb8));
    store(stack + 8, 0xf4ebc101);
    store(stack + TLFS_STATE_PAGE - 8, stack);
    vmcs->guest_rsp = stack + TLFS_STATE_PAGE - 8;
    vmcs->guest_rip = entry;
    for (unsigned i = 0; i < 16; ++i)
        state->nested[i] = 0;
    state->nested[NESTED_RDI] = (uintptr_t)state;
    state->nested[NESTED_RSI] = vp;
    state->launched = 0;
    state->clean = 0;
}

/* Runs the nested guest until the next exit. Returns zero, or RFLAGS when the entry fails. */
TLFS_INLINE uint64_t try_enter(struct tlfs_state *state, struct tlfs_vmcs *vmcs)
{
    uint32_t launched = state->launched;
    /* The hypervisor may set clean fields. This function changes the host RIP and RSP. */
    vmcs->clean_fields &= state->clean & ~(CLEAN_HOST_POINTER | CLEAN_HOST_GRP1);
    state->entry_flags = 0;
#define NESTED_REGISTER(name, index) name ", %%gs:%c[nested] + 8 * " #index "\n\t"
#define NESTED_LOAD(name, index) "mov %%gs:%c[nested] + 8 * " #index ", " name "\n\t"
    __asm__ volatile ("lea -128(%%rsp), %%rsp\n\t"
                      "push %%rbx\n\t"
                      "push %%rbp\n\t"
                      "lea 3f(%%rip), %%rdx\n\t"
                      "mov %%rdx, %c[host_rip](%%rax)\n\t"
                      "mov %%rsp, %c[host_rsp](%%rax)\n\t"
                      "test %%ecx, %%ecx\n\t"
                      NESTED_LOAD("%%rax", 0) NESTED_LOAD("%%rcx", 1) NESTED_LOAD("%%rdx", 2)
                      NESTED_LOAD("%%rbx", 3) NESTED_LOAD("%%rbp", 5) NESTED_LOAD("%%rsi", 6)
                      NESTED_LOAD("%%rdi", 7) NESTED_LOAD("%%r8", 8) NESTED_LOAD("%%r9", 9)
                      NESTED_LOAD("%%r10", 10) NESTED_LOAD("%%r11", 11) NESTED_LOAD("%%r12", 12)
                      NESTED_LOAD("%%r13", 13) NESTED_LOAD("%%r14", 14) NESTED_LOAD("%%r15", 15)
                      "jnz 1f\n\t"
                      "vmlaunch\n\t"
                      "jmp 2f\n"
                      "1: vmresume\n"
                      "2: pushfq\n\t"
                      "popq %%gs:%c[flags]\n\t"
                      "jmp 4f\n"
                      "3:\n\t"
                      "mov " NESTED_REGISTER("%%rax", 0) "mov " NESTED_REGISTER("%%rcx", 1)
                      "mov " NESTED_REGISTER("%%rdx", 2) "mov " NESTED_REGISTER("%%rbx", 3)
                      "mov " NESTED_REGISTER("%%rbp", 5) "mov " NESTED_REGISTER("%%rsi", 6)
                      "mov " NESTED_REGISTER("%%rdi", 7) "mov " NESTED_REGISTER("%%r8", 8)
                      "mov " NESTED_REGISTER("%%r9", 9) "mov " NESTED_REGISTER("%%r10", 10)
                      "mov " NESTED_REGISTER("%%r11", 11) "mov " NESTED_REGISTER("%%r12", 12)
                      "mov " NESTED_REGISTER("%%r13", 13) "mov " NESTED_REGISTER("%%r14", 14)
                      "mov " NESTED_REGISTER("%%r15", 15)
                      "4:\n\t"
                      "pop %%rbp\n\t"
                      "pop %%rbx\n\t"
                      "lea 128(%%rsp), %%rsp"
                      : "+a"(vmcs), "+c"(launched)
                      : [host_rip] "i"(offsetof(struct tlfs_vmcs, host_rip)),
                        [host_rsp] "i"(offsetof(struct tlfs_vmcs, host_rsp)),
                        [nested] "i"(offsetof(struct tlfs_state, nested)),
                        [flags] "i"(offsetof(struct tlfs_state, entry_flags))
                      : "rdx", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14",
                        "r15", "memory", "cc");
#undef NESTED_REGISTER
#undef NESTED_LOAD
    if (!state->entry_flags)
        state->launched = 1;
    return state->entry_flags;
}

/* Runs the nested guest until an exit with the given reason. */
#define EXPECT_EXIT(vmcs, reason) do { \
    CHECK_EQ(try_enter(state, (vmcs)), 0); \
    CHECK_EQ((vmcs)->exit_reason, (reason)); \
} while (0)
/* Continues behind the instruction that caused the exit. */
#define SKIP_INSTRUCTION(vmcs) ((vmcs)->guest_rip += (vmcs)->exit_length)
/* The nested guest must call its hypervisor with the code next. */
#define EXPECT_CALL(vmcs, code) do { \
    EXPECT_EXIT(vmcs, EXIT_VMCALL); \
    CHECK_EQ(state->nested[NESTED_RAX], (code)); \
    SKIP_INSTRUCTION(vmcs); \
} while (0)

/* Second level translation. Tables start in the heap page first and take four pages. */
#define EPT_READ UINT64_C(1)
#define EPT_WRITE UINT64_C(2)
#define EPT_EXECUTE UINT64_C(4)
#define EPT_MEMORY_WB (UINT64_C(6) << 3)
#define EPT_ALL (EPT_READ | EPT_WRITE | EPT_EXECUTE | EPT_MEMORY_WB)
/* Bits of the root for write back tables with four levels. */
#define EPT_WRITE_BACK UINT64_C(0x1e)

/* Address of the entry for a GPA below 2 MiB. */
TLFS_INLINE uint64_t ept_entry(unsigned first, uint64_t gpa)
{
    return PAGE(first + 3) + 8 * (gpa >> 12);
}

/* Maps the first 2 MiB and the local APIC one to one. */
TLFS_INLINE void build_ept(unsigned first)
{
    const uint64_t table = EPT_READ | EPT_WRITE | EPT_EXECUTE;
    for (unsigned i = 0; i < 512; ++i) {
        store(PAGE(first) + 8 * i, 0);
        store(PAGE(first + 1) + 8 * i, 0);
        store(PAGE(first + 2) + 8 * i, 0);
        store(PAGE(first + 3) + 8 * i, (uint64_t)i << 12 | EPT_ALL);
    }
    store(PAGE(first), PAGE(first + 1) | table);
    store(PAGE(first + 1), PAGE(first + 2) | table);
    /* The APIC shares the directory, which repeats every 1 GiB in these tests. */
    store(PAGE(first + 1) + 8 * (TLFS_PROGRAM_APIC >> 30), PAGE(first + 2) | table);
    store(PAGE(first + 2), PAGE(first + 3) | table);
    store(PAGE(first + 2) + 8 * (TLFS_PROGRAM_APIC >> 21 & 511),
          (TLFS_PROGRAM_APIC & ~UINT64_C(0x1fffff)) | PTE_LARGE | table);
}

TLFS_INLINE void invept(uint64_t root)
{
    uint64_t descriptor[2] = {root, 0};
    __asm__ volatile ("invept %0, %1" :: "m"(descriptor), "r"(UINT64_C(1)) : "memory", "cc");
}

TLFS_INLINE void invvpid(uint64_t vpid)
{
    uint64_t descriptor[2] = {vpid, 0};
    __asm__ volatile ("invvpid %0, %1" :: "m"(descriptor), "r"(UINT64_C(1)) : "memory", "cc");
}

/* Lets the outer hypervisor handle the flush calls of the nested guest. */
TLFS_INLINE void enable_direct_flush(uint32_t vp, struct tlfs_vmcs *vmcs)
{
    if (vp == 0) {
        wrmsr(MSR_GUEST_OS_ID, OS_ID);
        wrmsr(MSR_HYPERCALL, TLFS_HYPERCALL_PAGE | ENABLE);
        SHARED[7] = 1;
    }
    while (!SHARED[7])
        pause_cpu();
    store32(NESTED_ASSIST(vp) + 32, 1);
    vmcs->enlightenments = VMCS_DIRECT_FLUSH;
    vmcs->vp_id = vp;
    vmcs->vm_id = 1;
    vmcs->partition_assist = PARTITION_ASSIST;
}

/* Prepares VMX operation and the VMCS of the VP. */
#define SETUP_NESTED(id) \
    struct tlfs_vmcs *vmcs = VMCS(vp); \
    enable_vmx(state, vp); \
    build_vmcs(state, vp, vmcs, NESTED_STACK(vp), NESTED_ENTRY(id))

#endif
