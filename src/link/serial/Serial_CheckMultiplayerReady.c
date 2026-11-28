#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void Serial_CheckMultiplayerReady(void)
{
    u32 status;
    gSerialConnectionRole = -1;
    gSerialTransferStatus = 0;
    status = REG_SIOCNT;
    if ((u16)(status & 0x88) != 8) {
        gSerialTransferStatus = -1;
    } else {
        if ((u16)(status & 4) == 0)
            gSerialConnectionRole = 0;
        else
            gSerialConnectionRole = -1;
        REG_SIOMLT_SEND = 0x4000;
    }
}
