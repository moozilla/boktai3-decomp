#include "global.h"
#include "link/serial/serial.h"
// True when the multiplayer word latched by the timer 3 handler is not 0xFFFF

bool32 Serial_HasPeer1Word(void)
{
    if (gSerialMultiplayer1Word != 0xffff)
        return TRUE;
    return FALSE;
}
