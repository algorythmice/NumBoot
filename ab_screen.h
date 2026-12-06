#ifndef AB_SCREEN_H
#define AB_SCREEN_H
#include "ab_ui.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *ctx;
    void (*rect)(void *, int x,int y,int w,int h,uint16_t rgb565);
    /* Fixed-width 8x8 glyphs, including their background pixels. */
    void (*text)(void *, int x,int y,const char *,uint16_t fg,uint16_t bg);
} ab_screen;

/* One cache per display/menu instance; initialize it to zero. */
typedef struct {
    bool initialized;
    ab_slot selected;
    ab_status status[2];
    unsigned message;
} ab_screen_cache;

/* First call paints the screen; subsequent calls paint only changed regions. */
void ab_draw_320x240(const ab_screen *, ab_screen_cache *,
                     const ab_selector *, ab_result);
#ifdef __cplusplus
}
#endif
#endif
