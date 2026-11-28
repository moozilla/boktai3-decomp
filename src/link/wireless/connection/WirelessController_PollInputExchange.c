#include "global.h"
#include "link/wireless/wireless_controller.h"

int WirelessPacketQueue_Pop(void *, void *);

int WirelessController_PollInputExchange(WirelessController *p)
{
    int result;
    u32 *key = &p->exchangeKey;

    if (WirelessPacketQueue_Pop(p->packetQueue, key)) {
        int i;
        u16 *input = p->exchangeInput;

        for (i = 0; i < 5; i++) {
            p->inputHistory[i] = input[i];
            p->inputChanges[i] ^= input[i];
        }
        result = 0;
    } else {
        result = -2;
    }
    p->inputUpdated = TRUE;
    return result;
}
