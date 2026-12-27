	.set noreorder
	.section .rodata.sceModuleInfo,"a"
	.align 4
	.half 0, 0x0101
	.asciz "vfpu-test"
	.space 18
	.word _gp, 0, 0, __stub_top, __stub_end

	.section .lib.stub,"a"
__stub_top:
	.word 1f
	.half 0, 0x4001
	.byte 5, 0
	.half 1
	.word nid_io, stub_io
	.word 2f
	.half 0, 0x4001
	.byte 5, 0
	.half 1
	.word nid_ex, stub_ex
__stub_end:
	.section .rodata.sceResident,"a"
	.align 2
1:	.asciz "IoFileMgrForUser"
	.align 2
2:	.asciz "LoadExecForUser"
	.section .rodata.sceNid,"a"
nid_io:	.word 0x54F5FB11
nid_ex:	.word 0x05572A5F
	.section .sceStub.text,"ax"
	.globl sceIoDevctl, sceKernelExitGame
stub_io:
sceIoDevctl:
	jr $ra
	nop
stub_ex:
sceKernelExitGame:
	jr $ra
	nop

	.text
	.globl _start
	.ent _start
_start:
	lui $gp, %hi(_gp)
	addiu $gp, $gp, %lo(_gp)
	li $2, -16
	and $sp, $sp, $2
	jal __run
	addiu $sp, $sp, -16
	jal sceKernelExitGame
	nop
1:	b 1b
	nop
	.end _start
