#include "global.h"
#include "link/wireless/wireless_controller.h"

u32 WirelessController_ConsumeAdvanceRequest(WirelessController *p)
{
    if (p->operationStage) {
        p->operationStage = 0;
        return TRUE;
    }
    return FALSE;
}
