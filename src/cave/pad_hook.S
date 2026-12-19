/* x86-64 System V hook for scePadReadState(int32_t handle, uint8_t *data).
 * Must be assembled with -fno-pic -fno-pie so g_qnav_ctrl_sym generates
 * R_X86_64_PC32 relocations patched at load time by cave_find.h.
 */
    .section .text
    .globl qnav_pad_hook
    .p2align 4
qnav_pad_hook:
    pushq %rbx
    pushq %r12
    pushq %r13
    movl  %edi, %ebx
    movq  %rsi, %r12
    leaq  g_qnav_ctrl_sym(%rip), %r13

    callq *0x20(%r13)           /* rc = orig_pad(handle, data) */
    incq  0x60(%r13)            /* pad_calls++ */

    testl %eax, %eax
    jnz   .Ldone
    testq %r12, %r12
    jz    .Ldone
    cmpl  $0, 0x38(%r13)        /* pad_active == 0? */
    je    .Ldone

    movl  (%r12), %edx          /* own = *(uint32_t *)data */
    movl  %edx, %ecx
    andl  $0x7fffffff, %ecx     /* own_btns */
    movzbl 8(%r12), %r8d        /* raw analog L2 */
    movzbl 9(%r12), %r9d        /* raw analog R2 */

    /* Claim primary_handle when input arrives or none is set yet. */
    testl %ecx, %ecx
    jnz   .Lclaim
    cmpl  $40, %r8d
    jae   .Lclaim
    cmpl  $40, %r9d
    jae   .Lclaim
    cmpl  $-1, 0x5C(%r13)
    jne   .Lcheck_primary
.Lclaim:
    movl  %ebx, 0x5C(%r13)

.Lcheck_primary:
    cmpl  %ebx, 0x5C(%r13)
    jne   .Lmask
    movl  %ecx, 0x50(%r13)      /* raw_buttons */
    movb  %r8b, 0x58(%r13)      /* raw_l2 */
    movb  %r9b, 0x59(%r13)      /* raw_r2 */
    incl  0x54(%r13)            /* raw_seq++ */

.Lmask:
    movl  0x3C(%r13), %r10d     /* mask_buttons */
    testl %r10d, %r10d
    jz    .Ldone
    movl  %r10d, %r11d
    notl  %r11d
    andl  %r11d, %edx
    movl  %edx, (%r12)

    testl $0x300, %r10d         /* L2 (0x100) or R2 (0x200) masked? */
    jz    .Ldone
    movb  $0, 8(%r12)
    movb  $0, 9(%r12)

.Ldone:
    popq  %r13
    popq  %r12
    popq  %rbx
    retq
