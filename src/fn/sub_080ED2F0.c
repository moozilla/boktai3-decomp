#include "octopus.h"

s32 Octopus_Init(u8 *);

void Octopus_Destroy(u8 *);

void Octopus_Create(void)
{
    u8 *p = Heap_Alloc(0x63c);
    if (p != 0) {
        Memory_Clear(p, 0x63c);
        if (Octopus_Init(p) < 0) {
            Octopus_Destroy(p);
            Heap_Free(p);
        }
    }
}
