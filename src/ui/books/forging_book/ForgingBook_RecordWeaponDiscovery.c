#include "global.h"
#include "ui/books/forging_book.h"
// Sets the weapon bit in flags72C/730; non-script form of ForgingBook_RecordWeaponDiscoveryFromScript

void ForgingBook_RecordWeaponDiscovery(s32 bit)
{
    if (bit <= 31)
        gGameState->flags72C |= 1 << bit;
    else
        gGameState->flags730 |= 1 << (bit - 32);
}
