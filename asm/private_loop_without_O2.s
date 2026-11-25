.L9:
	movl	$0, -108(%rbp)
	jmp	.L7
.L8:
	movl	-108(%rbp), %eax
	movslq	%eax, %rdx
	movq	-88(%rbp), %rax
	addq	%rdx, %rax
	movzbl	(%rax), %eax
	movzbl	%al, %eax
	xorq	%rax, -96(%rbp)
	movq	-96(%rbp), %rax
	movabsq	$1099511628211, %rdx
	imulq	%rdx, %rax
	movq	%rax, -96(%rbp)
	addl	$1, -108(%rbp)
.L7:
	cmpl	$63, -108(%rbp)
	jle	.L8
	addl	$1, -112(%rbp)
.L6:
	movl	-112(%rbp), %eax
	cmpl	-140(%rbp), %eax
	jl	.L9
	movq	-96(%rbp), %rax
	movq	-8(%rbp), %rdx
	subq	%fs:40, %rdx
	je	.L11
	call	__stack_chk_fail@PLT
