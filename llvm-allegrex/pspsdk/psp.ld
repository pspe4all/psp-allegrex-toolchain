/* A program of the user: at the fixed address where the PSP loads it, or at 0 for a PRX, that the PSP moves. */
OUTPUT_FORMAT("elf32-littlemips")
OUTPUT_ARCH("mips")
ENTRY(_start)

PHDRS { all PT_LOAD FLAGS(7); }

SECTIONS
{
  __executable_start = 0;
  . = DEFINED(__base) ? __base : 0x08804000;
  .text : { *(.text .text.*) } :all
  .init : { KEEP(*(.init)) }
  .fini : { KEEP(*(.fini)) }
  .sceStub.text : { *(.sceStub.text) *(SORT_BY_NAME(.sceStub.text.*)) }
  .lib.ent.top : { KEEP(*(.lib.ent.top)) }
  .lib.ent : { KEEP(*(.lib.ent)) }
  .lib.ent.btm : { KEEP(*(.lib.ent.btm)) }
  .lib.stub.top : { KEEP(*(.lib.stub.top)) }
  .lib.stub : { KEEP(*(.lib.stub)) }
  .lib.stub.btm : { KEEP(*(.lib.stub.btm)) }
  .rodata.sceModuleInfo : { KEEP(*(.rodata.sceModuleInfo)) }
  .rodata.sceResident : { *(.rodata.sceResident) }
  .rodata.sceNid : { *(.rodata.sceNid) *(SORT_BY_NAME(.rodata.sceNid.*)) }
  .rodata : { *(.rodata .rodata.*) }
  .gcc_except_table : { *(.gcc_except_table .gcc_except_table.*) }
  .eh_frame_hdr : { __eh_frame_hdr_start = .; *(.eh_frame_hdr) __eh_frame_hdr_end = .; }
  .eh_frame : { __eh_frame_start = .; KEEP(*(.eh_frame)) __eh_frame_end = .; }  /* The names are those that libunwind reads. */
  .data : {
    /* Here, and not in sections of their own: psp-prxgen forgets those. */
    __preinit_array_start = .; KEEP(*(.preinit_array)) __preinit_array_end = .;
    __init_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.init_array.*) .init_array)) __init_array_end = .;
    __fini_array_start = .; KEEP(*(SORT_BY_INIT_PRIORITY(.fini_array.*) .fini_array)) __fini_array_end = .;
    *(.data .data.*) *(.sdata .sdata.*)
  }
  _gp = . + 0x7ff0;
  .bss : { __bss_start = .; *(.sbss .sbss.*) *(.bss .bss.*) *(COMMON) . = ALIGN(4); }
  _end = .;
  end = .;
  /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.pdr) *(.comment) *(.note.*) }
}
