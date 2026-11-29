#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

void Serial_DisableGlobalInterrupts(void);
void Serial_EnableGlobalInterrupts(void);

s32 SerialLink_QueueSendWord(u16 v)
{
    s32 r;
    Serial_DisableGlobalInterrupts();
    if (gSerialQueuedSendWord & SERIAL_WORD_FULL) {
        gSerialQueuedSendWord = v;
        r = 0;
    } else {
        r = -4;
    }
    Serial_EnableGlobalInterrupts();
    return r;
}
