#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "monsters/armor/scene_combat_actor.h"
#include "engine/video/anim_sprite.h"
#include "engine/engine_pause.h"
#include "player/player_slot_status.h"

extern void *ActorController_ActionCallbacks[];

void ActorController_UpdateAnimation(struct SceneCombatActor *p)
{
    struct AnimSprite *anim;
    if (!Engine_PauseBits(0x400)) {
        u32 four = 4;
        if (!(gPlayerSlotStatus[0] & four))
            Callback_InvokeActor(p, ActorController_ActionCallbacks[p->action]);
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
