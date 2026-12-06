extern "C" {
#include "ab_screen.h"
#include "ab_selector.h"
#include "ab_ui.h"
}
#include "display.hpp"

#ifndef SLOT_A_BASE
#define SLOT_A_BASE 0x90000000u
#endif
#ifndef SLOT_B_BASE
#define SLOT_B_BASE 0x90400000u
#endif

static constexpr uint32_t SLOT_MAGIC     = 0xDEC00DF0u;
static constexpr uint32_t VTABLE_OFF     = 0x20u;
static constexpr uintptr_t RESERVED_SPAN = 0x20000u; // 128 Ko

extern "C" uint8_t _flash_origin[];

static volatile uint32_t* const SCB_VTOR  = reinterpret_cast<volatile uint32_t*>(0xE000ED08u);
static volatile uint32_t* const SCB_AIRCR = reinterpret_cast<volatile uint32_t*>(0xE000ED0Cu);
static volatile uint32_t* const SYST_CSR  = reinterpret_cast<volatile uint32_t*>(0xE000E010u);
static volatile uint32_t* const SYST_CVR  = reinterpret_cast<volatile uint32_t*>(0xE000E018u);
static volatile uint32_t* const SYST_RVR  = reinterpret_cast<volatile uint32_t*>(0xE000E014u);
static volatile uint32_t* const NVIC_ICER = reinterpret_cast<volatile uint32_t*>(0xE000E180u);
static volatile uint32_t* const NVIC_ICPR = reinterpret_cast<volatile uint32_t*>(0xE000E280u);

enum NwKeyMask : uint32_t {
    KEY_NONE  = 0,
    KEY_LEFT  = (1u << 0),
    KEY_RIGHT = (1u << 1),
    KEY_OK    = (1u << 2),
    KEY_BACK  = (1u << 3),
};

extern "C" void nw_board_keyboard_init(void);
extern "C" uint32_t nw_board_scan_keys(void);

struct NwContext {
    Display* display;
    ab_screen screen;
    uint32_t last_raw_keys;
};

static inline uintptr_t slot_address(ab_slot slot) {
    return (slot == AB_A) ? static_cast<uintptr_t>(SLOT_A_BASE)
                          : static_cast<uintptr_t>(SLOT_B_BASE);
}

static void nw_lcd_rect(void* ctx, int x, int y, int w, int h, uint16_t rgb565) {
    static_cast<Display*>(ctx)->fillRect(x, y, w, h, rgb565);
}

static void nw_lcd_text(void* ctx, int x, int y, const char* str, uint16_t fg, uint16_t bg) {
    static_cast<Display*>(ctx)->drawString(x, y, str, fg, bg);
}

static void fmt_hex32(char out[11], uint32_t v) {
    static const char hx[] = "0123456789ABCDEF";
    out[0] = '0'; out[1] = 'x';
    for (int i = 0; i < 8; ++i) {
        out[2 + i] = hx[(v >> ((7 - i) * 4)) & 0xFu];
    }
    out[10] = '\0';
}

static void draw_slot_diag(NwContext* nw, ab_slot slot) {
    if (!nw || !nw->display) return;
    const uintptr_t base = slot_address(slot);
    const uint32_t m1 = *reinterpret_cast<const volatile uint32_t*>(base + 0x08u);
    const uint32_t m2 = *reinterpret_cast<const volatile uint32_t*>(base + 0x1Cu);
    const uint32_t sp = *reinterpret_cast<const volatile uint32_t*>(base + VTABLE_OFF);
    const uint32_t rs = *reinterpret_cast<const volatile uint32_t*>(base + VTABLE_OFF + 4u);

    char s_m1[11], s_m2[11], s_rs[11];
    fmt_hex32(s_m1, m1);
    fmt_hex32(s_m2, m2);
    fmt_hex32(s_rs, rs);

    nw->display->fillRect(0, 194, 320, 20, 0x10c4u);
    nw->display->drawString(8, 196, s_m1, (m1 == SLOT_MAGIC) ? 0x5f75u : 0xfd2bu, 0x10c4u);
    nw->display->drawString(104, 196, s_m2, (m2 == SLOT_MAGIC) ? 0x5f75u : 0xfd2bu, 0x10c4u);
    nw->display->drawString(204, 196, s_rs, 0xbcdfu, 0x10c4u);
}

static void nw_draw(void* ctx, const ab_selector* state, ab_result result) {
    auto* nw = static_cast<NwContext*>(ctx);
    ab_draw_320x240(&nw->screen, state, result);
    if (nw && state) {
        draw_slot_diag(nw, state->selected);
    }
}

