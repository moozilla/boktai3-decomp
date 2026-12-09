#include "global.h"
#include "engine/ram.h"
typedef struct EEPROMConfig {
    u32 unk_00;
    u16 size, waitcnt;
    u8 address_width;
} EEPROMConfig;
static const char EEPROM_V124[] = "EEPROM_V124";
const EEPROMConfig EEPROMConfig512 = {0x200, 0x40, 0x300, 6};
const EEPROMConfig EEPROMConfig8k = {0x2000, 0x400, 0x300, 14};
u32 Eeprom_SetCapacity(u16 x)
{
    u32 r = 0;
    if (x == 4)
        gEEPROMConfig = &EEPROMConfig512;
    else if (x == 0x40)
        gEEPROMConfig = &EEPROMConfig8k;
    else {
        gEEPROMConfig = &EEPROMConfig512;
        r = 1;
    }
    return r;
}
