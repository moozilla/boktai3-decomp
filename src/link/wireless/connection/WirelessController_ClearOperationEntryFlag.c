#include "global.h"
#include "link/wireless/wireless_controller.h"

u32 WirelessController_ClearOperationEntryFlag(WirelessController *p)
{
    if (p->operationEntered)
        p->operationEntered = 0;
}
