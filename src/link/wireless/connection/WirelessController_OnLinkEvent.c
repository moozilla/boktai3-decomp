#include "global.h"
#include "engine/ram.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_OnLinkEvent(u8 command)
{
    WirelessController *p = gWirelessController;

    if (!p)
        return;
    switch (command) {
        case 0x00:
            WirelessController_SetOperation(p, 5);
            break;
        case 0x10:
        case 0x12:
        case 0x41:
            break;
        case 0x11:
            p->connectedSlots |= gRfuLinkManager.event.param[0];
            break;
        case 0x13:
            WirelessController_SetOperation(p, 5);
            break;
        case 0x14:
            if (!gRfuLinkStatus->connCount)
                WirelessController_SetOperation(p, 5);
            else
                WirelessController_SetOperation(p, WIRELESS_OP_WAIT_PARENT_TRANSFER);
            break;
        case 0x31:
            p->selectedSlots |= gRfuLinkManager.event.param[0];
            break;
        case 0x32:
            p->selectedSlots &= ~gRfuLinkManager.event.bytes.bits;
            break;
        case 0x30:
        case 0x33:
            p->connectedSlots &= ~gRfuLinkManager.event.param[0];
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (!p->connectedSlots)
                WirelessController_SetOperation(p, 11);
            break;
        case 0x40:
            p->connectedSlots &= ~gRfuLinkManager.event.param[0];
            p->selectedSlots &= ~gRfuLinkManager.event.param[0];
            if (!p->connectedSlots)
                WirelessController_SetOperation(p, 11);
            break;
        case 0x42:
            WirelessController_SetOperation(p, 32);
            break;
        case 0x43:
            WirelessController_SetOperation(p, 5);
            break;
        case 0x44:
            WirelessController_SetOperation(p, WIRELESS_OP_REQUEST_ADAPTER_STOP);
            break;
        case 0xFF:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR && p->operation > 1)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            gWirelessSessionState = 0;
            break;
        case 0xF1:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
            gWirelessSessionState = 0;
            break;
        case 0xF0:
        case 0xF2:
            if (p->operation != WIRELESS_OP_RESET_AFTER_ERROR)
                WirelessController_SetOperation(p, WIRELESS_OP_RESET_AFTER_ERROR);
        case 0x50:
            gWirelessSessionState = 0;
            break;
    }
}
