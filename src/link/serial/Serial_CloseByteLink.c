#include "global.h"
#include "engine/ram.h"
// Disables timer polling or the receive interrupt according to the stored role; counterpart of Serial_OpenByteLink
void Serial_DisableTimer3Polling(void);
void Serial_DisableReceiveInterrupt(void);

s32 Serial_CloseByteLink(void)
{
    if (gSerialConnectionRole == 0)
        Serial_DisableTimer3Polling();
    else
        Serial_DisableReceiveInterrupt();
    return 0;
}
