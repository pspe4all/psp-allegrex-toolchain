/* A program at a fixed address, where the PSP loads those of the user. */
OUTPUT_FORMAT("elf32-littlemips")
OUTPUT_ARCH("mips")
ENTRY(_start)

PHDRS { all PT_LOAD FLAGS(7); }

SECTIONS
{
  . = 0x08804000;
  .text : { *(.text .text.*) } :all
  .sceStub.text : { *(.sceStub.text) }
  .lib.ent : { __lib_ent_top = .; KEEP(*(.lib.ent)) __lib_ent_bottom = .; }
  .lib.stub : { __lib_stub_top = .; KEEP(*(.lib.stub)) __lib_stub_bottom = .; }
  .rodata.sceModuleInfo : { KEEP(*(.rodata.sceModuleInfo)) }
  .rodata.sceResident : { *(.rodata.sceResident) }
  .rodata.sceNid : { *(.rodata.sceNid) }
  .rodata : { *(.rodata .rodata.*) }
  .init_array : { __init_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) .init_array)) __init_array_end = .; }
  .data : { *(.data .data.*) *(.sdata .sdata.*) }
  _gp = . + 0x7ff0;
  .bss : { *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON) }
  /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.pdr) *(.comment) *(.note.*) *(.eh_frame) }
}
