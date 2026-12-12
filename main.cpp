#include "display.hpp"
#include "keyboard_n0120.hpp"
#include "flash_internal_diag.hpp"

extern "C" bool numworks_run_ab_selector(Display* display, uint32_t timeout_ms);

extern "C" int main() {
    Display display;
    display.init();
    display.clear(Color::Background);

    // Non-destructive STM32 flash diagnostic on a held BACK key.
    // Avoids any erase/program or option-byte updates.
    nw_board_keyboard_init();
    if (nw_board_scan_keys() & KEY_BACK) {
        numboot_show_flash_diagnostics(&display);
        while (nw_board_scan_keys() & KEY_BACK) { __asm__ volatile("nop"); }
        while (!(nw_board_scan_keys() & KEY_BACK)) { __asm__ volatile("nop"); }
        while (nw_board_scan_keys() & KEY_BACK) { __asm__ volatile("nop"); }
        display.clear(Color::Background);
    }

    numworks_run_ab_selector(&display, 0);
    while (true) { __asm__ volatile("wfi"); }
    return 0;
}
