#include "bosses/sabata/sabata.h"
#include "engine/engine.h"
#include "player/player.h"

void SceneActors_StartEightDirectionAnimation(void *, void *, void *, int, int, int, int);
s32 Callback_InvokeActor(void *, void *);

void SabataMove_Stand(struct Sabata *sabata)
{
    if (sabata->base.actionChanged) {
        sabata->base.actionChanged = 0;
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource, 0xF4, 1, 1,
                                                 4);
        Sabata_SetFlags(sabata, 0x400004);
    } else {
        SceneActors_StartEightDirectionAnimation(sabata, &sabata->graphics, &sabata->animationResource, 0xF4, 1, 1,
                                                 1);
    }
    if ((u8)Callback_InvokeActor(sabata, sabata->base.actionTryUpdate) == 0) {
        if (sabata->base.locked)
            Sabata_SetFlags(sabata, 0x400004);
        else
            Sabata_SetFlags(sabata, 0x40);
    }
}
