#include "global.h"
#include "link/serial/serial.h"
// Returns the counter incremented by the timer 3 handler

s32 Serial_GetPeer1InterruptCount(void)
{
    return gSerialPeer1Interrupts;
}
