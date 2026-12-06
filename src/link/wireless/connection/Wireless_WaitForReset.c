#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
int WirelessController_ConsumeAdvanceRequest(struct Engine *);
void WirelessController_ResetSession(struct Engine *);
void Wireless_SetStatus(int);
int RfuManager_Stop(int);
int Wireless_WaitForReset(struct Engine *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        p->refreshRequested = 0;
        p->operationStage = 0;
    }
    if (WirelessController_ConsumeAdvanceRequest(p))
        WirelessController_ResetSession(p);
    return 0;
}