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
        WirelessController_SetOperation(p, 27);
    } else {
        WirelessController_SetOperation(p, 2);
        p->managerReady = TRUE;
    }
    return 0;
}
