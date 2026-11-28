#include "objects/moving_platforms/named_object.h"
#include "player/player.h"

void MovingPlatform_UpdatePlayerAttachment(struct NamedObject *);
void MovingPlatform_UpdateTetherAttachment(struct NamedObject *);
s32 Player_TestAttachmentFlags(struct Player *, u32);
void MovingPlatform_MoveAttachedPlayer(struct NamedObject *);
s32 TetherActor_TestStatusFlags(u32);
void MovingPlatform_MoveAttachedTether(struct NamedObject *);

void MovingPlatform_UpdateFollowers(struct NamedObject *object)
{
    if (gPlayers[0]) {
        MovingPlatform_UpdatePlayerAttachment(object);
        MovingPlatform_UpdateTetherAttachment(object);
        if (Player_TestAttachmentFlags(gPlayers[0], 1))
            MovingPlatform_MoveAttachedPlayer(object);
        if (TetherActor_TestStatusFlags(1))
            MovingPlatform_MoveAttachedTether(object);
        Memory_Clear(&object->motion, sizeof(object->motion));
    }
}
