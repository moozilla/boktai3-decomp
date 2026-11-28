#include "global.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

void Serial_CheckMultiplayerReady(void);
void Serial_EnableInterrupt(void);

s32 Serial_DetectRoleAndEnableInterrupt(void)
{
    s32 r;
    Serial_CheckMultiplayerReady();
    r = gSerialTransferStatus;
    if (r >= 0) {
        if (gSerialConnectionRole != 0) {
            Serial_EnableInterrupt();
            r = 1;
        } else {
            Serial_EnableInterrupt();
            r = 0;
        }
    }
    return r;
}
