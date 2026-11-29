#include "global.h"
#include "gba/gba.h"
#include "link/wireless/packet_queue.h"

void Wireless_InitPacketQueue(struct WirelessPacketQueue *queue)
{
    CpuFill32(0, queue, sizeof(*queue));
    queue->empty = TRUE;
}
