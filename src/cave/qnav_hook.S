/* x86-64 System V hooks for 3D Quick Nav (layer 0xC06E0B70) + HUD texture IPC:
 *   qnav_foreach_hook(rdi=blip_mgr, rsi=ctx, rdx=orig_cb, ecx=layer_hash)
 *   qnav_blip_cb(rdi=ctx, rsi=blip)
 *   qnav_tex_thread(rdi=hud_blk)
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

    /* HUD frame counter + rare cold-path texture creation (runs 4x per session). */
    movq  0x98(%r13), %r12          /* ctrl->hud_addr */
    testq %r12, %r12
    jz    .Lno_hud
    cmpl  $0x44554851, 0x00(%r12)   /* hud->magic == "QHUD"? */
    jne   .Lno_hud
    lock incl 0xA8(%r12)            /* hud->game_frame_id++ */
    cmpl  $0, 0x0C(%r12)            /* hud->tex_req != 0? */
    je    .Lno_hud
    callq qnav_hud_tex_cold

.Lno_hud:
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

    /* Cold path: called with %r12 = hud_blk and %rsp 0 mod 16.
     * Preserves all caller-saved GPRs and xmm0..xmm7. */
    .p2align 4
qnav_hud_tex_cold:
    pushq %rax
    pushq %rdi
    pushq %rsi
    pushq %rdx
    pushq %rcx
    pushq %r8
    pushq %r9
    subq  $144, %rsp                /* 7 pushes (56) + ret (8) = 64 -> 0 mod 16; 144 = 9*16 -> 0 mod 16 */
    movdqu %xmm0,   0(%rsp)
    movdqu %xmm1,  16(%rsp)
    movdqu %xmm2,  32(%rsp)
    movdqu %xmm3,  48(%rsp)
    movdqu %xmm4,  64(%rsp)
    movdqu %xmm5,  80(%rsp)
    movdqu %xmm6,  96(%rsp)
    movdqu %xmm7, 112(%rsp)

    movl  0x0C(%r12), %eax
    cmpl  $1, %eax
    je    .Lreq_img
    cmpl  $3, %eax
    je    .Lreq_tex
    jmp   .Ltex_done

.Lreq_img:
    movl  $2, %eax
    xchgl %eax, 0x0C(%r12)          /* claim request 1 -> 2 */
    cmpl  $1, %eax
    jne   .Ltex_done
    movq  0x50(%r12), %rax          /* fn_rawimage_create */
    testq %rax, %rax
    jz    .Ltex_err
    movl  0x14(%r12), %ecx          /* tex_w */
    movl  0x18(%r12), %edx          /* tex_h */
    movl  %ecx, 128(%rsp)
    movl  %edx, 132(%rsp)
    leaq  128(%rsp), %rdx           /* arg3: &{w, h} */
    movl  $1, %edi                  /* arg1: format R8G8B8A8 */
    movl  $1, %esi                  /* arg2: mip count 1 */
    xorl  %ecx, %ecx
    xorl  %r8d, %r8d
    xorl  %r9d, %r9d
    callq *%rax
    testq %rax, %rax
    jz    .Ltex_err
    lock incl 0x08(%rax)            /* hold RawImage refcount */
    movq  %rax, 0x20(%r12)          /* hud->tex_img = img */
    movl  $1, 0x10(%r12)            /* hud->tex_done = 1 */
    movl  $0, 0x0C(%r12)            /* hud->tex_req = 0 */
    jmp   .Ltex_done

.Lreq_tex:
    movl  $4, %eax
    xchgl %eax, 0x0C(%r12)          /* claim request 3 -> 4 */
    cmpl  $3, %eax
    jne   .Ltex_done
    cmpq  $0, 0x20(%r12)            /* tex_img */
    je    .Ltex_err
    cmpq  $0, 0x28(%r12)            /* tex_tm */
    je    .Ltex_err
    cmpq  $0, 0x58(%r12)            /* fn_tm_create_tex */
    je    .Ltex_err
    movq  0x30(%r12), %rax          /* tex_pthread_create */
    testq %rax, %rax
    jz    .Ltex_err
    movq  $0, 128(%rsp)
    leaq  128(%rsp), %rdi           /* &tid */
    xorl  %esi, %esi                /* NULL attr */
    leaq  qnav_tex_thread(%rip), %rdx
    movq  %r12, %rcx                /* arg = hud_blk */
    callq *%rax
    testl %eax, %eax
    jnz   .Ltex_err
    jmp   .Ltex_done

.Ltex_err:
    movl  $4, 0x10(%r12)            /* hud->tex_done = 4 (error) */
    movl  $0, 0x0C(%r12)

.Ltex_done:
    movdqu   0(%rsp), %xmm0
    movdqu  16(%rsp), %xmm1
    movdqu  32(%rsp), %xmm2
    movdqu  48(%rsp), %xmm3
    movdqu  64(%rsp), %xmm4
    movdqu  80(%rsp), %xmm5
    movdqu  96(%rsp), %xmm6
    movdqu 112(%rsp), %xmm7
    addq  $144, %rsp
    popq  %r9
    popq  %r8
    popq  %rcx
    popq  %rdx
    popq  %rsi
    popq  %rdi
    popq  %rax
    retq

    .p2align 4
qnav_tex_thread:
    pushq %rbx
    movq  %rdi, %rbx
    movq  0x20(%rbx), %rdi          /* arg1: RawImage* (this) */
    movq  0x28(%rbx), %rsi          /* arg2: TextureManager* */
    callq *0x58(%rbx)               /* RawImage::GetTexture(img, tm) @ 0x092F1290 */
    movq  %rax, 0x38(%rbx)          /* hud->tex_ui = tex */
    movl  $3, 0x10(%rbx)            /* hud->tex_done = 3 */
    movl  $0, 0x0C(%rbx)            /* hud->tex_req = 0 */
    xorl  %eax, %eax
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

    /* Never expose the Player blip (0x9671E988) in filtered Quick Nav (breaks L1/R1 cycling). */
    cmpl  $0x9671E988, %eax
    je    .Lcb_skip

    movq  0x68(%r12), %rbx          /* p68 = blip->p68 */
    testq %rbx, %rbx
    jz    .Lcb_skip                 /* skip internal p68 == NULL blips */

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

.Lcb_skip:
    xorl  %eax, %eax                /* 0 = continue ForEachBlip (1 breaks loop!) */
    addq  $16, %rsp
    popq  %r15
    popq  %r14
    popq  %r13
    popq  %r12
    popq  %rbx
    retq
