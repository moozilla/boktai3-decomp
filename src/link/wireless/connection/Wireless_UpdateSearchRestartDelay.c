#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
static inline void setOperation(struct Engine *p, int op, int zero)
{
    p->operationStage = zero;
    p->operation = op;
    p->operationFrame = zero;
    p->operationEntered = 1;
}
void Sound_PlaySong(int);
void InterruptsAndVideo_WaitFrames(int);
int Wireless_BeginParentNiSession(struct Engine *);
int sub_082238F0(int);
void WirelessController_ResetPeerExchange(struct Engine *);
int Wireless_UpdateSearchRestartDelay(struct Engine *p)
{
    if (p->operationEntered) {
        p->operationEntered = 0;
        Sound_PlaySong(222);
    }
    if (p->operationFrame > 89) {
        WirelessController_ResetPeerExchange(p);
        {
            int active = p->isParent;
            if (active)
                setOperation(p, WIRELESS_OP_PEER_HANDSHAKE, 0);
            else
                setOperation(p, WIRELESS_OP_START_PARENT_SEARCH, active);
        }
    }
}
