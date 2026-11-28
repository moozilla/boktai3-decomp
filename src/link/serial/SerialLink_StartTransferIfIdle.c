#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

void Serial_StartTransfer(void);

void SerialLink_StartTransferIfIdle(void)
{
    s32 v = gSerialTransferStatus;
    if (v >= 0 || v <= -3) {
        if (v == 0)
            Serial_StartTransfer();
    }
}
