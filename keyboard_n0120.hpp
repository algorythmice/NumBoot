#pragma once

#include <stdint.h>

enum NwKeyMask : uint32_t {
    KEY_NONE  = 0,
    KEY_LEFT  = (1u << 0),
    KEY_RIGHT = (1u << 1),
    KEY_OK    = (1u << 2),
    KEY_BACK  = (1u << 3),
};

extern "C" void nw_board_keyboard_init(void);
extern "C" uint32_t nw_board_scan_keys(void);