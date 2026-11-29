#include "scene/actor/scene_actor_control.h"
#include "player/player.h"
#include "scene/motion/scene_actor_chase.h"
struct SceneActorControlNearbyPlayer {
    u8 unknown0[0x30];
    struct ContactPosition position;
    u8 unknown38[0x4F3 - 0x38];
    s8 controlIndex;
    u8 counter;
};
u32 TetherActor_CopyPosition(struct ContactPosition *);
u32 TetherActor_IsStateOne(void);
s32 TetherActor_GetParameter(void);
void TetherActor_SetParameter(s32);
void SceneActorRegistry_SendToCategoryPaletteOffset(u32, u32, u16 *);
static inline u8 TryPlayer(struct SceneActorControlSlot *input,
                           struct SceneActorControlNearbyPlayer *player,
                           struct SceneActorControlNearbyPlayer **locationInput)
{
    struct SceneActorControlSlot *slot = input;
    struct SceneActorControlNearbyPlayer **location = locationInput;
    u16 args;
    s8 *index = &player->controlIndex;
    if (*index >= 0)
        return 0;
    else {
        {
            s32 value = slot->index;
            *index = value;
        }
        slot->flags |= 0x10;
        slot->collider.flags |= 4;
        slot->parameter = (*location)->counter;
        args = 6;
        SceneActorRegistry_SendToCategoryPaletteOffset(2, 1, &args);
        Sound_PlaySong(0x115);
        return 1;
    }
    return 0;
}
void SceneActorControl_TryActivateNearby(struct SceneActorControlSlot *slot)
{
    struct SceneActorControlNearbyPlayer **location = gPlayers;
    struct SceneActorControlNearbyPlayer *player = *location;
    struct ContactPosition delta;
    if (player) {
        Chase_Delta(&delta, &slot->savedPosition, &player->position);
        if (abs(delta.y) <= 31 && (u16)(delta.x + 64) <= 224 && delta.z <= 160 && delta.z >= -58 &&
            TryPlayer(slot, player, location))
            return;
        if (TetherActor_CopyPosition(&delta) && TetherActor_IsStateOne()) {
            Chase_Delta(&delta, &slot->savedPosition, &delta);
            if (abs(delta.y) <= 31 && (u16)(delta.x + 64) <= 224 && delta.z <= 160 &&
                delta.z >= -58 && TetherActor_GetParameter() < -1) {
                TetherActor_SetParameter(slot->index);
                slot->flags |= 0x40;
                Sound_PlaySong(0x115);
            }
        }
    }
}
