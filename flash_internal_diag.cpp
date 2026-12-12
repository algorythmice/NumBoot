/* SPDX-License-Identifier: MIT
 * Diagnostic read-only of internal STM32H7 flash on NumWorks N0120.
 * Does not touch FLASH_KEYR, FLASH_OPTKEYR, option bytes, or erase/program.
 */
#include <stdint.h>
#include "flash_internal_diag.hpp"
#include "display.hpp"

namespace {
constexpr uintptr_t kFlashBase = 0x52002000u;
volatile const uint32_t* const kFlashCr = reinterpret_cast<volatile const uint32_t*>(kFlashBase + 0x0Cu);
volatile const uint32_t* const kFlashSr = reinterpret_cast<volatile const uint32_t*>(kFlashBase + 0x10u);
volatile const uint32_t* const kOptSr = reinterpret_cast<volatile const uint32_t*>(kFlashBase + 0x1Cu);
volatile const uint32_t* const kWpsnCur = reinterpret_cast<volatile const uint32_t*>(kFlashBase + 0x38u);
volatile const uint32_t* const kBootCur = reinterpret_cast<volatile const uint32_t*>(kFlashBase + 0x40u);
static void format_hex(char buf[11], uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";
    buf[0] = '0'; buf[1] = 'x';
    for (unsigned i = 0; i < 8; ++i) buf[i + 2] = digits[(value >> (28u - 4u * i)) & 15u];
    buf[10] = 0;
}
static void draw_reg(Display& display, unsigned y, const char* label, uint32_t value) {
    char buf[11];
    format_hex(buf, value);
    display.drawString(10, (int)y, label, 0xFFFFu, 0x0000u);
    display.drawString(140, (int)y, buf, 0xFFE0u, 0x0000u);
}
}

extern "C" void numboot_show_flash_diagnostics(Display* display) {
    if (!display) return;
    display->fillRect(0, 0, 320, 240, 0x0000u);
    display->drawString(10, 10, "FLASH interne - lecture", 0xFFFFu, 0x0000u);
    display->drawString(10, 31, "Diagnostic SANS ecriture", 0x07E0u, 0x0000u);
    draw_reg(*display, 60, "FLASH_CR", *kFlashCr);
    draw_reg(*display, 82, "FLASH_SR", *kFlashSr);
    draw_reg(*display, 104, "OPTSR_CUR", *kOptSr);
    draw_reg(*display, 126, "WPSN_CUR", *kWpsnCur);
    draw_reg(*display, 148, "BOOT_CUR", *kBootCur);
    display->drawString(10, 182, "Retour: touche BACK", 0xFFFFu, 0x0000u);
    display->drawString(10, 204, "Aucune modif du bootloader", 0xFFFFu, 0x0000u);
}
