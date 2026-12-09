#include "global.h"
#include "engine/ram.h"
extern const u8 EEPROMConfig512[], EEPROMConfig8k[];
u32 Eeprom_SetCapacity(u16 x)
{
    u32 r = 0;
    if (x == 4)
        gEEPROMConfig = EEPROMConfig512;
    else if (x == 0x40)
        gEEPROMConfig = EEPROMConfig8k;
    else {
        gEEPROMConfig = EEPROMConfig512;
        r = 1;
    }
    return r;
}
