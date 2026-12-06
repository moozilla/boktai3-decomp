#include "global.h"
#include "ui/books/collection_book.h"
s32 CollectionBook_InitializeFromScript(struct CollectionBook *, u32);
s32 CollectionBook_UpdateMenu(struct CollectionBook *);
u32 CollectionBook_OnTaskDestroy(struct CollectionBook *);

void *CollectionBook_CreateFromScript(u32 arg)
{
    struct CollectionBook *book = Task_Create(8, sizeof(struct CollectionBook));

    if (book) {
        Task_SetCallbacks(book, CollectionBook_UpdateMenu, CollectionBook_OnTaskDestroy);
        if (CollectionBook_InitializeFromScript(book, arg) < 0) {
            Task_Kill(book);
            return 0;
        }
    }
    return book;
}
