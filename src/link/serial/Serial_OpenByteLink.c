#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"
// Clears the byte rings and counters and probes the connection then enables timer polling (role 0) or the receive interrupt; returns role or error

void Serial_ProbeConnection(void);
void Serial_EnableReceiveInterrupt(void);
void Serial_EnableTimer3Polling(void);

s32 Serial_OpenByteLink(void)
{
    s32 i;
    gSerialByteReceiveWrite = gSerialByteReceiveRead = 0;
    gSerialByteSendWrite = gSerialByteSendRead = 0;
    gSerialByteReceiveCount = 0;
    gSerialByteSendCount = 0;
    for (i = 0; i <= 0x3F; i++) {
        gSerialByteReceiveBuffer[i] = 0;
        gSerialByteSendBuffer[i] = 0;
    }
    gSerialTransferStatus = 0;
    gSerialConnectionRole = -1;
    gSerialPeer1Interrupts = gSerialPeer0Interrupts = 0;
    Serial_ProbeConnection();
    if ((u32)gSerialTransferStatus >> 31) /* negative: error code */
        return gSerialTransferStatus;
    if (gSerialConnectionRole == 0) {
        Serial_EnableTimer3Polling();
        return 0;
    }
    Serial_EnableReceiveInterrupt();
    return 1;
}
