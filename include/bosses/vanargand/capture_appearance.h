#ifndef GUARD_VANARGAND_CAPTURE_APPEARANCE_H
#define GUARD_VANARGAND_CAPTURE_APPEARANCE_H

#include "bosses/vanargand/vanargand_pair_attack.h"
#include "player/player.h"
#include "scene/actor/scene_actors.h"

const void *Player_GetCollisionData(void);

static inline void Vanargand_ApplyCaptureAppearance(struct VanargandPairAttack *p,
                                                    struct VanargandBodyAnimation *animation,
                                                    u8 *drawable, s32 speed)
{
    struct StateActor *actor = (struct StateActor *)p;
    struct AnimSprite *sprite = (struct AnimSprite *)animation;
    s32 resource = (s32)drawable;

    switch (p->player->actionMode) {
        case 0:
            SceneActors_StartUnmirroredAnimation(actor, sprite, resource, 12, speed, 0);
            CpuSet(Player_GetCollisionData(), p->palettes[5], 0x4000008);
            break;

        case 1:
            SceneActors_StartUnmirroredAnimation(actor, sprite, resource, 13, speed, 0);
            CpuSet(Player_GetCollisionData(), p->palettes[6], 0x4000008);
            break;

        case 2:
            SceneActors_StartUnmirroredAnimation(actor, sprite, resource, 14, speed, 0);
            CpuSet(Player_GetCollisionData(), p->palettes[7], 0x4000008);
            break;
    }
}

#endif
