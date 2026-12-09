#include "global.h"

extern u32 _impure_ptr;

u32 __errno(void)
{
    return _impure_ptr;
}
