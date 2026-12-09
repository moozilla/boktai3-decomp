#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void RfuManager_Update(int);
void WirelessController_UpdatePeerRosterSend(struct Engine *);
void WirelessController_PollPeerRosterSend(struct Engine *);
int Callback_InvokeActor(void *, void *);
u32 WirelessController_ClearOperationEntryFlag(WirelessController *);
int WirelessController_InitLinkCallbacks(WirelessController *);
int WirelessController_UpdateAdapterSetup(struct Engine *);
int WirelessController_StartConfiguredLink(WirelessController *);
u32 Wireless_ClearIdleEntry(u8 *);
int Wireless_StartChildSearch(WirelessController *);
int Wireless_StartParentSearch(WirelessController *);
int Wireless_UpdatePeerHandshake(struct Engine *);
int Wireless_SelectParentFromInput(struct Engine *);
int Wireless_WaitForParentTransfer(struct Engine *);
int Wireless_UpdateDisconnectTimeout(struct Engine *);
int Wireless_UpdateSearchRestartDelay(struct Engine *);
int Wireless_DisconnectAllSlots(struct Engine *);
int Wireless_UpdateParentSearchDelay(struct Engine *);
int Wireless_UpdateChildHandshake(struct Engine *);
u32 Wireless_ClearFirstHandshakeWaitEntry(u8 *);
u32 Wireless_ClearSecondHandshakeWaitEntry(u8 *);
u32 Wireless_ClearThirdHandshakeWaitEntry(u8 *);
u32 Wireless_ClearFourthHandshakeWaitEntry(u8 *);
int Wireless_PublishLocalInput(WirelessController *);
int Wireless_PublishLocalInputAlternate(WirelessController *);
int Wireless_EnterParentNiTransferWait(WirelessController *);
int Wireless_EnterChildTransferWait(WirelessController *);
int Wireless_PollParentNiReceive(WirelessController *);
u32 Wireless_ClearChildTransferEntryFlag(u8 *);
u32 Wireless_ClearParentTransferEntryFlag(u8 *);
u32 Wireless_ClearChildTransferWaitEntryFlag(u8 *);
int Wireless_WaitForReset(struct Engine *);
int Wireless_ResetAfterError(struct Engine *);
int Wireless_HandleSendError(WirelessController *);
u32 Wireless_RequestAdapterStop(WirelessController *);
int Wireless_RequestDisconnect(struct Engine *);
u32 Wireless_ResetControllerAndSlots(void *);
void *gWirelessSessionOperationHandlers[] = {
    WirelessController_ClearOperationEntryFlag,
    WirelessController_InitLinkCallbacks,
    WirelessController_UpdateAdapterSetup,
    WirelessController_StartConfiguredLink,
    Wireless_ClearIdleEntry,
    Wireless_StartChildSearch,
    Wireless_StartParentSearch,
    Wireless_UpdatePeerHandshake,
    Wireless_SelectParentFromInput,
    Wireless_WaitForParentTransfer,
    Wireless_UpdateDisconnectTimeout,
    Wireless_UpdateSearchRestartDelay,
    Wireless_DisconnectAllSlots,
    Wireless_UpdateParentSearchDelay,
    Wireless_UpdateChildHandshake,
    Wireless_ClearFirstHandshakeWaitEntry,
    Wireless_ClearSecondHandshakeWaitEntry,
    Wireless_ClearThirdHandshakeWaitEntry,
    Wireless_ClearFourthHandshakeWaitEntry,
    Wireless_PublishLocalInput,
    Wireless_PublishLocalInputAlternate,
    Wireless_EnterParentNiTransferWait,
    Wireless_EnterChildTransferWait,
    Wireless_PollParentNiReceive,
    Wireless_ClearChildTransferEntryFlag,
    Wireless_ClearParentTransferEntryFlag,
    Wireless_ClearChildTransferWaitEntryFlag,
    Wireless_WaitForReset,
    Wireless_ResetAfterError,
    Wireless_HandleSendError,
    Wireless_RequestAdapterStop,
    Wireless_RequestDisconnect,
    Wireless_ResetControllerAndSlots,
};
int Wireless_UpdateConnectionSession(struct Engine *argument)
{
    struct Engine *p = argument;
    if (p->managerReady) {
        int initial = gWirelessSessionState;
        u8 *lost = &p->lostSlots;
        if (initial == 1) {
            do {
            } while (gWirelessSessionState == 1);
        }
        RfuManager_Update(0);
        if (*lost) {
            rfu_REQ_disconnect(*lost);
            rfu_waitREQComplete();
            *lost = 0;
        }
        {
            int mode = gRfuLinkStatus->parentChild;
            if (mode == 1) {
                gWirelessSessionState = mode;
                rfu_REQ_sendData(1);
            }
        }
    }
    WirelessController_UpdatePeerRosterSend(p);
    WirelessController_PollPeerRosterSend(p);
    Callback_InvokeActor(p, gWirelessSessionOperationHandlers[p->operation]);
}
