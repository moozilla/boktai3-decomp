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
int Wireless_UpdateParentSearchDelay(struct Engine *p)
{
    if (p->operationEntered)
        p->operationEntered = 0;
    if (p->operationFrame > 120)
        WirelessController_SetOperation(p, WIRELESS_OP_SELECT_PARENT);
}
