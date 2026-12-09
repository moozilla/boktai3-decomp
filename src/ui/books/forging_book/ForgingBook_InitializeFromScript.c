#include "global.h"
#include "ui/books/forging_book.h"
static u8 sForgingBookEntriesA[] = {0x1,  0x5,  0xA,  0xC,  0x13, 0x18, 0x1A, 0x22, 0x28, 0x2F,
                                    0x2,  0x6,  0xD,  0x11, 0x14, 0x1B, 0x1F, 0x23, 0x29, 0x7,
                                    0xE,  0x15, 0x1C, 0x24, 0x2A, 0x0,  0x3,  0x8,  0xB,  0xF,
                                    0x16, 0x19, 0x1D, 0x20, 0x25, 0x26, 0x2B, 0x2D, 0x4,  0x9,
                                    0x10, 0x12, 0x17, 0x1E, 0x21, 0x27, 0x2C, 0x2E, 0x30};
static u8 sForgingBookEntriesB[] = {
    0,    1,    2,    3,    4,    5,    6,    7,    8,    9,    0xA,  0xB,  0xC,
    0xD,  0xE,  0xF,  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19,
    0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
    0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0,    0,    0};
void ForgingBook_InitBackgrounds(struct ForgingBook *);
void ForgingBook_InitSprites(struct ForgingBook *);
s32 ForgingBook_RefreshCategory(struct ForgingBook *);
u32 TextWindow_Create(int, int, int, int);
void ScrollingDialogue_RequestShow(void);
void ScrollingDialogue_ClearScript(void);
void ScreenTransition_SendCommand(s32, s32, s32, s32, s32, s32, s32);
void Sound_PlaySong(u32);

s32 ForgingBook_InitializeFromScript(struct ForgingBook *book)
{
    s32 i, j;

    book->frame = 0;
    book->category = 0;
    book->unknownB62 = 0;
    book->fadeShift = 4;
    book->exiting = 0;
    book->selectedEntry = 0;
    book->unknownBE6 = 5;
    book->unknownBE7 = 1;
    for (i = 0; i <= 0x30; i++)
        book->entries[i] = sForgingBookEntriesA[i];
    for (j = 0, i = 0x31; i <= 0x60; i++, j++)
        book->entries[i] = sForgingBookEntriesB[j];
    ForgingBook_InitBackgrounds(book);
    ForgingBook_InitSprites(book);
    if (!Script_SeekToKeyword('n') || !(book->nameScript = Script_GetTextSourcePc()))
        return -1;
    if (!Script_SeekToKeyword('h') || !(book->helpScript = Script_GetTextSourcePc()))
        return -1;
    if (!Script_SeekToKeyword('N') || !(book->itemNameScript = Script_GetTextSourcePc()))
        return -1;
    book->exitScript = Script_GetKeywordValue('e', 0);
    book->textWindow = TextWindow_Create(1, 16, 29, 4);
    ScrollingDialogue_RequestShow();
    ScrollingDialogue_ClearScript();
    ForgingBook_RefreshCategory(book);
    ScreenTransition_SendCommand(0, book->fadeShift, 4, 4, 4, 0xffff, 0);
    Sound_PlaySong(280);
    return 0;
}
