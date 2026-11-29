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
    if (p->niFlags & 0x100) {
        packet->pending = 1;
        p->niFlags |= 8;
        p->niFlags &= ~0x100;
    } else {
        packet->pending = 0;
    }
    if (p->niFlags & 0x200) {
        packet->sent = 1;
        p->niFlags |= 0x10;
        p->niFlags &= ~0x200;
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
