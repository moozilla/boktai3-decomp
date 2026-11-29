#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void WirelessController_PollPeerRosterSend(WirelessController *p)
{
    int changed = 0;
    if (p->niFlags & WIRELESS_NI_SENDING) {
        struct NIComm *s = &gRfuSlotStatusNI[p->sendSlot]->send;
        if (s->state == SLOT_STATE_SEND_SUCCESS) {
            changed = s->bmSlotOrg ^ s->bmSlot;
            rfu_clearSlot(TYPE_NI_SEND, p->sendSlot);
            p->niFlags &= ~WIRELESS_NI_SENDING;
            if (p->niFlags & WIRELESS_NI_SENT_IN_FLIGHT)
                p->niFlags |= WIRELESS_NI_SENT_DELIVERED;
            if (p->niFlags & WIRELESS_NI_PENDING_IN_FLIGHT)
                p->niFlags =
                    (p->niFlags & ~WIRELESS_NI_PENDING_IN_FLIGHT) | WIRELESS_NI_PENDING_DELIVERED;
        } else if (s->state == SLOT_STATE_SEND_FAILED) {
            changed = s->bmSlotOrg ^ s->bmSlot;
            rfu_clearSlot(TYPE_NI_SEND, p->sendSlot);
            p->niFlags = 0;
            if (p->operation == WIRELESS_OP_WAIT_PARENT_TRANSFER)
                WirelessController_SetOperation(p, WIRELESS_OP_PEER_HANDSHAKE);
        }
        if (changed)
            p->lostSlots |= changed;
    }
}
