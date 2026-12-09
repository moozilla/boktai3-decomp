#include "global.h"
struct T {
    u32 a, b, c;
};
static const struct T sHresvelgrUpdateTableInit = {0xC, 6, 4};
void Hresvelgr_CopyUpdateTable(void)
{
    struct T t = sHresvelgrUpdateTableInit;
}
