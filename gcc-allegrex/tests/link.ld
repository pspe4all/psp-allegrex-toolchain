ENTRY(_start)
PHDRS { all PT_LOAD; }
SECTIONS
{
  . = 0x08804000;
  .text : { *(.text .text.* .sceStub.text) } :all
  .rodata.sceModuleInfo : { *(.rodata.sceModuleInfo) }
  .lib.stub : { *(.lib.stub) }
  .rodata : { *(.rodata .rodata.* .sdata2*) }
  .eh_frame : { __eh_frame = .; KEEP(*(.eh_frame)) LONG(0) }
  .gcc_except_table : { *(.gcc_except_table*) }
  .ctors : { __ctors = .; KEEP(*(.ctors*)) KEEP(*(.init_array*)) __ctors_end = .; }
  .data : { *(.data .data.*) }
  _gp = ALIGN(16) + 0x7ff0;
  .sdata : { *(.sdata .sdata.* .lit4 .lit8) }
  .sbss : { *(.sbss .sbss.* .scommon) }
  .bss : { *(.bss .bss.* COMMON) }
  _end = .;
  /DISCARD/ : { *(.reginfo .MIPS.abiflags .pdr .comment .note*) }
}
