#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void RfuManager_StartConfiguration(void *);
int WirelessController_StartConfiguredLink(WirelessController *p)
{
    if (p->operationEntered)
        p->operationEntered = 0;
    if (p->operationFrame > 59) {
        RfuManager_StartConfiguration(p->rfuConfig);
        gWirelessSessionState = 0;
        WirelessController_SetOperation(p, WIRELESS_OP_IDLE);
    }
    return 0;
}
