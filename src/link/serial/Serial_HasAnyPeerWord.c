#include "global.h"
#include "link/serial/serial.h"
// True when either latched multiplayer word is not 0xFFFF

bool32 Serial_HasAnyPeerWord(void)
{
    if ((gSerialMultiplayer0Word | gSerialMultiplayer1Word) != 0xffff)
        return TRUE;
    return FALSE;
}
