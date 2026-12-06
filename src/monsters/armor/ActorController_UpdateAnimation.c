#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "monsters/armor/scene_combat_actor.h"
#include "engine/video/anim_sprite.h"

#define gActorStateCallbacks gUnk_0824EF10

extern u32 gPlayerSlotStatus[4];
extern void *gUnk_0824EF10[];

void ActorController_UpdateAnimation(struct SceneCombatActor *p)
{
    struct AnimSprite *anim;
    u32 mask = 0x400;
    if (!((gEngineFlags | gScenePauseFlags) & mask)) {
        u32 four = 4;
        if (!(gPlayerSlotStatus[0] & four))
            Callback_InvokeActor(p, gUnk_0824EF10[p->action]);
    }
    p->animationComplete = 0;
    anim = (void *)((u8 *)p + 0xB4);
    if (Anim_Step(anim, (u8 *)p + 0x94))
        p->animationComplete = 1;
    if (p->animationStatus & 1)
        p->animationComplete = 1;
    if (p->flags & 0x800)
        anim->flags |= 1;
    else
        anim->flags &= ~1;
    if (p->flags & 0x400)
        anim->flags |= 0x200;
    else
        anim->flags &= ~0x200;
    p->actionCounter++;
}