static void delay_1ms() {
    *SYST_RVR = 480000u - 1u;
    *SYST_CVR = 0u;
    *SYST_CSR = 0x05u;
    while ((*SYST_CSR & (1u << 16)) == 0u) {
        __asm__ volatile("nop");
    }
    *SYST_CSR = 0u;
}

static ab_event nw_wait_event(void* ctx, uint32_t timeout_ms) {
    auto* nw = static_cast<NwContext*>(ctx);
    uint32_t elapsed = 0;

    while (true) {
        uint32_t raw = nw_board_scan_keys();
        uint32_t rising = raw & ~nw->last_raw_keys;

        if (rising != KEY_NONE) {
            for (int i = 0; i < 20; ++i) delay_1ms();
            uint32_t confirmed = nw_board_scan_keys() & rising;
            nw->last_raw_keys = raw;

            if (confirmed & KEY_LEFT)  return AB_LEFT;
            if (confirmed & KEY_RIGHT) return AB_RIGHT;
            if (confirmed & KEY_OK)    return AB_OK;
            if (confirmed & KEY_BACK)  return AB_BACK;
        } else {
            nw->last_raw_keys = raw;
        }

        if (timeout_ms > 0 && elapsed >= timeout_ms) {
            return AB_TIMEOUT;
        }
        delay_1ms();
        ++elapsed;
    }
}

static ab_status nw_inspect(void* ctx, ab_slot slot) {
    (void)ctx;
    const uintptr_t base = slot_address(slot);
    const uintptr_t self = reinterpret_cast<uintptr_t>(_flash_origin);

    const bool overlaps = !(self + RESERVED_SPAN <= base || base + RESERVED_SPAN <= self);
    if (overlaps) {
        return AB_REJECTED;
    }

    const uint32_t magic1 = *reinterpret_cast<const volatile uint32_t*>(base + 0x08u);
    const uint32_t magic2 = *reinterpret_cast<const volatile uint32_t*>(base + 0x1Cu);
    if (magic1 != SLOT_MAGIC || magic2 != SLOT_MAGIC) {
        return AB_REJECTED;
    }

    const uint32_t msp   = *reinterpret_cast<const volatile uint32_t*>(base + VTABLE_OFF);
    const uint32_t reset = *reinterpret_cast<const volatile uint32_t*>(base + VTABLE_OFF + 4u);

    const bool valid_msp = ((msp >= 0x24000000u && msp <= 0x24080000u) ||
                            (msp >= 0x20000000u && msp <= 0x20020000u));
    const bool valid_reset = ((reset & 1u) != 0u) && (reset >= 0x90000000u && reset < 0x90800000u);

    return (valid_msp && valid_reset) ? AB_VERIFIED : AB_REJECTED;
}

__attribute__((naked)) static void cortex_m7_disable_caches(void) {
    __asm__ volatile(
        "push {r4-r7}\n"

        "ldr r0, =0xE000ED14\n"
        "ldr r1, [r0]\n"
        "tst r1, #(1 << 16)\n"
        "beq 3f\n"

        "bic r1, r1, #(1 << 16)\n"
        "str r1, [r0]\n"
        "dsb sy\n"
        "isb sy\n"

        "ldr r0, =0xE000ED84\n"
        "movs r1, #0\n"
        "str r1, [r0]\n"
        "dsb sy\n"

        "ldr r0, =0xE000ED80\n"
        "ldr r0, [r0]\n"
        "ubfx r1, r0, #13, #15\n"
        "ubfx r2, r0, #3, #10\n"
        "and r3, r0, #7\n"
        "adds r3, r3, #4\n"
        "clz r4, r2\n"
        "ldr r5, =0xE000EF74\n"

        "1:\n"
        "mov r6, r1\n"
        "2:\n"
        "lsl r7, r2, r4\n"
        "lsl r0, r6, r3\n"
        "orrs r7, r7, r0\n"
        "str r7, [r5]\n"
        "subs r6, r6, #1\n"
        "bge 2b\n"
        "subs r2, r2, #1\n"
        "bge 1b\n"
        "dsb sy\n"
        "isb sy\n"

        "3:\n"
        "ldr r0, =0xE000ED14\n"
        "ldr r1, [r0]\n"
        "bic r1, r1, #(1 << 17)\n"
        "str r1, [r0]\n"
        "dsb sy\n"
        "isb sy\n"

        "ldr r0, =0xE000EF50\n"
        "movs r1, #0\n"
        "str r1, [r0]\n"
        "dsb sy\n"
        "isb sy\n"

        "pop {r4-r7}\n"
        "bx lr\n"
    );
}


static void draw_hex_line(int y, const char* label, uint32_t val) {
    Display d;
    char buf[11];
    fmt_hex32(buf, val);
    d.drawString(12, y, label, 0xFFFFu, 0x8000u);
    d.drawString(110, y, buf, 0xFFE0u, 0x8000u);
}

