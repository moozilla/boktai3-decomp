#include "global.h"
#include "link/wireless/wireless_controller.h"

void RfuManager_RequestStopMode(void);
u32 Wireless_RequestAdapterStop(WirelessController *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        RfuManager_RequestStopMode();
    }
    return 0;
}
