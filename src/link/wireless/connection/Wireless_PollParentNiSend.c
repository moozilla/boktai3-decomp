#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
static inline void setOperation(struct Engine *p, int op, int zero)
{
    p->operationStage = zero;
    p->operation = op;
    p->operationFrame = zero;
    p->operationEntered = 1;
}
void Callback_InvokeActor(void *, void *);
void sub_08249238(void *);
void Wireless_PollParentNiSend(struct Engine *p)
{
    int lost = 0;
    if (p->niFlags & WIRELESS_NI_SENDING) {
        int state = gRfuSlotStatusNI[p->sendSlot]->send.state;
        if (state == SLOT_STATE_SEND_SUCCESS) {
            if (p->onSend)
                Callback_InvokeActor(p->niSend, p->onSend);
            lost = gRfuSlotStatusNI[p->sendSlot]->send.bmSlotOrg ^
                   gRfuSlotStatusNI[p->sendSlot]->send.bmSlot;
            rfu_clearSlot(4, p->sendSlot);
            p->niFlags &= ~WIRELESS_NI_SENDING;
        } else if (state == SLOT_STATE_SEND_FAILED) {
            if (p->onSendFailure)
                sub_08249238(p->onSendFailure);
            lost = gRfuSlotStatusNI[p->sendSlot]->send.bmSlotOrg ^
                   gRfuSlotStatusNI[p->sendSlot]->send.bmSlot;
            rfu_clearSlot(4, p->sendSlot);
            p->niFlags = 0;
        }
        if (lost)
            p->lostSlots |= lost;
    }
}
