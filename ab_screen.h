#ifndef AB_SCREEN_H
#define AB_SCREEN_H
#include "ab_ui.h"
typedef struct {
    void *ctx;
    void (*rect)(void *, int x,int y,int w,int h,uint16_t rgb565);
    /* Small fixed-width font, <=8px wide, <=14px tall. */
    void (*text)(void *, int x,int y,const char *,uint16_t fg,uint16_t bg);
} ab_screen;
/* 320x240, RGB565. Can be called from any LCD driver. */
void ab_draw_320x240(const ab_screen *,const ab_selector *,ab_result);
#endif
