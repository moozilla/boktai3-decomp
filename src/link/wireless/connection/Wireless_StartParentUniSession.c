#include "global.h"
#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"
// Operation handler starting the parent side of a UNI session: builds the slot mask, clears buffers, installs parent UNI callbacks and receive buffers,
void Bg_ClearTilemap(int);
void Memory_Clear(void *, int);
void Wireless_ResetRemoteInputHistory(WirelessController *);
void Wireless_OnParentUniSessionEvent(u8);
void Wireless_OnParentUniSendComplete(u16);
void RfuManager_SetEventCallback(void (*)(u8));
void RfuManager_SetMscCallback(void (*)(u16));

/* Starts the parent side of a UNI session: builds the slot mask from the
   connected children, clears the exchange buffers and registers one receive
   buffer per child. */
void Wireless_StartParentUniSession(WirelessController *p)
{
    struct WirelessPeerRoster *roster = &p->roster;
    int i;
    Bg_ClearTilemap(0);
    p->localPeerIndex = 0;
    Wireless_InitPacketQueue(&p->packetQueue);
    Memory_Clear(&p->parentSend, sizeof(p->parentSend));
    Memory_Clear(p->parentReceive, sizeof(p->parentReceive));
    Wireless_ResetRemoteInputHistory(p);
    p->waitingForAck = 0;
    p->retransmitDone = 0;
    p->acknowledgedSlots = 1;
    p->receivedSlots = 1;
    p->previousRosterSlots = roster->slots;
    roster->slots = (gRfuLinkStatus->connSlotFlag << 1) | 1;
    p->parentSend.slots = roster->slots;
    p->parentSend.sequence = 1;
    p->parentSend.count = 1;
    for (i = 0; i <= 3; i++) {
        if (roster->slots & (2 << i))
            p->parentSend.count++;
    }
    p->sendReady = 1;
    for (i = 0; i <= 3; i++) {
        p->lastSequence[i] = 0;
        p->repeatedSequence[i] = 0;
        p->missedSequence[i] = 0;
        p->aheadSequence[i] = 0;
    }
    p->ackWaitFrames = 0;
    p->sendStalls = 0;
    p->receiveStalls = 0;
    RfuManager_SetEventCallback(Wireless_OnParentUniSessionEvent);
    RfuManager_SetMscCallback(Wireless_OnParentUniSendComplete);
    for (i = 0; i <= 3; i++) {
        if (roster->slots & (2 << i))
            rfu_setRecvBuffer(TYPE_UNI, i, (&p->parentReceive[i]), sizeof(p->parentReceive[i]));
    }
    if ((u16)rfu_UNI_setSendData(roster->slots >> 1, (u8 *)&p->parentSend, sizeof(p->parentSend)) == 0) {
        for (i = 0; i <= 3; i++) {
            if (roster->slots & (2 << i))
                break;
        }
        p->sendSlot = i;
        rfu_UNI_readySendData(p->sendSlot);
        p->sessionMode = 1;
        WirelessController_SetOperation(p, WIRELESS_OP_PUBLISH_INPUT);
    } else {
        WirelessController_SetOperation(p, WIRELESS_OP_WAIT_FOR_RESET);
    }
}
