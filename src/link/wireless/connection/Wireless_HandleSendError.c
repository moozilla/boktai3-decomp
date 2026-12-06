#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
int WirelessController_ConsumeAdvanceRequest(WirelessController *);
void WirelessController_ResetSession(WirelessController *);
void Wireless_SetStatus(int);
int RfuManager_Stop(int);
int Wireless_HandleSendError(WirelessController *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        Wireless_SetStatus(2);
        RfuManager_Stop(1);
        p->refreshRequested = 0;
        p->operationStage = 0;
    }
    if (WirelessController_ConsumeAdvanceRequest(p))
        WirelessController_SetOperation(p, WIRELESS_OP_REQUEST_ADAPTER_STOP);
    return 0;
}