#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"
#include "scene/actor/scene_actor_components.h"
// plays animation 0xF4 and turns the body 8 units per frame toward alternateDirection (set by Sabata_DispatchCommands opcode 5) and flags pending when w

static inline void SetDirection(struct Sabata *actor, int angle)
{
    actor->base.body.direction = angle;
    {
        s32 d = (actor->base.body.direction + 0x60) >> 6;
        u32 mask = 3;
        mask &= d;
        actor->base.animationFacing4 = mask;
    }
    {
        s32 d = (actor->base.body.direction + 0x70) >> 5;
        u32 mask = 7;
        mask &= d;
        actor->base.animationFacing8 = mask;
    }
}

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);

// confidence=low: turns toward the saved direction 8 steps a frame, finishing within 8.
void Sabata_UpdateTurnToAlternateDirection(struct Sabata *p)
{
    struct SceneActorBody *body = (struct SceneActorBody *)((u8 *)p + 0x48);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartEightDirectionAnimation(p, &p->graphics, &p->animationResource, 0xF4, 1, 1,
                                                 4);
    } else {
        SceneActors_StartEightDirectionAnimation(p, &p->graphics, &p->animationResource, 0xF4, 1, 1,
                                                 1);
    }
    Sabata_SetFlags(p, 0x400004);
    {
        int delta = (s8)(body->direction - p->base.savedFacing), distance = delta;
        if (distance < 0)
            distance = -distance;
        if (distance <= 7) {
            SetDirection(p, p->base.savedFacing);
            p->base.actionFinished = 1;
        } else {
            int angle;
            if (delta < 0)
                angle = body->direction + 8;
            else
                angle = body->direction - 8;
            SetDirection(p, angle);
        }
    }
}
