#include "global.h"
#include "engine/heap_memory.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_ResetPeerExchange(WirelessController *p)
{
    p->unknown1E = 0;
    p->niFlags = 0;
    p->lostSlots = 0;
    p->sendReady = 0;
    p->adapterDelay = 0;
    p->resetRequested = 0;
    p->receivedInput = 0;
    p->disconnectMode = 0;
    Memory_Clear(&p->roster, sizeof(p->roster));
}
