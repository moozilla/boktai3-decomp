#include "global.h"
#include "ui/books/forging_book.h"

/* Items 5, 10, 26, 32+5 and 32+15 are listed whether or not they were found. */
#define FORGING_BOOK_ALWAYS_KNOWN_LOW  0x04000400
#define FORGING_BOOK_ALWAYS_KNOWN_HIGH 0x8020

u32 ForgingBook_IsItemDiscovered(s32 item)
{
    u32 low = gGameState->flags720 | FORGING_BOOK_ALWAYS_KNOWN_LOW;
    u32 high = gGameState->flags724 | FORGING_BOOK_ALWAYS_KNOWN_HIGH;

    if (item <= 31)
        return low & (1 << item);
    return high & (1 << (item - 32));
}
