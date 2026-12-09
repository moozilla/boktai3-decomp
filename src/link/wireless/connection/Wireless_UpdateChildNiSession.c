#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void RfuManager_Update(int);
int Callback_InvokeActor(void *, void *);
extern void *gWirelessSessionOperationHandlers[];
int Wireless_ExchangeChildNiPacket(WirelessController *);
void Wireless_PollChildNiSend(WirelessController *);
int Wireless_UpdateChildNiSession(WirelessController *p)
{
    p->inputReady = 0;
    RfuManager_Update(0);
    rfu_getMasterSlave();
    Wireless_ExchangeChildNiPacket(p);
    Wireless_PollChildNiSend(p);
    Callback_InvokeActor(p, gWirelessSessionOperationHandlers[p->operation]);
}
