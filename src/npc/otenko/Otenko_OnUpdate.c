#include "npc/manager/scene_actor_actions.h"
#include "npc/otenko/otenko_actor.h"

void Otenko_DispatchCommands(struct OtenkoActor *);

/* Main update callback installed by Otenko_CreateFromScript. */
int Otenko_OnUpdate(struct SceneActorManager *manager, struct OtenkoActor *npc)
{
    struct OtenkoEffectState *effect = &npc->effect;
    u32 flags;
    u32 followHeightMask, skipLiftMask, skipBobMask;

    Otenko_DispatchCommands(npc);
    followHeightMask = 2;
    flags = npc->displayFlags;
    if (flags & followHeightMask) {
        const struct ContactPosition *target = manager->target;
        if (target) {
            flags |= 0x400;
            npc->displayFlags = flags;
            npc->body.position.y = target->y;
        }
    }

    Actor_UpdateMovementAnimationAndEffects(manager, (struct SceneActor *)npc);
    skipLiftMask = 8;
    if (!(npc->displayFlags & skipLiftMask))
        npc->display.position->world.y += 0xA0;

    skipBobMask = 1;
    if (!(npc->displayFlags & skipBobMask)) {
        if (!(effect->bobCounter & 3)) {
            u32 phase = npc->display.resource.sequence.playback.index & 3;
            if (phase == 0 || phase == 3)
                effect->bobOffset -= 8;
            else
                effect->bobOffset += 8;
            if (effect->bobOffset > 0x40)
                effect->bobOffset = 0x40;
            else if (effect->bobOffset < -0x40)
                effect->bobOffset = -0x40;
        }
        effect->bobCounter++;
        npc->display.position->world.y += effect->bobOffset;
    }

    npc->nextState = 0;
    return 0;
}
