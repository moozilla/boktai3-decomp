#include "global.h"
// Allocates up to 0x1FF8 bytes filled with 0xABCD and writes them to a save block with retries (erase or test pattern)
extern void *Heap_Alloc(s32 size);
extern void Heap_Free(void *p);
extern void Save_WriteBlockWithRetries(u16 block, void *data, s32 size);

bool8 Save_FillBlockWithPattern(u16 block, s32 size)
{
    u16 *buf;
    s32 i;
    if (size > 0x1ff8)
        size = 0x1ff8;
    size &= ~3;
    buf = Heap_Alloc(size);
    if (buf == NULL)
        return FALSE;
    for (i = 0; i < size >> 1; i++)
        buf[i] = 0xabcd;
    Save_WriteBlockWithRetries(block, buf, size);
    Heap_Free(buf);
    return TRUE;
}
