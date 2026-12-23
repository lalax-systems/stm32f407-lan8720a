    .syntax unified
    .cpu cortex-m4
    .thumb

    .global Reset_Handler
    .type Reset_Handler, %function
    .thumb_func
Reset_Handler:
    ldr r0, =_sidata
    ldr r1, =_sdata
    ldr r2, =_edata
copy_data:
    cmp r1, r2
    bcs zero_bss_init
    ldr r3, [r0], #4
    str r3, [r1], #4
    b copy_data

zero_bss_init:
    ldr r0, =_sbss
    ldr r1, =_ebss
    movs r2, #0
zero_bss:
    cmp r0, r1
    bcs call_main
    str r2, [r0], #4
    b zero_bss

call_main:
    bl main
hang:
    b hang
    .size Reset_Handler, .-Reset_Handler
