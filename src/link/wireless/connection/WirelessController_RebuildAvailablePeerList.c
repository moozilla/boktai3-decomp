#include "global.h"
#include "debug.h"
#include "lib/rfu/rfu_compat.h"
#include "link/wireless/wireless_controller.h"

void WirelessController_RebuildAvailablePeerList(WirelessController *p)
{
    int i;
    int left, right;

    p->availablePeerCount = 0;
    for (i = 0; i < gRfuLinkStatus->findParentCount; i++) {
        if (((p->availableSlots >> i) & 1) && gRfuLinkStatus->partner[i].slot <= 3) {
            p->availablePeerIndices[p->availablePeerCount] = i;
            p->availablePeerCount++;
        }
    }
    left = p->peerScroll - 2;
    right = p->peerScroll + 3;
    if (left < 0) {
        for (i = left; i < 0; i++)
            DEBUG_PRINT();
    }
    for (i = left < 0 ? 0 : left; i < (right > 8 ? 8 : right); i++)
        DEBUG_PRINT();
    if (right > 7) {
        for (; i < right; i++)
            DEBUG_PRINT();
    }
}
