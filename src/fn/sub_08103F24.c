#include "global.h"
#include "named_object.h"

u8 *sub_08103F24(u8 *p)
{
    if (gNamedObjectManager == 0)
        return 0;
    return p + 0x10c;
}
