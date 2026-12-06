ENTRY(Reset_Handler)

FLASH_ORIGIN = DEFINED(FLASH_ORIGIN) ? FLASH_ORIGIN : 0x90400000;

MEMORY
{
    FLASH (rx)  : ORIGIN = FLASH_ORIGIN, LENGTH = 128K
    SRAM (rwx)  : ORIGIN = 0x24000000, LENGTH = 256K
}

_flash_origin = ADDR(.header);
_estack = ORIGIN(SRAM) + LENGTH(SRAM) - 8;

SECTIONS
{
    .header :
    {
        . = ALIGN(4);
        LONG(0x00000002)
        LONG(_flash_size)
        LONG(0xDEC00DF0)
        BYTE(0x32); BYTE(0x36); BYTE(0x2E); BYTE(0x33);
        BYTE(0x2E); BYTE(0x30); BYTE(0x00); BYTE(0x00);
        BYTE(0x63); BYTE(0x75); BYTE(0x73); BYTE(0x74);
        BYTE(0x6F); BYTE(0x6D); BYTE(0x00); BYTE(0x00);
        LONG(0xDEC00DF0)
    } > FLASH

    .entry_vector :
    {
        . = ALIGN(4);
        KEEP(*(.entry_vector))
    } > FLASH

    .isr_vector : ALIGN(512)
    {
        KEEP(*(.isr_vector))
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        *(.glue_7)
        *(.glue_7t)
        . = ALIGN(4);
    } > FLASH

    .init_array :
    {
        . = ALIGN(4);
        __init_array_start = .;
        KEEP(*(SORT(.init_array.*)))
        KEEP(*(.init_array*))
        __init_array_end = .;
        . = ALIGN(4);
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > SRAM AT > FLASH

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
    } > SRAM

    _flash_size = LOADADDR(.data) + SIZEOF(.data) - ORIGIN(FLASH);

    /DISCARD/ :
    {
        *(.ARM.exidx*)
        *(.ARM.extab*)
        *(.comment)
        *(.note*)
    }
}