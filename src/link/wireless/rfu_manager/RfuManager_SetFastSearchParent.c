#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Sets the fast parent search flag unless a parent search is running; librfu setFastSearchParent
#define G (&gRfuLinkManager)
struct RfuLinkManager;
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);

u8 RfuManager_SetFastSearchParent(u8 enable)
{
    if (G->state == 9 || G->state == 10 || G->state == 11) {
        G->event.words.code = 7;
        RfuManager_NotifyEvent(0xf3, 1);
        return 7;
    }
    if (enable)
        G->fastSearchParent_flag = 1;
    else
        G->fastSearchParent_flag = 0;
    return 0;
}
