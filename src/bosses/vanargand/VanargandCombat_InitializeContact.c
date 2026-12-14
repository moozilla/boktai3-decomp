#include "global.h"
#include "player/player.h"
#include "bosses/vanargand/paired_scene_actor.h"

s32 Math_Atan2(s32, s32);
void PlayerStats_AddContactHundredths(void *, void *, u32);
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Collision_CalculateDamageResponse(void *, void *);

void VanargandCombat_InitializeContact(struct ContactCollider *input, struct ContactCollider *other,
                                       struct PairedSceneHalf *status)
{
    struct Player *player = gPlayers[0];
    s32 strength;
    s32 shift;
    s32 scaled;
    u32 value;
    Collision_CalculateDamageResponse(input, other);
    strength = other->cost;
    shift = status->damageShift;
    if (strength >= 0)
        scaled = strength >> shift;
    else
        scaled = -((-strength) >> shift);
    status->damage = scaled;
    value = input->reactionFlags;
    status->hitFlags = value;
    status->hiddenTimer = input->responseValue;
    if (status->mode == 1 && Player_IsSlotInActionTwelveOrThirtyEight(0) &&
        player->actionMode == PLAYER_MODE_SOL_TRANCE) {
        if (status->damage < status->health)
            status->damage = status->health;
    }
    if (ContactCollider_TestFlags(input, 0x100))
        status->hitBearing = input->direction;
    else
        status->hitBearing = Math_Atan2(other->x - input->x, other->z - input->z);
    PlayerStats_AddContactHundredths(input, other, 5);
}
