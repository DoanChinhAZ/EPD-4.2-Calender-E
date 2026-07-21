/* nRF51822 QFAC: 256 KiB Flash, 32 KiB RAM.
 * S130 2.0.1 application origin follows Nordic SDK 12.3 PCA10028 example.
 * 0x30000..0x3FFFF is deliberately left outside the application image.
 * It remains available for the future target-aware DFU staging/bootloader layout.
 */
SEARCH_DIR(.)
GROUP(-lgcc -lc -lnosys)

MEMORY
{
  FLASH (rx) : ORIGIN = 0x0001B000, LENGTH = 0x00015000
  RAM (rwx)  : ORIGIN = 0x20001FE8, LENGTH = 0x00006018
}

SECTIONS
{
  .app_keep :
  {
    KEEP(*(.app_keep))
  } > FLASH
} INSERT AFTER .text;

INCLUDE "nrf5x_common.ld"
