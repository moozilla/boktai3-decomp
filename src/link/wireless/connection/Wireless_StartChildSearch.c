#include "global.h"
#include "link/wireless/wireless_controller.h"
#include "lib/rfu/rfu_compat.h"

int RfuManager_StartConnect(int, int, int, const u16 *);
extern const u16 gWirelessAcceptedSerialNos[];

int Wireless_StartChildSearch(WirelessController *p)
{
    u8 status;
    if (p->operationEntered) {
        int i;
        p->operationEntered = 0;
        for (i = 0; i <= 3; i++)
            rfu_setRecvBuffer(TYPE_NI, i, p->exchangeWork, 4);
    }
    status = RfuManager_StartConnect(1, 0, 600, gWirelessAcceptedSerialNos);
    if (status) {
        WirelessController_SetOperation(p, WIRELESS_OP_WAIT_FOR_RESET);
        return -1;
    }
    WirelessController_SetOperation(p, WIRELESS_OP_PEER_HANDSHAKE);
}
