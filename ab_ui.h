#ifndef AB_UI_H
#define AB_UI_H
#include "ab_selector.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    void *ctx;
    /* Display labels, verification status, selection, countdown and result. */
    void (*draw)(void *, const ab_selector *, ab_result);
    /* Must produce debounced physical key edges; timeout_ms=0 waits for key. */
    ab_event (*wait_event)(void *, uint32_t timeout_ms);
} ab_ui;
/* Returns only after recovery callback returns or on invalid arguments. */
bool ab_run(const ab_platform *, const ab_ui *, uint32_t initial_timeout_ms);
#ifdef __cplusplus
}
#endif
#endif
