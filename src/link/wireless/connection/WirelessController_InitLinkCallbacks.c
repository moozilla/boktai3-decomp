#include "global.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_OnLinkEvent(u8);
void WirelessController_OnReceiveRequest(void);
int RfuManager_Init(void *, void *);

int WirelessController_InitLinkCallbacks(WirelessController *p)
{
    u8 status;

    if (p->operationEntered)
        p->operationEntered = 0;
    status = RfuManager_Init(WirelessController_OnLinkEvent, WirelessController_OnReceiveRequest);
    if (status) {
        WirelessController_SetOperation(p, WIRELESS_OP_WAIT_FOR_RESET);
    } else {
        WirelessController_SetOperation(p, WIRELESS_OP_ADAPTER_SETUP);
        p->managerReady = TRUE;
    }
    return 0;
}
