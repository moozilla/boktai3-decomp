#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
int WirelessController_ConsumeAdvanceRequest(struct Engine *);
void WirelessController_ResetSession(struct Engine *);
void Wireless_SetStatus(int);
int sub_082238F0(int);
int Wireless_RequestDisconnect(struct Engine *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        sub_082238F0(p->disconnectMode);
    }
    return 0;
}