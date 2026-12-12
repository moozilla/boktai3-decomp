#include "monsters/sword/sword_task.h"
#include "global.h"

extern s16 gSineTable[];
s32 Div(s32, s32);
void Sword_UpdateWaveAttack(struct SwordComponent *);
void Sword_UpdateThrustAttack(struct SwordComponent *);
void Sword_UpdateSpinningLungeAttack(struct SwordComponent *);
void ActorPhase_OrbitParent(struct SwordComponent *p)
{
    struct SwordTask *parent = p->motion.parent;
    p->motion.orbitAngle += p->motion.orbitDirection;
    if (p->motion.timer > 0) {
        p->sprite.position.x +=
            Div(parent->sprite.position.x +
                    Div(gSineTable[(p->motion.orbitAngle + 64) & 255] * 200, 4096) -
                    p->sprite.position.x,
                p->motion.timer);
        p->sprite.position.z +=
            Div(parent->sprite.position.z + Div(gSineTable[p->motion.orbitAngle] * 200, 4096) -
                    p->sprite.position.z,
                p->motion.timer);
    }
    if (--p->motion.timer == 0) {
        void *update = parent->attackUpdate;
        if (update == Sword_UpdateWaveAttack) {
            SwordComponent_SetAction(p, 1, 2);
            p->motion.update = update;
        } else if (update == Sword_UpdateThrustAttack) {
            SwordComponent_SetAction(p, 1, 3);
            p->motion.update = update;
        } else if (update == Sword_UpdateSpinningLungeAttack) {
            SwordComponent_SetAction(p, 1, 4);
            p->motion.update = update;
        }
    }
}
