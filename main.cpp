#include "display.hpp"

extern "C" bool numworks_run_ab_selector(Display* display, uint32_t timeout_ms);

extern "C" int main() {
    Display display;
    display.init();
    display.clear(Color::Background);

    // 0 = attend votre choix (Flèches Gauche/Droite + OK) sans démarrer tout seul
    numworks_run_ab_selector(&display, 0);

    while (true) {
        __asm__ volatile("wfi");
    }
    return 0;
}