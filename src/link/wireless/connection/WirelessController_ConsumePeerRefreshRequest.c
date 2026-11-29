#include "global.h"
#include "link/wireless/wireless_controller.h"

u32 WirelessController_ConsumePeerRefreshRequest(WirelessController *p)
{
    if (p->refreshRequested) {
        p->refreshRequested = FALSE;
        return TRUE;
    }
    return FALSE;
}
