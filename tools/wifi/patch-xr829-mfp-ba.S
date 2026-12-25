@ XR829 fw 52.73: block ack negotiation on protected (MFP) links. Thumb, ARMv5TE, runs at 0x1fdf0.
	.syntax unified
	.arch armv5te
	.thumb
	.text
	.equ rx_action, 0x5730+1
	.equ rx_forward, 0x7652+1
	.equ tx_submit, 0x3bd0+1
	.global cat_check, rx_shim, fwd_shim, tx_shim

@ replaces "ldrb r1,[r0,#0x18]; cmp r1,#3" (r0 = frame). Keeps r0, r2; result in the flags.
	.thumb_func
cat_check:
	ldrb	r1, [r0, #1]
	lsls	r1, r1, #25		@ FC protected bit -> N
	bmi	1f
	ldrb	r1, [r0, #0x18]
	cmp	r1, #3
	bx	lr
1:	movs	r1, #0x20
	ldrb	r1, [r0, r1]
	cmp	r1, #3
	bx	lr

@ replaces bl rx_action(frame, len, x, if): hand over a copy without the CCMP header
	.thumb_func
rx_shim:
	push	{r4-r7, lr}
	sub	sp, #44
	ldrb	r4, [r0, #1]
	lsls	r4, r4, #25
	bpl	2f
	mov	r6, sp
	movs	r5, #0
1:	ldrh	r4, [r0, r5]		@ 24 bytes of header
	strh	r4, [r6, r5]
	adds	r5, #2
	cmp	r5, #24
	bne	1b
	movs	r7, r0
	adds	r7, #8
1:	ldrh	r4, [r7, r5]		@ 12 bytes of body, from 8 bytes further on
	strh	r4, [r6, r5]
	adds	r5, #2
	cmp	r5, #36
	bne	1b
	movs	r0, r6
	subs	r1, #8
	cmp	r1, #36
	bls	2f
	movs	r1, #36
2:	ldr	r4, =rx_action
	blx	r4
	add	sp, #44
	pop	{r4-r7, pc}

@ replaces bl rx_forward(desc): it reads the body through desc->0x20 and desc->0x1c only
	.thumb_func
fwd_shim:
	push	{r4-r7, lr}
	movs	r4, r0
	ldr	r5, [r4, #0x20]
	ldr	r6, [r4, #0x1c]
	ldrb	r1, [r5, #1]
	lsls	r1, r1, #25
	bpl	1f
	movs	r1, r5
	adds	r1, #8
	str	r1, [r4, #0x20]
	movs	r1, #0x21
	str	r1, [r4, #0x1c]
1:	ldr	r1, =rx_forward
	blx	r1
	str	r5, [r4, #0x20]
	str	r6, [r4, #0x1c]
	pop	{r4-r7, pc}

@ replaces bl tx_submit(desc) for ADDBA request/response and DELBA
	.thumb_func
tx_shim:
	push	{r4-r7, lr}
	movs	r4, r0
	movs	r1, #0xc9
	ldrb	r1, [r4, r1]		@ interface
	movs	r2, #0x3d
	lsls	r2, r2, #4
	muls	r1, r2
	ldr	r2, =0x40047c8+0x150	@ protected management policy
	ldr	r1, [r2, r1]
	lsls	r1, r1, #31
	beq	2f
	ldr	r5, [r4, #0x1c]
	movs	r6, #22
	adds	r7, r5, #0
	adds	r7, #8
	movs	r3, #34
1:	ldrh	r1, [r5, r3]		@ body 24..35 -> 32..43, from the end
	strh	r1, [r7, r3]
	subs	r3, #2
	cmp	r3, r6
	bne	1b
	movs	r1, #0
	strh	r1, [r5, #22]		@ fragment number is part of the CCMP AAD
	str	r1, [r5, #24]
	str	r1, [r5, #28]
	ldrb	r1, [r5, #1]
	movs	r2, #0x40
	orrs	r1, r2
	strb	r1, [r5, #1]
	movs	r2, #0x5c
	ldrh	r1, [r4, r2]
	adds	r1, #16			@ CCMP header and MIC
	strh	r1, [r4, r2]
2:	movs	r0, r4
	ldr	r1, =tx_submit
	blx	r1
	pop	{r4-r7, pc}

@ replaces bl queue_add(desc, queue, 2) in tx_submit: firmware generated frames bypass the crypto
@ engine there; send protected ones through it, its completion handler queues the frame.
	.equ queue_add, 0xe804+1
	.equ crypto_submit, 0xecf0+1
	.global queue_shim
	.thumb_func
queue_shim:
	push	{r4, lr}
	ldr	r3, [r0, #0x1c]
	ldrb	r3, [r3, #1]
	lsls	r3, r3, #25
	bmi	1f
	ldr	r3, =queue_add
	blx	r3
	pop	{r4, pc}
1:	movs	r1, #0
	movs	r3, #0xa8
	str	r1, [r0, r3]
	movs	r3, #0xe4
	str	r1, [r0, r3]
	adds	r3, #0x58
	str	r1, [r0, r3]		@ 0x13c
	ldr	r3, =crypto_submit
	blx	r3
	pop	{r4, pc}
	.pool
	.align	2
	.ascii	"XRMFPBA1"		@ tells the driver that this firmware is patched
