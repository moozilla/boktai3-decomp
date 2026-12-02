#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void Callback_InvokeActor(void *, void *);
void sub_08249238(void *);
int Wireless_PollParentNiReceive(WirelessController *p)
{
    int state;
    if (p->operationEntered)
        p->operationEntered = 0;
    state = gRfuSlotStatusNI[p->sendSlot]->recv.state;
    if (state == SLOT_STATE_RECV_SUCCESS) {
        void *callback = p->onReceive;
        if (callback)
            Callback_InvokeActor(p->niReceive, callback);
        rfu_clearSlot(TYPE_NI_RECV, p->sendSlot);
    } else if ((u16)(state - SLOT_STATE_RECV_FAILED) <= 1) {
        void *callback = p->onReceiveFailure;
        if (callback)
            sub_08249238(callback);
    }
    return 0;
}
