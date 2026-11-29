#ifndef GUARD_LINK_WIRELESS_PACKET_QUEUE_H
#define GUARD_LINK_WIRELESS_PACKET_QUEUE_H

#include "global.h"

#define WIRELESS_PACKET_SIZE        16
#define WIRELESS_PACKET_QUEUE_SLOTS 32

/* Ring of fixed-size packets; empty also separates a drained ring from a full one. */
struct WirelessPacketQueue {
    u8 empty, readIndex, writeIndex, count;
    u8 packets[WIRELESS_PACKET_QUEUE_SLOTS][WIRELESS_PACKET_SIZE];
};

void Wireless_InitPacketQueue(struct WirelessPacketQueue *queue);
s32 Wireless_EnqueuePacket(struct WirelessPacketQueue *queue, const void *packet);
u32 WirelessPacketQueue_Pop(struct WirelessPacketQueue *queue, void *packet);

#endif
