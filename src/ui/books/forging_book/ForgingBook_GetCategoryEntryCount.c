#include "global.h"
#include "ui/books/forging_book.h"

static const u32 sForgingBookCategoryEntryCounts[] = {0xA, 0x9, 0x6,  0xD, 0xA,
                                                      0x1, 0xB, 0x10, 0xB, 0xA};

s32 ForgingBook_GetCategoryEntryCount(s32 category)
{
    return sForgingBookCategoryEntryCounts[category];
}
