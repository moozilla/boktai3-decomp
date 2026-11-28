#include "global.h"
#include "engine/ram.h"
#include "link/wireless/rfu_manager.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"

int RfuManager_SendData(int);
int sub_082238F0(int);

void sub_080347D8(u8 msg)
{
    WirelessController *p = gWirelessController;
    if (p == 0)
        return;
    switch (msg) {
        case 0x50:
            RfuManager_SendData(1);
            break;
        case 0x00:
            WirelessController_SetOperation(p, 6);
            break;
        case 0x20:
            p->availableSlots = gRfuLinkManager.event.param[0];
            break;
        case 0x21:
            WirelessController_SetOperation(p, 6);
            break;
        case 0x22:
            p->parentSlot = gRfuLinkManager.event.param[0];
            rfu_setRecvBuffer(0x20, p->parentSlot, &p->roster, sizeof(p->roster));
            WirelessController_SetOperation(p, 0xe);
            break;
        case 0x23:
            WirelessController_SetOperation(p, 6);
            break;
        case 0x24: {
            s32 n;
            p->discoveredPeerCount = 0;
            n = gRfuLinkStatus->connSlotFlag;
            while (--n != 0)
                p->discoveredPeerCount++;
            break;
        }
        case 0x25:
            WirelessController_SetOperation(p, 6);
            break;
        case 0x31:
            p->selectedSlots |= gRfuLinkManager.event.param[0];
            p->timer = p->operation;
            WirelessController_SetOperation(p, 0x10);
            break;
        case 0x32:
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            WirelessController_SetOperation(p, p->timer);
            break;
        case 0x30:
        case 0x33:
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (p->operation > 0xf) {
                WirelessController_SetOperation(p, 0x1d);
                sub_082238F0(1);
            } else {
                WirelessController_SetOperation(p, 0xb);
            }
            break;
        case 0x40:
            WirelessController_SetOperation(p, 0xb);
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            break;
        case 0x42:
            WirelessController_SetOperation(p, 0x20);
            break;
        case 0x43:
            WirelessController_SetOperation(p, 6);
            break;
        case 0x44:
            WirelessController_SetOperation(p, 0x1e);
            break;
        case 0x45:
            break;
        case 0xf0:
            if (p->operation != 0x1c) {
                sub_082238F0(1);
                WirelessController_SetOperation(p, 0x1c);
            }
            break;
        case 0xf1:
            if (p->operation != 0x1c) {
                sub_082238F0(1);
                WirelessController_SetOperation(p, 0x1c);
            }
            break;
        case 0xff:
            if (p->operation == 0x1c || p->operation <= 1)
                break;
        case 0xf2:
            sub_082238F0(1);
            WirelessController_SetOperation(p, 0x1c);
            break;
    }
}
