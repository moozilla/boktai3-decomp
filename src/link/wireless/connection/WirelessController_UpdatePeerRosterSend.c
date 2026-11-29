#include "global.h"
#include "engine/ram.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_BuildPeerRosterPacket(WirelessController *);
void Wireless_SetStatus(int);

int WirelessController_UpdatePeerRosterSend(WirelessController *p)
{
    int result = 0;

    if ((p->niFlags & 2) || gRfuLinkStatus->linkLossSlotFlag || (p->niFlags & 0xA0))
        return 0;
    if (p->operation == WIRELESS_OP_WAIT_PARENT_TRANSFER && !(p->niFlags & 0x210))
        p->niFlags |= 0x205;
    if (p->previousConnectedSlots != p->connectedSlots) {
        p->niFlags |= 4;
        if (gRfuLinkStatus->connSlotFlag)
            p->niFlags |= 1;
    }
    p->previousConnectedSlots = p->connectedSlots;
    if (p->niFlags & 4) {
        WirelessController_BuildPeerRosterPacket(p);
        p->niFlags &= ~4;
        result = 1;
    }
    if (p->niFlags & 1) {
        if (!rfu_NI_setSendData(p->connectedSlots, 67, &p->roster, sizeof(p->roster))) {
            int slot;

            for (slot = 0; slot < 4; slot++) {
                if ((gRfuLinkStatus->connSlotFlag >> slot) & 1)
                    break;
            }
            p->sendSlot = slot;
            p->niFlags = (p->niFlags & ~1) | 2;
        } else {
            Wireless_SetStatus(2);
        }
    }
    return result;
}
