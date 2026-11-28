#include "global.h"
#include "engine/ram.h"

void Serial_ResetMultiplayer(void);

void Serial_InitMultiplayer(void)
{
    gSerialTransferStatus = -1;
    Serial_ResetMultiplayer();
}