extern "C" void nw_fault_report(uint32_t* stack_frame, uint32_t exc_lr) {
    Display d;
    d.fillRect(0, 0, 320, 240, 0x8000u);
    d.drawString(12, 12, "TARGET CPU FAULT", 0xFFFFu, 0x8000u);
    draw_hex_line(36,  "PC:",     stack_frame[6]);
    draw_hex_line(56,  "LR:",     stack_frame[5]);
    draw_hex_line(76,  "PSR:",    stack_frame[7]);
    draw_hex_line(96,  "EXC_LR:", exc_lr);
    draw_hex_line(116, "CFSR:",   *reinterpret_cast<volatile uint32_t*>(0xE000ED28u));
    draw_hex_line(136, "HFSR:",   *reinterpret_cast<volatile uint32_t*>(0xE000ED2Cu));
    draw_hex_line(156, "MMFAR:",  *reinterpret_cast<volatile uint32_t*>(0xE000ED34u));
    draw_hex_line(176, "BFAR:",   *reinterpret_cast<volatile uint32_t*>(0xE000ED38u));
    while (true) { __asm__ volatile("nop"); }
}

__attribute__((naked)) static void nw_fault_trampoline(void) {
    __asm__ volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r0, msp\n"
        "mrsne r0, psp\n"
        "mov r1, lr\n"
        "b nw_fault_report\n"
    );
}

static void nw_verified_boot(void* ctx, ab_slot slot) {
    if (nw_inspect(ctx, slot) != AB_VERIFIED) {
        return;
    }

    const uintptr_t entry_addr = slot_address(slot) + VTABLE_OFF;
    const uint32_t new_msp     = *reinterpret_cast<const volatile uint32_t*>(entry_addr);
    const uint32_t reset_entry = *reinterpret_cast<const volatile uint32_t*>(entry_addr + 4u);

    __asm__ volatile("cpsid i" ::: "memory");

    *SYST_CSR = 0u;
    *SYST_CVR = 0u;

    for (int i = 0; i < 8; ++i) {
        NVIC_ICER[i] = 0xFFFFFFFFu;
        NVIC_ICPR[i] = 0xFFFFFFFFu;
    }

    *reinterpret_cast<volatile uint32_t*>(0xE000ED88u) |= (0xFu << 20);
    __asm__ volatile("dsb sy\nisb sy" ::: "memory");

    const volatile uint32_t* src_vec = reinterpret_cast<const volatile uint32_t*>(entry_addr);
    volatile uint32_t* dst_vec = reinterpret_cast<volatile uint32_t*>(0x20000000u);
    for (int i = 0; i < 256; ++i) {
        dst_vec[i] = src_vec[i];
    }
    const uint32_t trap = reinterpret_cast<uint32_t>(&nw_fault_trampoline) | 1u;
    dst_vec[3] = trap; // HardFault
    dst_vec[4] = trap; // MemManage
    dst_vec[5] = trap; // BusFault
    dst_vec[6] = trap; // UsageFault

    *SCB_VTOR = 0x20000000u;
    __asm__ volatile("dsb sy\nisb sy" ::: "memory");
    cortex_m7_disable_caches();

    *reinterpret_cast<volatile uint32_t*>(0xE000ED04u) = 0x0A000000u;
    __asm__ volatile("dsb sy\nisb sy" ::: "memory");

    const uint32_t zero_ctrl = 0u;
    __asm__ volatile(
        "msr control, %2\n"
        "isb\n"
        "cpsie i\n"
        "msr msp, %0\n"
        "bx %1\n"
        :
        : "r"(new_msp), "r"(reset_entry), "r"(zero_ctrl)
        : "memory"
    );
}

static void nw_recovery(void* ctx) {
    (void)ctx;
    __asm__ volatile("cpsid i\ndsb sy\nisb" ::: "memory");
    *SCB_AIRCR = 0x05FA0004u;
    while (true) { __asm__ volatile("wfi"); }
}

extern "C" bool numworks_run_ab_selector(Display* display, uint32_t timeout_ms) {
    nw_board_keyboard_init();

    NwContext ctx{};
    ctx.display = display;
    ctx.screen  = ab_screen{ display, nw_lcd_rect, nw_lcd_text };

    ab_platform platform{};
    platform.ctx           = &ctx;
    platform.inspect       = nw_inspect;
    platform.verified_boot = nw_verified_boot;
    platform.recovery      = nw_recovery;

    ab_ui ui{};
    ui.ctx        = &ctx;
    ui.draw       = nw_draw;
    ui.wait_event = nw_wait_event;

    return ab_run(&platform, &ui, timeout_ms);
}
