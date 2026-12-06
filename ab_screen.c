#include "ab_screen.h"

/* RGB565 palette. No framebuffer or additional display driver required. */
#define RGB(r,g,b) ((uint16_t)((((r)&0xF8u)<<8)|(((g)&0xFCu)<<3)|((b)>>3)))
#define BG        RGB(14, 23, 35)
#define PANEL     RGB(27, 39, 54)
#define BORDER    RGB(53, 69, 85)
#define FG        RGB(240, 245, 250)
#define MUTED     RGB(155, 174, 192)
#define ACCENT    RGB(86, 201, 237)
#define GREEN     RGB(114, 215, 163)
#define RED       RGB(255, 145, 143)
#define AMBER     RGB(246, 198, 110)

enum {
    CARD_X = 12, CARD_GAP = 8, CARD_W = 144, CARD_Y = 65, CARD_H = 105,
    MESSAGE_X = 16, MESSAGE_Y = 186, MESSAGE_CHARS = 36
};
enum {
    MSG_READY, MSG_AUTO, MSG_UNAVAILABLE, MSG_UNKNOWN, MSG_DENIED, MSG_FAILED
};

static int card_x(unsigned slot) {
    return CARD_X + (CARD_W + CARD_GAP) * (int)slot;
}

/* Only the border and the small selected indicator change on navigation. */
static void card_focus(const ab_screen *d, unsigned slot, bool focused) {
    int x = card_x(slot);
    uint16_t c = focused ? ACCENT : BORDER;
    d->rect(d->ctx,x,CARD_Y,CARD_W,2,c);
    d->rect(d->ctx,x,CARD_Y+CARD_H-2,CARD_W,2,c);
    d->rect(d->ctx,x,CARD_Y+2,2,CARD_H-4,c);
    d->rect(d->ctx,x+CARD_W-2,CARD_Y+2,2,CARD_H-4,c);
    /* Compact selection indicator; the card contents stay in place. */
    d->rect(d->ctx,x+CARD_W-16,CARD_Y+12,6,6,focused?ACCENT:PANEL);
}

static void card_status(const ab_screen *d, unsigned slot, ab_status s) {
    int x = card_x(slot);
    const char *label;
    uint16_t color;
    /* Structural inspection only, not a cryptographic verification. */
    switch (s) {
    case AB_VERIFIED: label = "Disponible    "; color = GREEN; break;
    case AB_REJECTED: label = "Indisponible  "; color = RED;   break;
    default:          label = "Etat inconnu  "; color = AMBER; break;
    }
    d->text(d->ctx,x+16,CARD_Y+76,label,color,PANEL);
}

static void card_static(const ab_screen *d, unsigned slot) {
    int x = card_x(slot);
    d->rect(d->ctx,x,CARD_Y,CARD_W,CARD_H,PANEL);
    d->text(d->ctx,x+16,CARD_Y+13,slot?"SLOT B":"SLOT A",MUTED,PANEL);
    d->text(d->ctx,x+16,CARD_Y+39,slot?"Second OS":"OS principal",FG,PANEL);
    d->rect(d->ctx,x+16,CARD_Y+61,CARD_W-32,1,BORDER);
}

static unsigned message_for(const ab_selector *s, ab_result r) {
    if (r == AB_HANDOFF_FAILED) return MSG_FAILED;
    if (r == AB_DENIED) return MSG_DENIED;
    if (s->status[s->selected] == AB_REJECTED) return MSG_UNAVAILABLE;
    if (s->status[s->selected] != AB_VERIFIED) return MSG_UNKNOWN;
    return s->countdown ? MSG_AUTO : MSG_READY;
}

static void draw_message(const ab_screen *d, unsigned msg) {
    const char *text;
    uint16_t color = FG;
    switch (msg) {
    case MSG_FAILED: text = "Echec du lancement";      color = RED; break;
    case MSG_DENIED: text = "Ce systeme ne peut pas demarrer"; color = RED; break;
    case MSG_UNAVAILABLE: text = "Systeme indisponible"; color = RED; break;
    case MSG_UNKNOWN: text = "Etat du systeme inconnu"; color = AMBER; break;
    case MSG_AUTO: text = "Demarrage A par defaut"; break;
    default: text = "OK pour demarrer le systeme"; break;
    }
    /* Fixed-length overwrite: no intermediate blank frame or screen clear. */
    char line[MESSAGE_CHARS+1];
    unsigned i = 0;
    while (i < MESSAGE_CHARS && text[i]) { line[i] = text[i]; ++i; }
    while (i < MESSAGE_CHARS) line[i++] = ' ';
    line[MESSAGE_CHARS] = '\0';
    d->text(d->ctx,MESSAGE_X,MESSAGE_Y,line,color,BG);
}

static void draw_static(const ab_screen *d) {
    d->rect(d->ctx,0,0,320,240,BG);
    d->rect(d->ctx,0,0,320,36,PANEL);
    d->rect(d->ctx,12,12,4,12,ACCENT);
    d->text(d->ctx,24,14,"NumBoot",FG,PANEL);
    d->text(d->ctx,264,14,"N0120",MUTED,PANEL);
    d->text(d->ctx,12,47,"Choisir un systeme",FG,BG);
    card_static(d,AB_A);
    card_static(d,AB_B);
    d->rect(d->ctx,0,212,320,28,PANEL);
    d->text(d->ctx,12,222,"< > Choix",MUTED,PANEL);
    d->text(d->ctx,132,222,"OK Lancer",ACCENT,PANEL);
    d->text(d->ctx,212,222,"Retour Reset",MUTED,PANEL);
}

void ab_draw_320x240(const ab_screen *d, ab_screen_cache *cache,
                     const ab_selector *s, ab_result r) {
    if (!d || !d->rect || !d->text || !cache || !s) return;
    if (s->selected != AB_A && s->selected != AB_B) return;

    unsigned message = message_for(s,r);
    if (!cache->initialized) {
        draw_static(d);
        for (unsigned slot=0; slot<2; ++slot) {
            card_status(d,slot,s->status[slot]);
            card_focus(d,slot,s->selected==(ab_slot)slot);
        }
        draw_message(d,message);
        cache->initialized = true;
    } else {
        if (cache->selected != s->selected) {
            card_focus(d,(unsigned)cache->selected,false);
            card_focus(d,(unsigned)s->selected,true);
        }
        for (unsigned slot=0; slot<2; ++slot)
            if (cache->status[slot] != s->status[slot])
                card_status(d,slot,s->status[slot]);
        if (cache->message != message) draw_message(d,message);
    }
    cache->selected = s->selected;
    cache->status[0] = s->status[0];
    cache->status[1] = s->status[1];
    cache->message = message;
}
