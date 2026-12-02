#include "global.h"
#include "engine/ram.h"
#include "link/wireless/wireless_controller.h"

u16 Wireless_GetLocalSessionId(void)
{
    return gWirelessController ? gWirelessController->gameId : 0;
}
