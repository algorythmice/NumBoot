#include <stdint.h>

// Horloge périphériques STM32H7 (GPIOA = bit 0, GPIOC = bit 2)
static volatile uint32_t* const RCC_AHB4ENR   = reinterpret_cast<volatile uint32_t*>(0x580244E0u);

// Registres GPIOA (lignes matrice clavier)
static constexpr uintptr_t GPIOA_BASE        = 0x58020000u;
static volatile uint32_t* const GPIOA_MODER  = reinterpret_cast<volatile uint32_t*>(GPIOA_BASE + 0x00u);
static volatile uint32_t* const GPIOA_OTYPER = reinterpret_cast<volatile uint32_t*>(GPIOA_BASE + 0x04u);
static volatile uint32_t* const GPIOA_PUPDR  = reinterpret_cast<volatile uint32_t*>(GPIOA_BASE + 0x0Cu);
static volatile uint32_t* const GPIOA_BSRR   = reinterpret_cast<volatile uint32_t*>(GPIOA_BASE + 0x18u);

// Registres GPIOC (colonnes matrice clavier)
static constexpr uintptr_t GPIOC_BASE        = 0x58020800u;
static volatile uint32_t* const GPIOC_MODER  = reinterpret_cast<volatile uint32_t*>(GPIOC_BASE + 0x00u);
static volatile uint32_t* const GPIOC_PUPDR  = reinterpret_cast<volatile uint32_t*>(GPIOC_BASE + 0x0Cu);
static volatile uint32_t* const GPIOC_IDR    = reinterpret_cast<volatile uint32_t*>(GPIOC_BASE + 0x10u);

// Masques partagés avec ab_numworks_port.cpp
enum NwKeyMask : uint32_t {
    KEY_NONE  = 0,
    KEY_LEFT  = (1u << 0),
    KEY_RIGHT = (1u << 1),
    KEY_OK    = (1u << 2),
    KEY_BACK  = (1u << 3),
};

// Broches extraites de 04_initialisation_gpio.txt et tables_clavier.txt (PCB 4.30)
static constexpr uint8_t ROW_PINS[9] = { 1, 0, 2, 3, 6, 7, 8, 10, 15 };
static constexpr uint8_t COL_PINS[6] = { 1, 9, 11, 4, 5, 6 };
static constexpr uint32_t ALL_ROWS_MASK = 0x85CFu;

extern "C" void nw_board_keyboard_init(void) {
    // Active les horloges GPIOA et GPIOC
    *RCC_AHB4ENR |= (1u << 0) | (1u << 2);
    __asm__ volatile("dsb sy" ::: "memory");

    // Place toutes les lignes en haute impédance (ODR = 1) avant de passer en sortie
    *GPIOA_BSRR = ALL_ROWS_MASK;
    *GPIOA_OTYPER |= ALL_ROWS_MASK; // Open-Drain (évite tout court-circuit)

    for (uint8_t pin : ROW_PINS) {
        const uint32_t shift = static_cast<uint32_t>(pin) * 2u;
        *GPIOA_MODER = (*GPIOA_MODER & ~(3u << shift)) | (1u << shift); // Output (01)
        *GPIOA_PUPDR &= ~(3u << shift);                                 // No pull (00)
    }

    for (uint8_t pin : COL_PINS) {
        const uint32_t shift = static_cast<uint32_t>(pin) * 2u;
        *GPIOC_MODER &= ~(3u << shift);                                 // Input (00)
        *GPIOC_PUPDR = (*GPIOC_PUPDR & ~(3u << shift)) | (1u << shift); // Pull-Up (01)
    }
}

extern "C" uint32_t nw_board_scan_keys(void) {
    // Active uniquement la ligne PA1 (état bas = 0) via BSRR atomique
    *GPIOA_BSRR = (1u << (1u + 16u));

    // Courte stabilisation électrique (~5 µs à 480 MHz)
    for (int i = 0; i < 2400; ++i) {
        __asm__ volatile("nop");
    }

    const uint32_t idr = *GPIOC_IDR;

    // Relâche immédiatement PA1 en haute impédance (état haut = 1)
    *GPIOA_BSRR = (1u << 1u);

    uint32_t keys = KEY_NONE;
    if ((idr & (1u << 1u)) == 0u) keys |= KEY_LEFT;   // PC1
    if ((idr & (1u << 4u)) == 0u) keys |= KEY_RIGHT;  // PC4
    if ((idr & (1u << 5u)) == 0u) keys |= KEY_OK;     // PC5
    if ((idr & (1u << 6u)) == 0u) keys |= KEY_BACK;   // PC6

    return keys;
}