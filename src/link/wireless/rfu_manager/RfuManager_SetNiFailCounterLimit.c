#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Sets the NI failure counter limit unless NI slots are busy; librfu setNIFailCounterLimit
#define G (&gRfuLinkManager)
struct RfuLinkManager;
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);

u8 RfuManager_SetNiFailCounterLimit(u16 limit)
{
    if (gRfuLinkStatus->sendSlotNIFlag | gRfuLinkStatus->recvSlotNIFlag) {
        G->event.words.code = 6;
        RfuManager_NotifyEvent(0xf3, 1);
        return 6;
    }
    G->NI_failCounter_limit = limit;
    return 0;
}
