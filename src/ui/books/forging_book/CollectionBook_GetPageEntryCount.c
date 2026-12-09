#include "global.h"
#include "ui/books/collection_book.h"
static const u32 sCollectionBookPageEntryCounts[] = {0xA, 0x1};

u32 CollectionBook_GetPageEntryCount(u32 page)
{
    return sCollectionBookPageEntryCounts[page];
}
