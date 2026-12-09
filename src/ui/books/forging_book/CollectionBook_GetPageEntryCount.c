#include "global.h"
#include "ui/books/collection_book.h"
extern const u32 gCollectionBookPageEntryCounts[];

u32 CollectionBook_GetPageEntryCount(u32 page)
{
    return gCollectionBookPageEntryCounts[page];
}
