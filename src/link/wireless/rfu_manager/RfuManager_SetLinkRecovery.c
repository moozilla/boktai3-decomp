#include "global.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/rfu_manager.h"
// Enables or disables link recovery with a period and refuses disabling while recovery is active; librfu setLinkRecovery
#define G (&gRfuLinkManager)
struct RfuLinkManager;
void RfuManager_NotifyEvent(u8, u8);
void RfuManager_DisconnectAndWait(u8);

u8 RfuManager_SetLinkRecovery(u8 enable, u16 period)
{
    u16 ime;
    if (G->linkRecovery_enable && enable == 0 && G->linkRecoveryTimer.active)
        return 5;
    ime = REG_IME;
    REG_IME = 0;
    G->linkRecovery_enable = enable;
    G->linkRecoveryTimer.count_max = period;
    REG_IME = ime;
    return 0;
}
