#include "monsters/armor/actor_controller.h"
#include "effects/particles/scene_particle_burst_api.h"

/* tentative: faces a direction, sets a fixed-speed motion vector, nudges toward the cell centre and spawns a particle burst */

extern u32 ArmorActor_FixedSpeedMotionAnimations[];
extern const struct ContactPosition ArmorActor_FixedSpeedMotionBurstSpread;

void ArmorActor_UpdateFixedSpeedMotion(struct SceneCombatActor *p)
{
    u8 *s = &p->actionPhase;

    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &ArmorActor_FixedSpeedMotionAnimations[((p->heading + 0x60) >> 6) & 3]);
        p->actionPhase = 0xFF;
        p->actionReady = 1;
        p->flags |= 2;
        ActorController_SelectDefenseColliders(p);
        ActorController_ClearMotionFlags(&p->colliderGroup.motion, 1);
        *(u16 *)(s - 14) &= ~0x20;
    }
    if ((p->actionCounter & 0x1F) == 0) {
        ActorController_SetMotion(&p->velocity, p->heading, 32);
        p->flags |= 0x20;
        if (p->velocity.x == 0) {
            s32 distance = (u8)p->navigation.referencePosition.x;
            distance = 0x80 - distance;
            if (distance > 16)
                p->velocity.x = 3;
            else if (distance < -16)
                p->velocity.x = -3;
        } else if (p->velocity.z == 0) {
            s32 distance = (u8)p->navigation.referencePosition.z;
            distance = 0x80 - distance;
            if (distance > 16)
                p->velocity.z = 3;
            else if (distance < -16)
                p->velocity.z = -3;
        }
        SceneParticleBurst_CreateWithPause(&p->navigation.referencePosition, 0, &ArmorActor_FixedSpeedMotionBurstSpread, 8,
                                           3, 0);
    } else {
        p->flags &= ~0x20;
    }
}
