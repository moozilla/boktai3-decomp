#include "global.h"
#include "link/serial/serial.h"
// Returns the counter incremented by the receive interrupt handler

s32 Serial_GetPeer0InterruptCount(void)
{
    return gSerialPeer0Interrupts;
}
