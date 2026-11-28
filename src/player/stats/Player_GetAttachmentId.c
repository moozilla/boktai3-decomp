// COMPILER: old_agbcc
#include "global.h"
#include "player/player.h"
/* Player_GetAttachmentId: Returns the identifier stored alongside the named-object attachment flags */

u16 Player_GetAttachmentId(struct Player *p)
{
    return p->tetherStatusTag;
}
