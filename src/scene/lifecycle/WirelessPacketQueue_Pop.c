#include "global.h"
#include "gba/gba.h"
struct WirelessPacketQueue {
    u8 empty, readIndex, writeIndex, count;
    u8 packets[32][16];
};
u32 WirelessPacketQueue_Pop(struct WirelessPacketQueue *queue, void *out)
{
    if (queue->empty)
        return 0;
    REG_IME = 0;
    CpuCopy32(queue->packets[queue->readIndex], out, 16);
    CpuFill32(0, queue->packets[queue->readIndex], 16);
    queue->count--;
    queue->readIndex = (queue->readIndex + 1) & 31;
    if (queue->readIndex == queue->writeIndex)
        queue->empty = 1;
    REG_IME = 1;
    return 1;
}
