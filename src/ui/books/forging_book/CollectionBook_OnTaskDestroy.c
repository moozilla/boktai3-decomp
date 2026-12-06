#include "global.h"
#include "ui/books/collection_book.h"
// Destroy callback paired with CollectionBook_UpdateMenu: releases graphics and finalizes state
void CollectionBook_ReleaseGraphics(struct CollectionBook *);
u32 CollectionBook_FinalizeState(struct CollectionBook *);

u32 CollectionBook_OnTaskDestroy(struct CollectionBook *book)
{
    CollectionBook_ReleaseGraphics(book);
    return CollectionBook_FinalizeState(book);
}
