// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "ram.h"
#include "serial.h"
static inline void CopyQueued(u16 *out)
{
    u16 *q = gSerialPacketQueue[0];
    out[0] = q[gSerialPacketReadIndex * 4];
    out[1] = *(gSerialPacketReadIndex * 4 + &gSerialPacketQueue[0][1]);
    out[2] = *(gSerialPacketReadIndex * 4 + &gSerialPacketQueue[0][2]);
    out[3] = *(gSerialPacketReadIndex * 4 + &gSerialPacketQueue[0][3]);
}
static inline void QueuePacket(u16 *in, u32 pos)
{
    u16 *q = gSerialPacketQueue[0];
    q[pos * 4] = in[0];
    *(pos * 4 + &gSerialPacketQueue[0][1]) = in[1];
    *(pos * 4 + &gSerialPacketQueue[0][2]) = in[2];
    *(pos * 4 + &gSerialPacketQueue[0][3]) = in[3];
}
static inline u32 NextCursor(u32 index)
{
    return (index + 1) & 3;
}
static inline u32 NormalizePacketIndex(u32 index)
{
    if (index >= 4)
        return (u8)index & 3;
    return index;
}
static inline void AdvanceSend(void)
{
    if (gSerialActiveSendWord & 0x4000) {
        gSerialActiveSendWord = gSerialQueuedSendWord;
        gSerialQueuedSendWord = 0x4000;
    }
}
void Serial_ServiceInterrupt(void)
{
    u32 control;
    *((volatile u16 *)0x04000120);
    gSerialTransferStatus = 0;
    control = *((volatile u16 *)0x04000128);
    if ((control & 0x40) || ((control & 0xb0) == 0x80))
        gSerialTransferStatus = -2;
    else {
        u32 bits = 0;
        u16 *receive = &gSerialReceivePackets[(1 - gSerialReceiveIndex) * 4];
        u16 *latest = &gSerialLatestPackets[(1 - gSerialLatestPacketIndex) * 4];
        u32 word = *((volatile u16 *)0x04000120);
        register u32 first asm("r8") = word;
        latest[0] = word;
        if (!(word & 0x8000))
            bits = word;
        word = *((volatile u16 *)0x04000122);
        latest[1] = word;
        if (!(word & 0x8000))
            bits |= word;
        word = *((volatile u16 *)0x04000124);
        latest[2] = word;
        if (!(word & 0x8000))
            bits |= word;
        word = *((volatile u16 *)0x04000126);
        latest[3] = word;
        if (!(word & 0x8000))
            bits |= word;
        if (!(bits & 0x4000)) {
            if (gSerialReceivePending) {
                u32 pos = (gSerialPacketReadIndex + gSerialQueuedPacketCount) & 3;
                pos = NormalizePacketIndex(pos);
                gSerialPacketQueue[0][pos * 4] = first;
                *((pos * 4) + (&gSerialPacketQueue[0][1])) = latest[1];
                *((pos * 4) + (&gSerialPacketQueue[0][2])) = latest[2];
                *((pos * 4) + (&gSerialPacketQueue[0][3])) = latest[3];
                ++gSerialQueuedPacketCount;
                gSerialActiveSendWord = 0x4000;
            } else {
                if (gSerialQueuedPacketCount) {
                    u16 count[1];
                    CopyQueued(receive);
                    gSerialPacketReadIndex = NextCursor(gSerialPacketReadIndex);
                    count[0] = gSerialQueuedPacketCount;
                    --gSerialQueuedPacketCount;
                    {
                        register u32 read asm("r1") = gSerialPacketReadIndex;
                        QueuePacket(latest, (read + gSerialQueuedPacketCount) & 3);
                    }
                    gSerialQueuedPacketCount = count[0];
                } else {
                    receive[0] = first;
                    receive[1] = latest[1];
                    receive[2] = latest[2];
                    receive[3] = latest[3];
                }
                gSerialActiveSendWord = gSerialQueuedSendWord;
                gSerialQueuedSendWord = 0x4000;
                gSerialReceiveIndex = 1 - gSerialReceiveIndex;
                gSerialReceivePending = 1;
            }
        } else if ((!gSerialReceivePending) && gSerialQueuedPacketCount) {
            CopyQueued(receive);
            gSerialPacketReadIndex = NextCursor(gSerialPacketReadIndex);
            --gSerialQueuedPacketCount;
            AdvanceSend();
            gSerialReceiveIndex = 1 - gSerialReceiveIndex;
            gSerialReceivePending = 1;
        } else
            AdvanceSend();
        *((volatile u16 *)0x0400012A) = gSerialActiveSendWord;
        gSerialConnectionRole = ((*((volatile u16 *)0x04000128)) >> 4) & 3;
        gSerialLatestPacketIndex = 1 - gSerialLatestPacketIndex;
    }
    *((volatile u16 *)0x03007FF8) = 0x80;
}
