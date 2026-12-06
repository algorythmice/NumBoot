#include <stdint.h>
#include <stddef.h>

extern "C" {

extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

typedef void (*init_fn_t)(void);
extern init_fn_t __init_array_start[];
extern init_fn_t __init_array_end[];

int main(void);
void Reset_Handler(void);
void HardFault_Handler(void);
void Default_Handler(void);
void init_c_runtime(void);

void NMI_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)  __attribute__((weak, alias("HardFault_Handler")));
void BusFault_Handler(void)   __attribute__((weak, alias("HardFault_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("HardFault_Handler")));
void SVC_Handler(void)        __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)    __attribute__((weak, alias("Default_Handler")));

// Vecteur d'entrée à ORIGIN(FLASH) + 0x20
__attribute__((section(".entry_vector"), used))
void* const g_entry_vector[] = {
    &_estack,
    (void*)Reset_Handler
};

// Table des vecteurs alignée sur 512 octets pour VTOR
__attribute__((section(".isr_vector"), used))
void* const g_vector_table[] = {
    &_estack,
    (void*)Reset_Handler,
    (void*)NMI_Handler,
    (void*)HardFault_Handler,
    (void*)MemManage_Handler,
    (void*)BusFault_Handler,
    (void*)UsageFault_Handler,
    nullptr, nullptr, nullptr, nullptr,
    (void*)SVC_Handler,
    nullptr, nullptr,
    (void*)PendSV_Handler,
    (void*)SysTick_Handler
};

__attribute__((naked)) void Reset_Handler(void) {
    __asm__ volatile (
        "cpsid i\n"

        // Pointage VTOR sur la table alignée
        "ldr r0, =0xE000ED08\n"
        "ldr r1, =g_vector_table\n"
        "str r1, [r0]\n"

        // Arrêt SysTick
        "ldr r0, =0xE000E010\n"
        "movs r1, #0\n"
        "str r1, [r0]\n"

        // Désactivation et acquittement de toutes les IRQ (8 banques = 256 IRQ)
        "ldr r0, =0xE000E180\n"
        "mov.w r1, #0xFFFFFFFF\n"
        "str r1, [r0]\n"
        "str r1, [r0, #4]\n"
        "str r1, [r0, #8]\n"
        "str r1, [r0, #12]\n"
        "str r1, [r0, #16]\n"
        "str r1, [r0, #20]\n"
        "str r1, [r0, #24]\n"
        "str r1, [r0, #28]\n"

        "ldr r0, =0xE000E280\n"
        "str r1, [r0]\n"
        "str r1, [r0, #4]\n"
        "str r1, [r0, #8]\n"
        "str r1, [r0, #12]\n"
        "str r1, [r0, #16]\n"
        "str r1, [r0, #20]\n"
        "str r1, [r0, #24]\n"
        "str r1, [r0, #28]\n"

        // Maintien du MPU XIP existant + PRIVDEFENA sans toucher aux autres régions
        "ldr r0, =0xE000ED94\n"
        "ldr r1, [r0]\n"
        "orr r1, r1, #0x05\n"
        "str r1, [r0]\n"
        "dsb sy\n"
        "isb sy\n"

        "ldr r0, =_estack\n"
        "msr msp, r0\n"
        "b init_c_runtime\n"
    );
}

void init_c_runtime(void) {
    uint32_t* pSrc = &_sidata;
    uint32_t* pDst = &_sdata;
    while (pDst < &_edata) {
        *pDst++ = *pSrc++;
    }

    pDst = &_sbss;
    while (pDst < &_ebss) {
        *pDst++ = 0;
    }

    for (init_fn_t* pInit = __init_array_start; pInit < __init_array_end; ++pInit) {
        (*pInit)();
    }

    main();

    while (1) {
        __asm__ volatile ("wfi");
    }
}

void HardFault_Handler(void) {
    while (1) {
        __asm__ volatile ("wfi");
    }
}

void Default_Handler(void) {
    while (1) {
        __asm__ volatile ("wfi");
    }
}

void* memset(void* dest, int c, size_t n) {
    uint8_t* p = reinterpret_cast<uint8_t*>(dest);
    while (n--) *p++ = static_cast<uint8_t>(c);
    return dest;
}

void* memcpy(void* dest, const void* src, size_t n) {
    uint8_t* d = reinterpret_cast<uint8_t*>(dest);
    const uint8_t* s = reinterpret_cast<const uint8_t*>(src);
    while (n--) *d++ = *s++;
    return dest;
}

void __cxa_pure_virtual(void) {
    while (1) {}
}

void __aeabi_memclr4(void* dest, size_t n) {
    volatile uint8_t* p = static_cast<volatile uint8_t*>(dest);
    while (n--) {
        *p++ = 0;
    }
}

} // extern "C"