#include "ab_ui.h"
bool ab_run(const ab_platform *p,const ab_ui *ui,uint32_t timeout_ms) {
    ab_selector s;
    if (!ui || !ui->draw || !ui->wait_event || !ab_init(&s,p)) return false;
    if (!timeout_ms) s.countdown=false;
    ab_result r=AB_REDRAW;
    while (!s.finished) {
        ui->draw(ui->ctx,&s,r);
        ab_event e=ui->wait_event(ui->ctx,s.countdown?timeout_ms:0);
        r=ab_select(&s,p,e);
    }
    return true;
}
