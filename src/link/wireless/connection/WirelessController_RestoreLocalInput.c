#include "global.h"
#include "link/wireless/wireless_controller.h"

int WirelessController_RestoreLocalInput(WirelessController *p)
{
    if (p->pendingInput & 0x4000) {
        p->pendingInput = p->localInput;
        return 0;
    }
    return -1;
}
