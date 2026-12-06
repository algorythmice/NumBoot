#include "ab_selector.h"

static bool platform_ok(const ab_platform *p) {
    return p && p->inspect && p->verified_boot && p->recovery;
}
static ab_status checked_status(const ab_platform *p, ab_slot slot) {
    ab_status s=p->inspect(p->ctx,slot);
    return s==AB_VERIFIED || s==AB_REJECTED ? s : AB_UNKNOWN;
}
static void refresh(ab_selector *s,const ab_platform *p) {
    s->status[AB_A]=checked_status(p,AB_A);
    s->status[AB_B]=checked_status(p,AB_B);
}
bool ab_init(ab_selector *s,const ab_platform *p) {
    if (!s || !platform_ok(p)) return false;
    s->selected=AB_A;
    s->finished=false;
    s->countdown=true;
    refresh(s,p);
    return true;
}
ab_result ab_select(ab_selector *s,const ab_platform *p,ab_event ev) {
    if (!s || !platform_ok(p) || s->finished) return AB_STAY;
    if (ev==AB_TIMEOUT) {
        if (!s->countdown) return AB_STAY;
        s->countdown=false;
        /* A is the only automatic default. Never auto-boot B. */
        s->selected=AB_A;
    } else {
        s->countdown=false;
        switch(ev) {
        case AB_LEFT: s->selected=AB_A; return AB_REDRAW;
        case AB_RIGHT: s->selected=AB_B; return AB_REDRAW;
        case AB_BACK:
            s->finished=true;
            p->recovery(p->ctx);
            return AB_RECOVERY;
        case AB_OK: break;
        default: return AB_STAY;
        }
    }
    if (s->selected!=AB_A && s->selected!=AB_B) return AB_DENIED;
    /* Refresh on every attempted launch. Never trust a cached menu badge. */
    refresh(s,p);
    if (s->status[s->selected]!=AB_VERIFIED) return AB_DENIED;
    /* This callback is the final authority, not the above status. */
    p->verified_boot(p->ctx,s->selected);
    /* A real successful handoff does not return. */
    refresh(s,p);
    return AB_HANDOFF_FAILED;
}
