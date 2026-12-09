#include "global.h"
#include "ui/books/forging_book.h"

extern u32 gForgingBookCategoryEntryCounts[];

s32 ForgingBook_GetCategoryEntryCount(s32 category)
{
    return gForgingBookCategoryEntryCounts[category];
}
