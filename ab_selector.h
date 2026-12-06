#ifndef AB_SELECTOR_H
#define AB_SELECTOR_H
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { AB_A=0, AB_B=1 } ab_slot;
typedef enum { AB_UNKNOWN=0, AB_VERIFIED=1, AB_REJECTED=2 } ab_status;
typedef enum { AB_LEFT, AB_RIGHT, AB_OK, AB_BACK, AB_TIMEOUT } ab_event;
typedef enum { AB_REDRAW, AB_DENIED, AB_HANDOFF_FAILED, AB_RECOVERY,
               AB_STAY } ab_result;
typedef struct {
    void *ctx;
    /* Read-only inspection: status is advisory, NEVER authorizes execution. */
    ab_status (*inspect)(void *, ab_slot);
    /* Trusted boot chain only. Revalidate signature, bounds, policy and image
       immutability at handoff. Return only on failure; never raw jump. */
    void (*verified_boot)(void *, ab_slot);
    /* Recovery must itself require authorized firmware. */
    void (*recovery)(void *);
} ab_platform;
typedef struct {
    ab_slot selected;
    ab_status status[2];
    bool countdown;
    bool finished;
} ab_selector;

bool ab_init(ab_selector *, const ab_platform *);
ab_result ab_select(ab_selector *, const ab_platform *, ab_event);
#ifdef __cplusplus
}
#endif
#endif
