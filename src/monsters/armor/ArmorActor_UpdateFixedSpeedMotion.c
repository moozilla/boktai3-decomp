#include "monsters/armor/actor_controller.h"
#include "effects/particles/scene_particle_burst_api.h"
static const struct ArmorAnimationRequest sArmorActorFixedSpeedMotionAnimations[4] = {
    {0x1D, 0, 1}, {0x22, 0, 1}, {0x22, 1, 1}, {0x1D, 1, 1}};

/* tentative: faces a direction, sets a fixed-speed motion vector, nudges toward the cell centre and spawns a particle burst */

static const struct ContactPosition sArmorActorFixedSpeedMotionBurstSpread = {160, 0, 160};

void ArmorActor_UpdateFixedSpeedMotion(struct SceneCombatActor *p)
{
    u8 *s = &p->actionPhase;

    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(
            p, &sArmorActorFixedSpeedMotionAnimations[((p->heading + 0x60) >> 6) & 3]);
        p->actionPhase = ARMOR_PHASE_DONE;
        p->actionReady = 1;
        p->flags |= ARMOR_FLAG_GUARDING;
        SceneCombatActor_SelectFirstCollider(p);
        *(u16 *)(s - 14) &= ~0x20;
    }
    if ((p->actionCounter & 0x1F) == 0) {
        ActorController_SetMotion(&p->body.motion, p->heading, 32);
        p->flags |= ARMOR_FLAG_MOVING;
        if (p->body.motion.x == 0) {
            s32 distance = (u8)p->body.position.x;
            distance = 0x80 - distance;
            if (distance > 16)
                p->body.motion.x = 3;
            else if (distance < -16)
                p->body.motion.x = -3;
        } else if (p->body.motion.z == 0) {
            s32 distance = (u8)p->body.position.z;
            distance = 0x80 - distance;
            if (distance > 16)
                p->body.motion.z = 3;
            else if (distance < -16)
                p->body.motion.z = -3;
        }
        SceneParticleBurst_CreateWithPause(&p->body.position, 0,
                                           &sArmorActorFixedSpeedMotionBurstSpread, 8, 3, 0);
    } else {
        p->flags &= ~ARMOR_FLAG_MOVING;
    }
}
