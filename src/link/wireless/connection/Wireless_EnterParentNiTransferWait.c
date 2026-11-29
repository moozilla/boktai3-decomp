#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
int Wireless_EnterParentNiTransferWait(struct Engine *p)
{
    u8 *pending = &p->operationEntered;
    if (*pending)
        *pending = 0;
    WirelessController_SetOperation(p, WIRELESS_OP_PARENT_NI_RECEIVE);
    *pending = 1;
    return 0;
}
