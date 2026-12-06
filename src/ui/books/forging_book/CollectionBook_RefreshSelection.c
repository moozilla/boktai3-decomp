#include "global.h"
#include "ui/books/collection_book.h"
// Refreshes cursor; completion digits and entry description after a collection-book move
void CollectionBook_UpdateSelectionCursor(struct CollectionBook *);
void CollectionBook_RefreshCompletionDigits(struct CollectionBook *);
void CollectionBook_RefreshEntryDescription(struct CollectionBook *);

u32 CollectionBook_RefreshSelection(struct CollectionBook *book)
{
    CollectionBook_UpdateSelectionCursor(book);
    CollectionBook_RefreshCompletionDigits(book);
    CollectionBook_RefreshEntryDescription(book);
    return 0;
}
