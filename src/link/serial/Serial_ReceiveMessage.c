#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"
// Pops one length-prefixed message from the receive ring into a buffer; returns its length or 0 or an error code
void Serial_EnterCriticalSection(void);
void Serial_LeaveCriticalSection(void);

s32 Serial_ReceiveMessage(u8 *data)
{
    s32 tail, used, length, i;
    if (gSerialTransferStatus < 0)
        return gSerialTransferStatus;
    Serial_EnterCriticalSection();
    tail = gSerialByteReceiveRead;
    used = gSerialByteReceiveCount;
    Serial_LeaveCriticalSection();
    if (used > 0) {
        length = gSerialByteReceiveBuffer[tail];
        tail = (tail + 1) & 63;
        if (length > 63) {
            gSerialTransferStatus = -6;
            return -6;
        }
        if (length + 1 <= used) {
            for (i = 0; i < length; i++) {
                *data++ = gSerialByteReceiveBuffer[tail];
                tail = (tail + 1) & 63;
            }
            Serial_EnterCriticalSection();
            gSerialByteReceiveCount -= length + 1;
            gSerialByteReceiveRead = tail;
            Serial_LeaveCriticalSection();
            return length;
        }
    }
    return 0;
}
