/* mcount.S: for -pg. That of pspsdk loses some arguments: the EABI has eight integers and eight floats in registers.
 *
 * Copyright (c) 2026, the authors of pspe4all.
 *
 * Redistribution and use in source and binary forms, with or without modification, are permitted provided that the
 * following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this list of conditions and the following
 *    disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following
 *    disclaimer in the documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
 * INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

	.set noreorder
	.set noat
	.text
	.globl _mcount
	.ent _mcount
# GCC puts the address of the caller of the function in $1, and takes 8 bytes of the stack.
_mcount:
	addiu $sp, $sp, -88
	sw $31, 0($sp)
	sw $1, 4($sp)
	sw $2, 8($sp)
	sw $3, 12($sp)
	sw $4, 16($sp)
	sw $5, 20($sp)
	sw $6, 24($sp)
	sw $7, 28($sp)
	sw $8, 32($sp)
	sw $9, 36($sp)
	sw $10, 40($sp)
	sw $11, 44($sp)
	swc1 $f12, 48($sp)
	swc1 $f13, 52($sp)
	swc1 $f14, 56($sp)
	swc1 $f15, 60($sp)
	swc1 $f16, 64($sp)
	swc1 $f17, 68($sp)
	swc1 $f18, 72($sp)
	swc1 $f19, 76($sp)
	move $5, $31		# before jal, which changes $31
	jal __mcount
	move $4, $1
	lw $31, 0($sp)
	lw $1, 4($sp)
	lw $2, 8($sp)
	lw $3, 12($sp)
	lw $4, 16($sp)
	lw $5, 20($sp)
	lw $6, 24($sp)
	lw $7, 28($sp)
	lw $8, 32($sp)
	lw $9, 36($sp)
	lw $10, 40($sp)
	lw $11, 44($sp)
	lwc1 $f12, 48($sp)
	lwc1 $f13, 52($sp)
	lwc1 $f14, 56($sp)
	lwc1 $f15, 60($sp)
	lwc1 $f16, 64($sp)
	lwc1 $f17, 68($sp)
	lwc1 $f18, 72($sp)
	lwc1 $f19, 76($sp)
	addiu $sp, $sp, 96
	jr $31
	move $31, $1
	.end _mcount
