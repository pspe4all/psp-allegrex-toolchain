// The start of a test program, and the system calls it needs. The names of the sections are those of any PSP program.
        .set    noreorder

        .section .rodata.sceModuleInfo, "a", @progbits
        .align  4
module_info:
        .hword  0, 0x0101
        .asciz  "llvm-allegrex-test"
        .space  28 - 19
        .word   _gp
        .word   __lib_ent_top, __lib_ent_bottom
        .word   __lib_stub_top, __lib_stub_bottom

        .section .rodata.sceResident, "a", @progbits
        .align  2
io_name:        .asciz "IoFileMgrForUser"
        .align  2
loadexec_name:  .asciz "LoadExecForUser"

        .section .rodata.sceNid, "a", @progbits
        .align  2
io_nids:        .word 0x54F5FB11        // sceIoDevctl
loadexec_nids:  .word 0x05572A5F        // sceKernelExitGame

        .section .sceStub.text, "ax", @progbits
        .align  2
        .globl  sceIoDevctl, sceKernelExitGame
sceIoDevctl:
        jr      $ra
        nop
sceKernelExitGame:
        jr      $ra
        nop

        .section .lib.stub, "a", @progbits
        .align  2
        .word   io_name, 0x40010000, 0x00010005, io_nids, sceIoDevctl
        .word   loadexec_name, 0x40010000, 0x00010005, loadexec_nids, sceKernelExitGame

        .text
        .align  2
        .globl  _start
        .ent    _start
_start:
        lui     $gp, %hi(_gp)
        addiu   $gp, $gp, %lo(_gp)
        jal     start
        nop
        .end    _start

// setjmp and longjmp, for the registers of the processor and of the FPU: they do not know those of the VFPU.
        .globl  jump_set, jump_to
        .ent    jump_set
jump_set:
        sw      $s0, 0($a0)
        sw      $s1, 4($a0)
        sw      $s2, 8($a0)
        sw      $s3, 12($a0)
        sw      $s4, 16($a0)
        sw      $s5, 20($a0)
        sw      $s6, 24($a0)
        sw      $s7, 28($a0)
        sw      $fp, 32($a0)
        sw      $sp, 36($a0)
        sw      $ra, 40($a0)
        .irp    n, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
        swc1    $f\n, 44 + (\n - 20) * 4($a0)
        .endr
        jr      $ra
        move    $v0, $zero
        .end    jump_set

        .ent    jump_to
jump_to:
        lw      $s0, 0($a0)
        lw      $s1, 4($a0)
        lw      $s2, 8($a0)
        lw      $s3, 12($a0)
        lw      $s4, 16($a0)
        lw      $s5, 20($a0)
        lw      $s6, 24($a0)
        lw      $s7, 28($a0)
        lw      $fp, 32($a0)
        lw      $sp, 36($a0)
        lw      $ra, 40($a0)
        .irp    n, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31
        lwc1    $f\n, 44 + (\n - 20) * 4($a0)
        .endr
        jr      $ra
        move    $v0, $a1
        .end    jump_to
