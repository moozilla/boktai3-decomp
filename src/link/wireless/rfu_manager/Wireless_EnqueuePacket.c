#include "global.h"
#include "gba/gba.h"
#include "link/wireless/packet_queue.h"

s32 Wireless_EnqueuePacket(struct WirelessPacketQueue *queue, const void *packet)
{
    if (!queue->empty && queue->readIndex == queue->writeIndex)
        return 1;
    CpuCopy32(packet, queue->packets[queue->writeIndex], WIRELESS_PACKET_SIZE);
    queue->count++;
    queue->writeIndex = (queue->writeIndex + 1) & (WIRELESS_PACKET_QUEUE_SLOTS - 1);
    queue->empty = FALSE;
#ifdef UBFIX
    return 0; // the ROM falls off the end and returns whatever CpuSet left in r0
#endif
}
