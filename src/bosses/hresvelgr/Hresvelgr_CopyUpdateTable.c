#include "global.h"
struct T {
    u32 a, b, c;
};
extern const struct T gHresvelgrUpdateTableInit;
void Hresvelgr_CopyUpdateTable(void)
{
    struct T t = gHresvelgrUpdateTableInit;
}
