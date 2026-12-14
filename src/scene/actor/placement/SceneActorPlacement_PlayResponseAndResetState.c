#include "scene/motion/scene_actor_chase_shared.h"
#include "scene/motion/scene_actor_terrain_reaction.h"
#include "global.h"
#include "scene/actor/scene_actor_placement.h"

static inline void SetFlags(struct RoomActor *actor, u16 mask)
{
    actor->motionFlags = mask | actor->motionFlags;
}
static inline u32 MaskFlags(u16 *flags, u32 mask)
{
    mask &= *flags;
    *flags = mask;
    return mask;
}
static inline u16 TestFlags(u32 value, u32 mask)
{
    return mask & value;
}
s32 SceneActorPlacement_PlayResponseAndResetState(struct RoomActor *actor)
{
    u32 flags = MaskFlags(&actor->motionFlags, 0xFFFFFEFF);
    switch (actor->category) {
        case MONSTER_CATEGORY_BAT:
            if (actor->reactionSoundVariant)
                Sound_PlaySong(0x108);
            else
                Sound_PlaySong(0x211);
            break;
        case MONSTER_CATEGORY_CROW:
            if (actor->reactionSoundVariant)
                Sound_PlaySong(0x109);
            else
                Sound_PlaySong(0x211);
            break;
        case MONSTER_CATEGORY_BEE:
            if (actor->reactionSoundVariant)
                Sound_PlaySong(0x13E);
            else
                Sound_PlaySong(0x211);
            break;
        case MONSTER_CATEGORY_GHOST:
            if (!actor->reactionSoundVariant) {
                Sound_PlaySong(0x211);
            } else if ((u8)TestFlags(flags, 8)) {
                Sound_PlaySong(0x13E);
                Sound_PlaySong(0x12A);
            } else {
                Sound_PlaySong(0x13E);
            }
            break;
    }
    SceneActorChase_SetControl((struct ChaseActor *)actor, actor->onReaction, 0x12);
    SceneActorTerrain_EnterState((struct ChaseActor *)actor, SCENE_ACTOR_STATE_CONTROL_ONLY, 0, 0);
    SceneActorPlacement_ClearFlags(&actor->reactionFlags, 0xFFFFF636);
    SceneActorChase_AndWordFlags(&actor->statusFlags, ~ROOM_ACTOR_STATUS_INTERACTING);
    return 1;
}
