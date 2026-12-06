#include "global.h"
#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"
// Operation handler starting the child side of a UNI session: finds the local peer slot, clears buffers, installs child UNI callbacks and buffers
void Bg_ClearTilemap(int);
void Memory_Clear(void *, int);
void Wireless_ResetRemoteInputHistory(WirelessController *);
void Wireless_OnChildUniSessionEvent(u8);
void Wireless_OnChildUniClockEvent(u16);
void RfuManager_SetEventCallback(void (*)(u8));
void RfuManager_SetMscCallback(void (*)(u16));

/* Starts the child side of a UNI session: finds this unit's peer slot,
   clears the exchange buffers and registers the receive/send buffers. */
void Wireless_StartChildUniSession(WirelessController *p)
{
    struct WirelessPeerRoster *roster = &p->roster;
    int i;
    Bg_ClearTilemap(0);
    for (i = 0; i <= 3; i++) {
        if (roster->ids[i] == gRfuLinkStatus->my.id)
            break;
    }
    p->localPeerIndex = i;
    Wireless_InitPacketQueue(&p->packetQueue);
    Memory_Clear(&p->childSend, sizeof(p->childSend));
    Memory_Clear(&p->childReceive, sizeof(p->childReceive));
    Wireless_ResetRemoteInputHistory(p);
    for (i = 0; i <= 3; i++) {
        p->lastSequence[i] = 0;
        p->repeatedSequence[i] = 0;
        p->missedSequence[i] = 0;
        p->aheadSequence[i] = 0;
    }
    p->previousRosterSlots = roster->slots;
    p->childSend.sequence = 0;
    RfuManager_SetEventCallback(Wireless_OnChildUniSessionEvent);
    RfuManager_SetMscCallback(Wireless_OnChildUniClockEvent);
    rfu_setRecvBuffer(TYPE_UNI, p->parentSlot, (&p->childReceive), sizeof(p->childReceive));
    {
        u16 result = rfu_UNI_setSendData(1 << p->parentSlot, (u8 *)&p->childSend, sizeof(p->childSend));
        if (result) {
            WirelessController_SetOperation(p, WIRELESS_OP_WAIT_FOR_RESET);
        } else {
            p->sessionMode = 1;
            WirelessController_SetOperation(p, WIRELESS_OP_PUBLISH_INPUT_ALTERNATE);
        }
    }
}
