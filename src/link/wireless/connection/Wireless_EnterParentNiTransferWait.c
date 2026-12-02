#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
int Wireless_EnterParentNiTransferWait(WirelessController *p)
{
    if (p->operationEntered)
        p->operationEntered = 0;
    WirelessController_SetOperation(p, WIRELESS_OP_NI_RECEIVE);
    return 0;
}
