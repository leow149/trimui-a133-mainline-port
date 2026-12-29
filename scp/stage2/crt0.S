	.section .text.start, "ax"
	.global _start
_start:
	l.movhi	r0, 0
	l.movhi	r1, 0x1
	l.ori	r1, r1, 0x3f00		# stack below 0x13f00
	l.movhi	r3, 0xc000
	l.mtspr	r0, r0, 0x5001
	l.mtspr	r0, r3, 0x5000		# tick counter: free running
	l.movhi	r3, hi(__bss_start)
	l.ori	r3, r3, lo(__bss_start)
	l.movhi	r4, hi(__bss_end)
	l.ori	r4, r4, lo(__bss_end)
1:	l.sfgeu	r3, r4
	l.bf	2f
	l.nop
	l.sw	0(r3), r0
	l.j	1b
	l.addi	r3, r3, 4
2:	l.jal	main
	l.nop
3:	l.j	3b
	l.nop
