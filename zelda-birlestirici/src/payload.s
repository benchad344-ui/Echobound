@ Menü + kayıt katmanı. 0x086E0000 adresine yerleşir.
    .syntax unified
    .cpu arm7tdmi
    .section .head,"ax"
    .arm
    .global _start
_start:
    b start
    .word alttp_read, alttp_write, tmc_read, tmc_write   @ birlestir.py bu tabloyu okur
start:
    mov r0, #0x04000000
    str r0, [r0, #0x208]        @ IME = 0 (bit 0 temiz)
    mov r0, #0x12
    msr cpsr_c, r0
    ldr sp, =0x03007FA0
    mov r0, #0x1f
    msr cpsr_c, r0
    ldr sp, =0x03007F00
    ldr r0, =menu
    mov lr, pc
    bx r0
    mov r4, r0
    @ Soğuk açılışa eş durum: RAM, VRAM ve yazmaçları sıfırla
    mov r0, #0xff
    swi 0x010000
    mov r0, #0x04000000
    add r0, r0, #0x200
    mov r1, #0
    strh r1, [r0, #4]           @ WAITCNT
    bx r4
    .pool

    .section .rodata
    .global gfx_pal, gfx_menu
    .balign 4
gfx_pal:  .incbin "menu.pal"
gfx_menu: .incbin "menu.img"
