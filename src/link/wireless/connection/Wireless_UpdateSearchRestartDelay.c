#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void Sound_PlaySong(int);
void InterruptsAndVideo_WaitFrames(int);
int Wireless_BeginParentNiSession(struct Engine *);
int RfuManager_Stop(int);
void WirelessController_ResetPeerExchange(struct Engine *);
int Wireless_UpdateSearchRestartDelay(struct Engine *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        Sound_PlaySong(222);
    }
    if (p->operationFrame > 89) {
        WirelessController_ResetPeerExchange(p);
        if (p->isParent)
            WirelessController_SetOperation(p, WIRELESS_OP_PEER_HANDSHAKE);
        else
            WirelessController_SetOperation(p, WIRELESS_OP_START_PARENT_SEARCH);
    }
}
