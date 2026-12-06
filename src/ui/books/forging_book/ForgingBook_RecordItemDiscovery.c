#include "global.h"
#include "ui/books/forging_book.h"
// Sets the item bit in flags720/724 read by ForgingBook_IsItemDiscoveryRecorded

void ForgingBook_RecordItemDiscovery(s32 bit)
{
    if (bit <= 31)
        gGameState->flags720 |= 1 << bit;
    else
        gGameState->flags724 |= 1 << (bit - 32);
}
