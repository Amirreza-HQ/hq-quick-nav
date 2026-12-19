/* x86-64 System V hooks for 3D Quick Nav (layer 0xC06E0B70):
 *   qnav_foreach_hook(rdi=blip_mgr, rsi=ctx, rdx=orig_cb, ecx=layer_hash)
 *   qnav_blip_cb(rdi=ctx, rsi=blip)
 *
 * Must be assembled with -fno-pic -fno-pie so g_qnav_ctrl_sym generates
 * R_X86_64_PC32 relocations patched at load time by cave_find.h.
 */
    .section .text
    .globl qnav_foreach_hook
    .p2align 4
qnav_foreach_hook:
    pushq %rbx
    pushq %r12
    pushq %r13
    leaq  g_qnav_ctrl_sym(%rip), %r13
    incq  0x40(%r13)                /* foreach_calls++ */

    cmpl  $0xC06E0B70, %ecx
    jne   .Lpass
    cmpl  $0, 0x08(%r13)            /* filter_active == 0? */
    je    .Lpass
    movq  0x68(%r13), %rax          /* qn_state_addr */
    testq %rax, %rax
    jz    .Lpass
    cmpl  $4, (%rax)                /* QuickNav.state == 4 (Reveal)? */
    jne   .Lpass
    testq %rsi, %rsi
    jz    .Lpass

    movq  %rsi, %rbx                /* save ctx */
    movq  0x30(%rbx), %r12          /* save orig ctx->filter_ptr */
    movq  %r12, 0x78(%r13)          /* ctrl->saved_filter_ptr = orig */
    leaq  0x80(%r13), %rax          /* &ctrl->allow_all_filter */
    movq  %rax, 0x30(%rbx)
    leaq  qnav_blip_cb(%rip), %rdx  /* wrap per-blip callback */
    callq *0x10(%r13)               /* orig_foreach(blip_mgr, ctx, qnav_blip_cb, layer) */
    movq  %r12, 0x30(%rbx)          /* restore orig ctx->filter_ptr */
    movq  $0, 0x78(%r13)            /* clear saved_filter_ptr */
    popq  %r13
    popq  %r12
    popq  %rbx
    retq

.Lpass:
    callq *0x10(%r13)
    popq  %r13
    popq  %r12
    popq  %rbx
    retq

    .p2align 4
qnav_blip_cb:
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    subq  $16, %rsp                 /* keep %rsp 16-byte aligned for orig_cb */

    leaq  g_qnav_ctrl_sym(%rip), %r13
    cmpl  $0, 0x08(%r13)            /* filter_active == 0? */
    je    .Lcb_pass
    testq %rsi, %rsi
    jz    .Lcb_pass

    movq  %rsi, %r12                /* blip */

    /* Always preserve Marked GPS Destinations (0xE2C1401B) and Waypoints (0xD7CB96B5). */
    movl  0x110(%r12), %eax
    cmpl  $0xE2C1401B, %eax
    je    .Lcb_pass
    cmpl  $0xD7CB96B5, %eax
    je    .Lcb_pass

    movq  0x68(%r12), %rbx          /* p68 = blip->p68 */
    testq %rbx, %rbx
    jz    .Lcb_pass

    /* Save original p68->b64, p68->f5c, blip->i94 */
    movzbl 0x64(%rbx), %eax
    movb   %al, (%rsp)
    movl   0x5C(%rbx), %r15d
    movl   0x94(%r12), %r14d

    /* Test allowed_bitset[idx], where idx = blip->handle >> 8 */
    movl   0x140(%r12), %eax
    shrl   $8, %eax
    cmpl   $3300, %eax
    jae    .Lnot_allowed
    movl   %eax, %ecx
    shrl   $3, %ecx
    movzbl 0x100(%r13,%rcx,1), %edx
    andl   $7, %eax
    btl    %eax, %edx
    jnc    .Lnot_allowed

    /* Show marker (force p68 visible + opacity 1.0f + optional 360 edge arrow) */
    movb   $0, 0x64(%rbx)
    movl   $0x3F800000, 0x5C(%rbx)
    movl   $-25, %eax
    movl   $-100, %ecx
    cmpl   $0, 0x0C(%r13)           /* edge_arrows != 0? */
    cmovnel %ecx, %eax
    movl   %eax, 0x94(%r12)
    incl   0x48(%r13)               /* shown_calls++ */
    jmp    .Lcall_orig

.Lnot_allowed:
    /* If overlay_vanilla == 0, hide immediately. */
    cmpl   $0, 0x70(%r13)
    je     .Lhide

    /* Overlay mode: check saved vanilla ctx->filter_ptr (without clobbering %rdi/%rsi). */
    movq   0x78(%r13), %rax         /* saved_filter_ptr */
    testq  %rax, %rax
    jz     .Lcb_pass                /* null filter_ptr -> vanilla allows everything */

    movl   0x04(%rax), %ecx         /* fp->cnt */
    movq   0x08(%rax), %rdx         /* fp->ptr (uint32_t *cats) */
    movzbl 0x10(%rax), %r8d         /* fp->is_blacklist */
    movl   0x110(%r12), %r9d        /* blip->cat */

    testl  %ecx, %ecx
    jz     .Lvan_not_found
    testq  %rdx, %rdx
    jz     .Lvan_not_found
    cmpl   $64, %ecx                /* safety cap */
    jbe    .Lvan_loop
    movl   $64, %ecx

.Lvan_loop:
    cmpl   %r9d, (%rdx)
    je     .Lvan_found
    addq   $4, %rdx
    decl   %ecx
    jnz    .Lvan_loop

.Lvan_not_found:
    testl  %r8d, %r8d               /* is_blacklist != 0 and not found -> vanilla pass */
    jnz    .Lcb_pass
    jmp    .Lhide                   /* whitelist and not found -> hide */

.Lvan_found:
    testl  %r8d, %r8d               /* is_blacklist != 0 and found -> hide */
    jnz    .Lhide
    jmp    .Lcb_pass                /* whitelist and found -> vanilla pass */

.Lhide:
    movb   $16, 0x64(%rbx)          /* hide marker */
    incl   0x4C(%r13)               /* hidden_calls++ */

.Lcall_orig:
    callq  *0x18(%r13)              /* orig_cb(ctx, blip) -> %al */

    /* Restore original p68->b64, p68->f5c, blip->i94 without clobbering %al */
    movzbl (%rsp), %ecx
    movb   %cl, 0x64(%rbx)
    movl   %r15d, 0x5C(%rbx)
    movl   %r14d, 0x94(%r12)

    addq  $16, %rsp
    popq  %r15
    popq  %r14
    popq  %r13
    popq  %r12
    popq  %rbx
    retq

.Lcb_pass:
    callq *0x18(%r13)
    addq  $16, %rsp
    popq  %r15
    popq  %r14
    popq  %r13
    popq  %r12
    popq  %rbx
    retq
