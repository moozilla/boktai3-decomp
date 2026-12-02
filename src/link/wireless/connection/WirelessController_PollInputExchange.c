#include "global.h"
#include "link/wireless/wireless_controller.h"

int WirelessController_PollInputExchange(WirelessController *p)
{
    int result;
    struct WirelessInputExchange *exchange = &p->exchange;

    if (WirelessPacketQueue_Pop(&p->packetQueue, exchange)) {
        int i;

        for (i = 0; i < 5; i++) {
            p->inputHistory[i] = exchange->inputs[i];
            p->inputChanges[i] ^= exchange->inputs[i];
        }
        result = 0;
    } else {
        result = -2;
    }
    p->inputUpdated = TRUE;
    return result;
}
