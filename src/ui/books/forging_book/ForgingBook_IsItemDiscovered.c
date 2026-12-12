#include "global.h"
#include "ui/books/forging_book.h"

/* Colonel Helm, Forte Mantle, Tomahawk Arm and Blues Leg are always listed. */
#define FORGING_BOOK_ALWAYS_KNOWN_LOW  0x04000400
#define FORGING_BOOK_ALWAYS_KNOWN_HIGH 0x8020

u32 ForgingBook_IsItemDiscovered(s32 item)
{
    u32 low = gGameState->discoveredAccessories[0] | FORGING_BOOK_ALWAYS_KNOWN_LOW;
    u32 high = gGameState->discoveredAccessories[1] | FORGING_BOOK_ALWAYS_KNOWN_HIGH;

    if (item <= 31)
        return low & (1 << item);
    return high & (1 << (item - 32));
}
