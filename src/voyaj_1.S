    .syntax unified
    .cpu cortex-m4
    .fpu fpv4-sp-d16
    .thumb

    .global asm_rand
    .global asm_to_upper

    .section .data
    .align 4
seed:
    .word 123456789

    .section .text

// int asm_rand(int max);
asm_rand:
    push    {r1-r3, lr}

    // r0 = max
    ldr     r1, =seed      // r1 -> &seed
    ldr     r2, [r1]       // r2 = seed

    // r2 = r2 * 1103515245 + 12345
    ldr     r3, =1103515245
    mul     r2, r2, r3

    ldr     r3, =12345
    add     r2, r2, r3

    str     r2, [r1]

    // if (max <= 0) return 0;
    cmp     r0, #0
    ble     rand_zero

    // r0 = new_seed % max
    mov     r1, r0         // r1 = max
    udiv    r3, r2, r1     // r3 = new_seed / max
    mls     r0, r3, r1, r2 // r0 = new_seed - (r3 * max)
    b       rand_done

rand_zero:
    mov     r0, #0

rand_done:
    pop     {r1-r3, pc}

// char asm_to_upper(char c);
asm_to_upper:
    cmp     r0, #'a'
    blt     not_lower
    cmp     r0, #'z'
    bgt     not_lower
    sub     r0, r0, #32
not_lower:
    bx      lr

forever:
	nop
	b     forever

