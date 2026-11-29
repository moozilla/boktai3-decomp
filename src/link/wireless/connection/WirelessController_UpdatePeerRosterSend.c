#include "global.h"
#include "engine/ram.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_BuildPeerRosterPacket(WirelessController *);
void Wireless_SetStatus(int);

int WirelessController_UpdatePeerRosterSend(WirelessController *p)
{
    int result = 0;

    if ((p->niFlags & WIRELESS_NI_SENDING) || gRfuLinkStatus->linkLossSlotFlag ||
        (p->niFlags & (WIRELESS_NI_SENT_DELIVERED | WIRELESS_NI_PENDING_DELIVERED)))
        return 0;
    if (p->operation == WIRELESS_OP_WAIT_PARENT_TRANSFER &&
        !(p->niFlags & (WIRELESS_NI_SENT_REQUESTED | WIRELESS_NI_SENT_IN_FLIGHT)))
        p->niFlags |=
            WIRELESS_NI_SENT_REQUESTED | WIRELESS_NI_ROSTER_CHANGED | WIRELESS_NI_ROSTER_QUEUED;
    if (p->previousConnectedSlots != p->connectedSlots) {
        p->niFlags |= WIRELESS_NI_ROSTER_CHANGED;
        if (gRfuLinkStatus->connSlotFlag)
            p->niFlags |= WIRELESS_NI_ROSTER_QUEUED;
    }
    p->previousConnectedSlots = p->connectedSlots;
    if (p->niFlags & WIRELESS_NI_ROSTER_CHANGED) {
        WirelessController_BuildPeerRosterPacket(p);
        p->niFlags &= ~WIRELESS_NI_ROSTER_CHANGED;
        result = 1;
    }
    if (p->niFlags & WIRELESS_NI_ROSTER_QUEUED) {
        if (!rfu_NI_setSendData(p->connectedSlots, 67, &p->roster, sizeof(p->roster))) {
            int slot;

            for (slot = 0; slot < 4; slot++) {
                if ((gRfuLinkStatus->connSlotFlag >> slot) & 1)
                    break;
            }
            p->sendSlot = slot;
            p->niFlags = (p->niFlags & ~WIRELESS_NI_ROSTER_QUEUED) | WIRELESS_NI_SENDING;
        } else {
            Wireless_SetStatus(2);
        }
    }
    return result;
}
