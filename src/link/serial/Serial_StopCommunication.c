#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

void Serial_ResetTransferHardware(void);

u32 Serial_StopCommunication(void)
{
    if (gSerialConnectionRole == 0)
        Serial_ResetTransferHardware();
    else
        Serial_ResetTransferHardware();
    if (gSerialInitialized == 1)
        gSerialInitialized = 0;
    return 0;
}
