/* x86-64 System V hook at HAL::EndDisplay call site 0x00913576 (call 0x00911EA0):
 *   qnav_render_hook(rdi=HAL*)
 *
 * Draws up to 2 premultiplied RGBA8 textured screen-space quads through GTA VI's
 * own Scaleform HAL GPU pipeline, then tail-calls fn_endscene_inner(HAL*).
 *
 * Must be assembled with -fno-pic -fno-pie so g_qnav_hud_sym generates
 * R_X86_64_PC32 relocations patched at load time by cave_find.h.
 */
    .section .text
    .globl qnav_render_hook
    .p2align 4
qnav_render_hook:
    pushq %rbp
    movq  %rsp, %rbp
    pushq %rbx
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
    pushq %rdi
    pushq %rsi
    pushq %rdx
    pushq %rcx
    pushq %r8
    pushq %r9
    andq  $-32, %rsp                /* 32-byte aligned for AVX ymm saves */
    subq  $224, %rsp                /* [0..31] outgoing stack args, [32..223] ymm0..ymm5 */
    vmovdqa %ymm0,  32(%rsp)
    vmovdqa %ymm1,  64(%rsp)
    vmovdqa %ymm2,  96(%rsp)
    vmovdqa %ymm3, 128(%rsp)
    vmovdqa %ymm4, 160(%rsp)
    vmovdqa %ymm5, 192(%rsp)

    leaq  g_qnav_hud_sym(%rip), %r12
    movq  %rdi, %rbx                /* %rbx = HAL* */

    cmpl  $0x44554851, 0x00(%r12)   /* hud->magic == "QHUD"? */
    jne   .Ldone
    cmpl  $0, 0x08(%r12)            /* hud->ui_enabled != 0? */
    je    .Ldone

    /* Resolve active render target dimensions: [[HAL+0x9BA0]+0x124D0]+0x08 -> +0x38/+0x3A */
    movq  0x9BA0(%rbx), %rax        /* grc_ctx */
    testq %rax, %rax
    jz    .Ldone
    movq  0x124D0(%rax), %rax       /* rt */
    testq %rax, %rax
    jz    .Ldone
    movq  0x08(%rax), %rax          /* rt_tex */
    testq %rax, %rax
    jz    .Ldone
    movzwl 0x38(%rax), %ecx         /* rt_w */
    movzwl 0x3A(%rax), %edx         /* rt_h */

    lock incl 0xBC(%r12)            /* render_calls++ */
    movq  %rbx, 0xD0(%r12)          /* last_hal */
    movl  %ecx, 0xC4(%r12)          /* last_rt_w */
    movl  %edx, 0xC8(%r12)          /* last_rt_h */

    cmpl  $1280, %ecx
    jb    .Ldone
    cmpl  $720, %edx
    jb    .Ldone

    movq  0x48(%r12), %rax          /* target_hal (0 = any) */
    testq %rax, %rax
    jz    .Lhal_ok
    cmpq  %rax, %rbx
    jne   .Ldone
.Lhal_ok:
    cmpq  $1, 0x1B0(%rbx)           /* root render target stack depth <= 1 */
    ja    .Ldone

    /* Frame pass dedupe: draw ONLY on the LAST full-screen Scaleform pass per game frame. */
    movl  0xA8(%r12), %r15d         /* game_frame_id */
    cmpl  %r15d, 0xAC(%r12)         /* drawn_frame_id == game_frame_id? */
    je    .Ldone
    cmpl  %r15d, 0xB0(%r12)         /* passes_frame_id != game_frame_id? */
    je    .Lsame_frame
    movl  0xB4(%r12), %eax          /* prev passes_this_frame */
    testl %eax, %eax
    jnz   .Lstore_ppf
    movl  $1, %eax
.Lstore_ppf:
    movl  %eax, 0xB8(%r12)          /* passes_per_frame = max(1, prev) */
    movl  $0, 0xB4(%r12)            /* passes_this_frame = 0 */
    movl  %r15d, 0xB0(%r12)         /* passes_frame_id = game_frame_id */
.Lsame_frame:
    incl  0xB4(%r12)                /* passes_this_frame++ */
    movl  0xB4(%r12), %eax
    cmpl  0xB8(%r12), %eax          /* passes_this_frame < passes_per_frame? */
    jb    .Ldone
    movl  %r15d, 0xAC(%r12)         /* drawn_frame_id = game_frame_id */

    /* Draw panel 0 (Top Filter Bar) and panel 1 (Bottom-Left Prompts). */
    xorl  %r15d, %r15d
