#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
s32 Callback_InvokeActor(void *, void *);

void ActorAnimation_UpdateDirectional(struct Sabata *p)
{
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SceneActors_StartEightDirectionAnimation(p, &p->graphics, &p->animationResource, 0xF4, 1, 1,
                                                 4);
        Sabata_SetFlags(p, 0x400004);
    } else {
        SceneActors_StartEightDirectionAnimation(p, &p->graphics, &p->animationResource, 0xF4, 1, 1,
                                                 1);
    }
    if ((u8)Callback_InvokeActor(p, p->base.actionTryUpdate) == 0) {
        if (p->base.locked)
            Sabata_SetFlags(p, 0x400004);
        else
            Sabata_SetFlags(p, 0x40);
    }
}
