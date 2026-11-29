#include "global.h"
#include "gba/gba.h"
#include "link/wireless/packet_queue.h"
u32 WirelessPacketQueue_Pop(struct WirelessPacketQueue *queue, void *packet)
{
    if (queue->empty)
        return 0;
    REG_IME = 0;
    CpuCopy32(queue->packets[queue->readIndex], packet, WIRELESS_PACKET_SIZE);
    CpuFill32(0, queue->packets[queue->readIndex], WIRELESS_PACKET_SIZE);
    queue->count--;
    queue->readIndex = (queue->readIndex + 1) & (WIRELESS_PACKET_QUEUE_SLOTS - 1);
    if (queue->readIndex == queue->writeIndex)
        queue->empty = 1;
    REG_IME = 1;
    return 1;
}
