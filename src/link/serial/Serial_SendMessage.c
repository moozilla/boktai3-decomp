#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"
// Pushes a length-prefixed message into the send ring when it fits; returns the length or 0 or an error code
void Serial_EnterCriticalSection(void);
void Serial_LeaveCriticalSection(void);

s32 Serial_SendMessage(u8 *data, s32 length)
{
    s32 head, used, i;
    if (gSerialTransferStatus < 0)
        return gSerialTransferStatus;
    Serial_EnterCriticalSection();
    head = gSerialByteSendWrite;
    used = gSerialByteSendCount;
    Serial_LeaveCriticalSection();
    used++;
    used += length;
    if (used <= 63) {
        gSerialByteSendBuffer[head] = length;
        head = (head + 1) & 63;
        for (i = 0; i < length; i++) {
            gSerialByteSendBuffer[head] = *data++;
            head = (head + 1) & 63;
        }
        Serial_EnterCriticalSection();
        gSerialByteSendWrite = head;
        gSerialByteSendCount += length + 1;
        Serial_LeaveCriticalSection();
        return length;
    }
    return 0;
}
