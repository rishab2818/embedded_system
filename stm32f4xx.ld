/* Target architecture specification */
ENTRY(Reset_Handler)

/* Memory layout definition (adjust LENGTH to match your specific chip) */
MEMORY
{
  /* Application active slot: sector 5. Boot/config/update occupy other sectors. */
  FLASH (rx)  : ORIGIN = 0x08020000, LENGTH = 128K
  SRAM  (rwx) : ORIGIN = 0x20000000, LENGTH = 128K
}

/* Stack pointer. */
_estack = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS
{

.isr_vector :
{
  . = ALIGN(4);
  KEEP(*(.isr_vector))
  . = ALIGN(4);
} > FLASH

.text :
{
  . = ALIGN(4);
  *(.text)
  *(.text*)
  *(.glue_7)         /* ARM to Thumb glue code */
  *(.glue_7t)        /* Thumb to ARM glue code */
  *(.eh_frame)

  KEEP (*(.init))
  KEEP (*(.fini))

  . = ALIGN(4);
  _etext = .;        /* End of text section symbol */
} > FLASH


.rodata :
{
  . = ALIGN(4);
  *(.rodata)
  *(.rodata*)
  . = ALIGN(4);
} > FLASH

_sidata = LOADADDR(.data);

.data :
{
  . = ALIGN(4);
  _sdata = .;        /* Start of .data in SRAM */
  *(.data)
  *(.data*)
  . = ALIGN(4);
  _edata = .;        /* End of .data in SRAM */
} > SRAM AT > FLASH

.bss :
{
  . = ALIGN(4);
  _sbss = .;         /* Start of .bss */
  __bss_start__ = _sbss;
  *(.bss)
  *(.bss*)
  *(COMMON)
  . = ALIGN(4);
  _ebss = .;         /* End of .bss */
  __bss_end__ = _ebss;
} > SRAM

.noinit (NOLOAD) :
{
  . = ALIGN(4);
  *(.noinit)
  *(.noinit*)
  . = ALIGN(4);
} > SRAM

._user_heap_stack :
{
  . = ALIGN(8);
  PROVIDE ( end = . );
  PROVIDE ( _end = . );
  . = . + 0x400;     /* Reserve minimum 1KB space */
  . = ALIGN(8);
} > SRAM
}
