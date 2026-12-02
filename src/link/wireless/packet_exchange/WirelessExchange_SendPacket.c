#include "link/wireless/wireless_trade_menu.h"

int Wireless_QueueNiPacket(u8 *);

int WirelessExchange_SendPacket(struct WirelessGameExchange *exchange, int type, const u32 *words,
                                int wordCount)
{
    struct WirelessGameNiPacket *packet = &exchange->sendPacket;
    u32 *dst;
    int r;
    if (exchange->pendingPacket && packet->type)
        return -1;
    packet->type = type;
    if (wordCount > 0) {
        dst = packet->payload;
        do {
            *dst++ = *words++;
        } while (--wordCount);
    }
    r = Wireless_QueueNiPacket((u8 *)packet);
    if (r < 0 && packet->type)
        exchange->pendingPacket = 1;
    return r;
}
