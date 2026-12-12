#include "global.h"
#include "link/wireless/wireless_controller.h"
void Memory_Clear(void *, int);
#include "lib/rfu/rfu_compat.h"
#include "engine/ram.h"
#include "engine/input.h"
void WirelessController_RebuildAvailablePeerList(struct Engine *);
int RfuManager_StartChildConnect(int, int);
int Wireless_SelectParentFromInput(struct Engine *p)
{
    if (p->operationEntered)
        p->operationEntered = 0;
    WirelessController_RebuildAvailablePeerList(p);
    if (p->availablePeerCount) {
        int old = p->peerScroll;
        if (gPadState[0].pressed & DPAD_UP)
            p->peerScroll--;
        else if (gPadState[0].pressed & DPAD_DOWN)
            p->peerScroll++;
        if (old != p->peerScroll) {
            if (p->peerScroll > 7)
                p->peerScroll = 7;
            else if (p->peerScroll < 0)
                p->peerScroll = 0;
        }
        {
            int index = p->peerScroll;
            int n = p->availablePeerCount;
            if ((gPadState[0].pressed & A_BUTTON) && index < n) {
                int parent = p->availablePeerIndices[index];
                if (!(u8)RfuManager_StartChildConnect(gRfuLinkStatus->partner[parent].id, 0)) {
                    WirelessController_SetOperation(p, WIRELESS_OP_DISCONNECT_TIMEOUT);
                    return 0;
                }
            }
        }
    }
}
