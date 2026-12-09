#include "global.h"
struct T {
    u32 a, b, c;
};
extern const struct T Hresvelgr_UpdateTableInit;
void Hresvelgr_CopyUpdateTable(void)
{
    struct T t = Hresvelgr_UpdateTableInit;
}
