#include "ab_screen.h"
#define BG 0x10c4u
#define PANEL 0x2129u
#define FG 0xffdfu
#define MUTED 0xa558u
#define SELECT 0xbcdfu
#define OK 0x5f75u
#define BAD 0xfd2bu
static const char *status(ab_status s) {
    return s==AB_VERIFIED?"Verifie":s==AB_REJECTED?"Refuse":"Inconnu";
}
void ab_draw_320x240(const ab_screen *d,const ab_selector *s,ab_result r) {
    if(!d || !d->rect || !d->text || !s) return;
    d->rect(d->ctx,0,0,320,240,BG);
    d->rect(d->ctx,0,0,320,40,PANEL);
    d->text(d->ctx,16,13,"Demarrage securise",FG,PANEL);
    for(unsigned i=0;i<2;i++) {
        int x=12+152*(int)i;
        uint16_t border=s->selected==(ab_slot)i?SELECT:PANEL;
        d->rect(d->ctx,x,64,144,100,border);
        d->rect(d->ctx,x+2,66,140,96,PANEL);
        d->text(d->ctx,x+10,78,i?"Slot B":"Slot A",FG,PANEL);
        d->text(d->ctx,x+10,102,status(s->status[i]),
            s->status[i]==AB_VERIFIED?OK:s->status[i]==AB_REJECTED?BAD:MUTED,PANEL);
        d->text(d->ctx,x+10,132,i?"Second OS":"OS principal",MUTED,PANEL);
    }
    const char *msg=r==AB_DENIED?"Image non autorisee":
        r==AB_HANDOFF_FAILED?"Echec de lancement":
        s->countdown?"A par defaut":"Choisis un OS verifie";
    d->text(d->ctx,12,181,msg,r==AB_DENIED||r==AB_HANDOFF_FAILED?BAD:FG,BG);
    d->rect(d->ctx,0,214,320,26,PANEL);
    d->text(d->ctx,12,220,"Fleches / OK / Retour",MUTED,PANEL);
}
