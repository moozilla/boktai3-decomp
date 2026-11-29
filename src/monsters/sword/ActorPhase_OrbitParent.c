#include "monsters/sword/sword_task.h"
#include "global.h"

extern const s16 gUnk_086149C4[];
s32 Div(s32, s32);
void Sword_UpdateWaveAttack(struct SwordComponent *);
void Sword_UpdateThrustAttack(struct SwordComponent *);
void Sword_UpdateSpinningLungeAttack(struct SwordComponent *);
void ActorPhase_OrbitParent(struct SwordComponent *p)
{
    struct SwordTask *parent = p->parent;
    p->orbitAngle += p->orbitDirection;
    if (p->timer > 0) {
        p->sprite.position.x += Div(parent->sprite.position.x +
                                        Div(gUnk_086149C4[(p->orbitAngle + 64) & 255] * 200, 4096) -
                                        p->sprite.position.x,
                                    p->timer);
        p->sprite.position.z +=
            Div(parent->sprite.position.z + Div(gUnk_086149C4[p->orbitAngle] * 200, 4096) -
                    p->sprite.position.z,
                p->timer);
    }
    if (--p->timer == 0) {
        void *update = parent->attackUpdate;
        if (update == Sword_UpdateWaveAttack) {
            SwordComponent_SetAction(p, 1, 2);
            p->update = update;
        } else if (update == Sword_UpdateThrustAttack) {
            SwordComponent_SetAction(p, 1, 3);
            p->update = update;
        } else if (update == Sword_UpdateSpinningLungeAttack) {
            SwordComponent_SetAction(p, 1, 4);
            p->update = update;
        }
    }
}
