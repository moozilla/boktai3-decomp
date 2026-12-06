#include "global.h"
#include "ui/books/collection_book.h"
void CollectionBook_SetupPageBackground(struct CollectionBook *);
void CollectionBook_RefreshCollectedEntryVisibility(struct CollectionBook *);
void CollectionBook_UpdateSelectionCursor(struct CollectionBook *);
void CollectionBook_RefreshCompletionDigits(struct CollectionBook *);
void CollectionBook_RefreshPageHeading(struct CollectionBook *);
void CollectionBook_UpdateTrackedEntryMarker(struct CollectionBook *);
void CollectionBook_RefreshEntryDescription(struct CollectionBook *);

u32 CollectionBook_RefreshPage(struct CollectionBook *book)
{
    CollectionBook_SetupPageBackground(book);
    CollectionBook_RefreshCollectedEntryVisibility(book);
    CollectionBook_UpdateSelectionCursor(book);
    CollectionBook_RefreshCompletionDigits(book);
    CollectionBook_RefreshPageHeading(book);
    CollectionBook_UpdateTrackedEntryMarker(book);
    CollectionBook_RefreshEntryDescription(book);
    return 0;
}