.Lpanel_loop:
    cmpl  $2, %r15d
    jae   .Ldone
    movq  %r15, %rax
    imulq $0xA0, %rax, %rax
    leaq  0xE0(%r12,%rax,1), %r14   /* %r14 = &hud->panels[i] */

    cmpl  $0, 0x88(%r14)            /* panel->visible != 0? */
    je    .Lnext_panel
    cmpq  $0, 0x60(%r14)            /* panel->tex_ui != 0? */
    je    .Lnext_panel

    /* 1) Normal premultiplied alpha blend + Solid raster mode */
    movq  %rbx, %rdi
    movl  $1, %esi
    movl  $1, %edx
    callq *0x68(%r12)               /* fn_apply_blend(HAL*, 1, 1) */

    movq  %rbx, %rdi
    xorl  %esi, %esi
    callq *0x70(%r12)               /* fn_apply_raster(HAL*, 0) */

    /* 2) Bind Scaleform textured-quad shader (0x0A) */
    leaq  0x1248(%rbx), %r13        /* ShaderInterface* */
    movq  %r13, %rdi
    movl  $0x0A, %esi
    movq  0x9B70(%rbx), %rdx        /* ShaderMgr* */
    callq *0x78(%r12)               /* fn_set_shader */
    testb %al, %al
    jz    .Lnext_panel

    /* Exact ShaderInterface init guard from 0x09108589 */
    cmpb  $0, 0x12A8(%rbx)
    jne   .Lsi_ready
    movb  $1, 0x12A8(%rbx)
    movl  $1, 0x12AC(%rbx)
    vxorps %xmm0, %xmm0, %xmm0
    vmovups %ymm0, 0x1260(%rbx)
    movq  $0, 0x127E(%rbx)
    vmovups %ymm0, 0x1288(%rbx)
.Lsi_ready:
    /* 3) Set cxform_mul (reg 8) and cxform_add (reg 7) for smooth alpha fade */
    movq  %r13, %rdi
    leaq  0x2568(%rbx), %rsi
    movl  $8, %edx
    leaq  0x40(%r14), %rcx          /* panel->cxform_mul */
    movl  $4, %r8d
    xorl  %r9d, %r9d
    movl  $0, 0(%rsp)
    callq *0x80(%r12)               /* fn_set_uniform */

    movq  %r13, %rdi
    leaq  0x2568(%rbx), %rsi
    movl  $7, %edx
    leaq  0x50(%r14), %rcx          /* panel->cxform_add */
    movl  $4, %r8d
    xorl  %r9d, %r9d
    movl  $0, 0(%rsp)
    callq *0x80(%r12)               /* fn_set_uniform */

    /* 4) Upload screen MVP (ymm0), bind texture + UV matrix, bind quad VB, draw, flush */
    vmovups 0x00(%r14), %ymm0       /* panel->mvp */
    movl  $1, %edi
    leaq  0x60(%r14), %rsi          /* &panel->tex_ui */
    leaq  0x20(%r14), %rdx          /* &panel->uv */
    movq  %r13, %rcx
    callq *0x88(%r12)               /* fn_set_mvp_tex */

    movq  %rbx, %rdi
    callq *0x90(%r12)               /* fn_set_quad_vb(HAL*) */

    movq  %rbx, %rdi
    movl  $6, %esi
    callq *0x98(%r12)               /* fn_draw_prim(HAL*, 6) */

    leaq  0x9DD0(%rbx), %rdi
    callq *0xA0(%r12)               /* fn_cache_flush(HAL+0x9DD0) */

    lock incl 0xC0(%r12)            /* quads_drawn++ */

.Lnext_panel:
    incl  %r15d
    jmp   .Lpanel_loop

.Ldone:
    vmovdqa  32(%rsp), %ymm0
    vmovdqa  64(%rsp), %ymm1
    vmovdqa  96(%rsp), %ymm2
    vmovdqa 128(%rsp), %ymm3
    vmovdqa 160(%rsp), %ymm4
    vmovdqa 192(%rsp), %ymm5
    leaq  -88(%rbp), %rsp           /* 11 saved GPRs = 88 bytes */
    popq  %r9
    popq  %r8
    popq  %rcx
    popq  %rdx
    popq  %rsi
    popq  %rdi
    popq  %r15
    popq  %r14
    popq  %r13
    popq  %r12
    popq  %rbx
    popq  %rbp
    leaq  g_qnav_hud_sym(%rip), %rax
    jmpq  *0x60(%rax)               /* tail-call fn_endscene_inner(HAL*) */
