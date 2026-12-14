#include "global.h"

/* The head's damage hook (BossActor.actionTryUpdate, installed by VanargandHead_InitFromScript):
 * no hit reaction ever takes over the head's behavior. */
u8 VanargandHead_IgnoreResponse(void *actor)
{
    return 0;
}
