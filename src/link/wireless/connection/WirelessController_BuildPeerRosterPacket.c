#include "global.h"
#include "engine/ram.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"

void String_CopyPadded(const void *, void *, int);

int WirelessController_BuildPeerRosterPacket(WirelessController *p)
{
    struct WirelessPeerRoster *packet = &p->roster;
    int i;

    CpuFill16(0, packet, sizeof(*packet));
    if (p->niFlags & WIRELESS_NI_PENDING_REQUESTED) {
        packet->pending = 1;
        p->niFlags |= WIRELESS_NI_PENDING_IN_FLIGHT;
        p->niFlags &= ~WIRELESS_NI_PENDING_REQUESTED;
    } else {
        packet->pending = 0;
    }
    if (p->niFlags & WIRELESS_NI_SENT_REQUESTED) {
        packet->sent = 1;
        p->niFlags |= WIRELESS_NI_SENT_IN_FLIGHT;
        p->niFlags &= ~WIRELESS_NI_SENT_REQUESTED;
    } else {
        packet->sent = 0;
    }
    packet->count = 1;
    for (i = 0; i < 4; i++) {
        if ((p->connectedSlots >> i) & 1)
            packet->count++;
    }
    packet->slots = (p->connectedSlots << 1) | 1;
    String_CopyPadded(gRfuLinkStatus->my.uname, packet->names[0], 8);
    packet->ids[0] = gRfuLinkStatus->my.id;
    for (i = 0; i < 4; i++) {
        if ((p->connectedSlots >> i) & 1) {
            String_CopyPadded(gRfuLinkStatus->partner[i].uname, packet->names[i + 1], 8);
            packet->ids[i + 1] = gRfuLinkStatus->partner[i].id;
        }
    }
}
