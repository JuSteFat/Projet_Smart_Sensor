/**
  ******************************************************************************
  * @file    fsbl.ld
  * @brief   FSBL linker script - the whole image lives in the SECURE
  *          download buffer (AXI SRAM2): 0x34108000 .. 0x34180000 (480 KB)
  *
  *  - LMA == VMA: the BootROM loads the raw binary (objcopy) at the load
  *    address declared in the image header (0x34108000).
  *  - .bss is zeroed inside the .bin by objcopy, so no startup copy/clear
  *    pass is needed (fsbl_startup.s is intentionally minimal).
  *  - The stack grows down from 0x34180000 (first push 0x3417FFFF).
  *  - The image payload is padded to a 32-byte boundary by tools/mk_nor_image.py
  *    (UM3234: FSBL code must be 32-byte aligned, start and end).
  ******************************************************************************
  */

ENTRY(Reset_Handler)

MEMORY
{
  FSBL_RAM (xrw) : ORIGIN = 0x34108000, LENGTH = 0x78000
}

_estack = ORIGIN(FSBL_RAM) + LENGTH(FSBL_RAM);   /* 0x34180000 */

SECTIONS
{
  /* vector table first: 0x34108000 */
  .isr_vector :
  {
    . = ALIGN(4);
    KEEP(*(.isr_vector))
    . = ALIGN(4);
  } > FSBL_RAM

  .text :
  {
    . = ALIGN(4);
    /* Pin Reset_Handler right after the 0x20-byte vector table: the BootROM
       jumps directly to the header entry point (Reset_Handler, thumb bit)
       and the vector table @ 0x34108000 provides the initial MSP (UM3234
       3.2.1 / 5.1). Fixed at 0x34108020 -> entry 0x34108021.
       tools/mk_nor_image.py reads the real address from the ELF. */
    *(.text.Reset_Handler)
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    *(.eh_frame)
    KEEP (*(.init))
    KEEP (*(.fini))
    . = ALIGN(4);
  } > FSBL_RAM

  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } > FSBL_RAM

  .ARM.extab :
  {
    *(.ARM.extab* .gnu.linkonce.armextab.*)
  } > FSBL_RAM

  .ARM.exidx :
  {
    *(.ARM.exidx*)
  } > FSBL_RAM

  .preinit_array :
  {
    KEEP (*(.preinit_array*))
  } > FSBL_RAM

  .init_array :
  {
    . = ALIGN(4);
    KEEP (*(SORT(?*.init_array.*)))
    KEEP (*(.init_array*))
    . = ALIGN(4);
  } > FSBL_RAM

  .fini_array :
  {
    . = ALIGN(4);
    KEEP (*(SORT(?*.fini_array.*)))
    KEEP (*(.fini_array*))
    . = ALIGN(4);
  } > FSBL_RAM

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > FSBL_RAM

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > FSBL_RAM

  /DISCARD/ :
  {
    *(.ARM.attributes)
    *(.comment)
  }
}
