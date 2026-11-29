#include "objects/bouncing_bombs/bouncing_object.h"
/* BouncingBomb_IsActive: Returns true for a nonnull object with a nonnegative slot index and nonzero timer whose state is not 2 */
u32 BouncingBomb_IsActive(void *context)
{
    struct BouncingObject *input = context;

    if (!input)
        return 0;
    if (input->index < 0)
        return 0;
    if (!input->timer)
        return 0;
    if (input->state == 2)
        return 0;
    return 1;
}
