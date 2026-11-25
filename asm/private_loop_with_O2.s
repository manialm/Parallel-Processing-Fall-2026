.L2:
	addq	%r11, %rcx
	addq	$8, %rsi
	movq	%rcx, %rdx
	shrq	$30, %rdx
	xorq	%rcx, %rdx
	imulq	%r10, %rdx
	movq	%rdx, %rax
	shrq	$27, %rax
	xorq	%rdx, %rax
	imulq	%r9, %rax
	movq	%rax, %rdx
	shrq	$31, %rdx
	xorq	%rdx, %rax
	movq	%rax, -8(%rsi)
	cmpq	%rcx, %rdi
	jne	.L2
	movabsq	$1469598103934665603, %rax
	testl	%r8d, %r8d
	jle	.L1
	xorl	%r9d, %r9d
	leaq	64(%rsp), %rdi
	movabsq	$1469598103934665603, %rax
	movabsq	$1099511628211, %rsi
	.p2align 4
	.p2align 3
