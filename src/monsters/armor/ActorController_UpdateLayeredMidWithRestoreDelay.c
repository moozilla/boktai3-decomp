#define gActorLayeredMidRestoreAnimations gUnk_0824EE20
#include "monsters/armor/scene_combat_colliders.h"
extern const u32 gActorLayeredMidRestoreAnimations[];
void Armor_SetAnimationFromStart(struct SceneCombatActor *, const void *);
void Armor_StartPaletteRestoreDelay(void *);
void ActorController_UpdateLayeredMidWithRestoreDelay(struct SceneCombatActor *actor)
{
    u8 *s = &actor->actionPhase;
    u32 st = *s;
    switch (st) {
        case 0: {
            u32 four = 4;
            u32 zero;
            u16 *c4;
            st = ((actor->heading + 0x60) >> 6) & 3;
            Armor_SetAnimationFromStart(actor, &gActorLayeredMidRestoreAnimations[st]);
            c4 = (u16 *)(((void *)actor) + 0xc4);
            zero = 0;
            *c4 = 0x10;
            (*s)++;
            actor->actionReady = zero;
            *(u16 *)(((void *)actor) + 0xb32) |= 2;
            ((struct ContactCollider *)(((void *)actor) + 0x238))->flags &= ~four;
            ((struct ContactCollider *)(((void *)actor) + 0x1e4))->flags &= ~four;
            ((struct ContactCollider *)(((void *)actor) + 0x28c))->flags &= ~four;
            {
                u16 f = ((struct ContactCollider *)(((void *)actor) + 0x190))->flags;
                f |= four;
                ((struct ContactCollider *)(((void *)actor) + 0x190))->flags = f;
            }
            {
                struct ActorControllerMotion *render = (void *)(((void *)actor) + 0x180);
                u32 one = 1;
                render->flags &= ~one;
            }
            *(u16 *)(s - 14) &= ~0x20;
            Armor_StartPaletteRestoreDelay(actor);
            break;
        }
        case 1:
            if (actor->animationComplete) {
                *s = 0xff;
                actor->actionReady = st;
            }
            break;
    }
}
