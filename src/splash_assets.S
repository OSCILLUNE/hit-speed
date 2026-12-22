.section .rodata.splash,"a",@progbits
.balign 4
.globl splash_pixels
splash_pixels:
.incbin "splash.rgb555"
