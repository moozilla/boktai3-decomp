#include "global.h"
#include "link/serial/serial.h"
// True when the multiplayer word latched by the receive interrupt is not 0xFFFF

bool32 Serial_HasPeer0Word(void)
{
    if (gSerialMultiplayer0Word != 0xffff)
        return TRUE;
    return FALSE;
}
