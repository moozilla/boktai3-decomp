#include "global.h"
#include "ui/books/forging_book.h"
// Sets the item bit in discoveredAccessories read by ForgingBook_IsItemDiscoveryRecorded

void ForgingBook_RecordItemDiscovery(s32 bit)
{
    if (bit <= 31)
        gGameState->discoveredAccessories[0] |= 1 << bit;
    else
        gGameState->discoveredAccessories[1] |= 1 << (bit - 32);
}
