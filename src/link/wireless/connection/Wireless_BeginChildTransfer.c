#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void Bg_ClearTilemap(int);
void Wireless_InitPacketQueue(void *);
void Wireless_OnChildTransferEvent(u8);
void Wireless_OnChildTransferReceiveRequest(void);
void RfuManager_SetEventCallback(void (*)(u8));
void RfuManager_SetMscCallback(void (*)(void));
void Script_Call(void *, int);
void Wireless_BeginChildTransfer(WirelessController *p)
{
    int index;
    Bg_ClearTilemap(0);
    for (index = 0; index < RFU_CHILD_MAX; index++) {
        if (p->roster.ids[index] == gRfuLinkStatus->my.id)
            break;
    }
    p->localPeerIndex = index;
    Wireless_InitPacketQueue(p->packetQueue);
    Memory_Clear(p->niSend, sizeof(p->niSend));
    Memory_Clear(p->niReceive, sizeof(p->niReceive));
    RfuManager_SetEventCallback(Wireless_OnChildTransferEvent);
    RfuManager_SetMscCallback(Wireless_OnChildTransferReceiveRequest);
    rfu_setRecvBuffer(TYPE_NI, p->parentSlot, p->niReceive, sizeof(p->niReceive));
    p->sessionMode = 2;
    WirelessController_SetOperation(p, WIRELESS_OP_CHILD_TRANSFER_ENTRY);
    if (p->connectionScript) {
        Script_Call(p->connectionScript, 0);
    }
}
