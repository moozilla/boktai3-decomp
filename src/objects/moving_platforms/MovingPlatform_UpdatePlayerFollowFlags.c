#include "objects/moving_platforms/named_object.h"
#include "player/player.h"

void Player_AddAttachmentFlags(struct Player *, u32, u32);
void Player_ClearAttachmentFlags(struct Player *, u32);

void MovingPlatform_UpdatePlayerFollowFlags(struct NamedObject *object)
{
    if (object->state != 3 && object->state != 4) {
        Player_AddAttachmentFlags(gPlayers[0], 5, object->name);
    } else {
        Player_AddAttachmentFlags(gPlayers[0], 1, object->name);
        Player_ClearAttachmentFlags(gPlayers[0], 4);
    }
}
