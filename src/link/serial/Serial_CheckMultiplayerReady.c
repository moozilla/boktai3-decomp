#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
#include "link/serial/serial.h"

void Serial_CheckMultiplayerReady(void)
{
    u32 status;
    gSerialConnectionRole = -1;
    gSerialTransferStatus = 0;
    // concession-ok(literal-local): samples the live SIO hardware state once, not a constant
    status = REG_SIOCNT;
    if ((u16)(status & (SIO_MULTI_BUSY | SIO_MULTI_SD)) != SIO_MULTI_SD) {
        gSerialTransferStatus = SERIAL_ERROR_NOT_READY;
    } else {
        if ((u16)(status & SIO_MULTI_SI) == 0)
            gSerialConnectionRole = 0;
        else
            gSerialConnectionRole = -1;
        REG_SIOMLT_SEND = SERIAL_WORD_FULL;
    }
}
