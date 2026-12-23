    .syntax unified
    .cpu arm7tdmi
    .section .head,"ax"
    .word draw_hook, pofi_action, pofi_ezlo      @ birlestir.py bu tabloyu okur
    .thumb
    .thumb_func
    .global draw_hook
draw_hook:
    ldr r3, =gPlayerEntity
    cmp r0, r3
    beq 2f
    ldrb r3, [r0, #9]
    cmp r3, #0x15                                @ PLAYER_ITEM_FIRE_ROD_PROJECTILE
    bne 1f
    push {r0, lr}
    bl pofi_fire
    pop {r0, r3}
    mov lr, r3
    b 1f
2:
    push {lr}
    bl pofi_draw
    pop {r3}
    mov lr, r3
1:  push {r4, r5, lr}                            @ DrawEntity'nin ilk dört komutu
    adds r4, r0, #0
    ldrb r1, [r0, #0x18]
    movs r2, #3
    ldr r3, =DrawEntity + 8
    bx r3
    .pool
    .section .rodata
    .balign 4
    .global pofi_img
pofi_img: .incbin "pofi.img"
