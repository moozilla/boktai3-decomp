#include "global.h"

struct Heap {
    u32 a, b, c;
};
extern struct Heap gHeap;

void Heap_Initialize(void)
{
    gHeap.a = 0;
    gHeap.b = 0;
    gHeap.c = (0x0201F400 - (u32)&gHeap) | 0x80000000;
}
