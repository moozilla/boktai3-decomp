#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
void RfuManager_Update(int);
void RfuManager_SendData(int);
void Wireless_TryStartParentNiSend(struct Engine *);
void Wireless_PollParentNiSend(struct Engine *);
int Callback_InvokeActor(void *, void *);
extern void *gWirelessSessionOperationHandlers[];
void Wireless_UpdateParentNiSession(struct Engine *argument)
{
    struct Engine *p = argument;
    u8 *lost;
    while (gWirelessSessionState == 1)
        ;
    RfuManager_Update(0);
    lost = &p->lostSlots;
    if (*lost) {
        rfu_REQ_disconnect(*lost);
        rfu_waitREQComplete();
        *lost = 0;
    }
    {
        int mode = gRfuLinkStatus->parentChild;
        if (mode == 1) {
            gWirelessSessionState = mode;
            RfuManager_SendData(1);
        }
    }
    Wireless_TryStartParentNiSend(p);
    Wireless_PollParentNiSend(p);
    Callback_InvokeActor(p, gWirelessSessionOperationHandlers[p->operation]);
}
