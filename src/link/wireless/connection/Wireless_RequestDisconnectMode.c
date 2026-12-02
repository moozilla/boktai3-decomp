#include "global.h"
#include "link/wireless/wireless_controller.h"
#include "engine/ram.h"
void Wireless_RequestDisconnectMode(void)
{
    WirelessController *p = gWirelessController;
    if (p) {
        p->disconnectMode = 1;
        WirelessController_SetOperation(p, WIRELESS_OP_REQUEST_DISCONNECT);
    }
}
