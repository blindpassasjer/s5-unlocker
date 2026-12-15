.section __S5U,__text,regular,pure_instructions
.thumb
.align 2
.globl _s5u_stage
_s5u_stage:
    .space 0x20, 0x00
    /* Run directly on the caller's full RTOS UI task stack (Panasonic's CFS
     * FW29_SD_OPEN/SD_READ calls need >3 KiB of stack + IRQ headroom, so
     * pivoting to the 2.5 KiB scratch tail at 0x07F07000 overflows into
     * 0x07F060D0..0x07F06600). Still plant & verify the S5ST canary @ 0x07F06600. */
    push {r4, r5, r6, lr}
    ldr r4, 1f
    ldr r5, 2f
    str r5, [r4, #0]
    bl _s5u_entry
    ldr r3, [r4, #0]
    cmp r3, r5
    beq 3f
    movs r0, #1
3:
    pop {r4, r5, r6, pc}
.align 2
1:  .word 0x07F06600
2:  .word 0x53355354
