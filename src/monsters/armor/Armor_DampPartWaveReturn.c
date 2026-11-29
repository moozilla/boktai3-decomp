#include "global.h"
#include "monsters/armor/spinning_approach_chain.h"
#include "scene/actor/scene_actor_init_actor.h"

void Armor_UpdatePartWaveXReturn(struct Motion0818Object *);
void Armor_UpdatePartWaveZReturn(struct Motion0818Object *);

void Armor_DampPartWaveReturn(struct Motion0818Object *p)
{
    struct Motion0818Owner *parent = p->parent;
    p->rotation += 20;
    p->x += p->velocityX;
    p->z += p->velocityZ;
    if (!(parent->tick & 7)) {
        if (p->velocityX == 0 && p->velocityZ == 0) {
            p->fieldA6 = 16;
            p->field52 = 16;
            p->endX = p->x;
            p->endY = p->y;
            p->endZ = p->z;
            p->dx = p->endX - p->startX;
            p->dy = p->endY - p->startY;
            p->dz = p->endZ - p->startZ;
            p->turnDirection = -p->turnDirection;
            p->byte1DD = -10;
            {
                s32 x = p->dx;
                s32 z;
                if (x < 0)
                    x = -x;
                z = p->dz;
                if (z < 0)
                    z = -z;
                if (x < z)
                    p->callback = Armor_UpdatePartWaveXReturn;
                else
                    p->callback = Armor_UpdatePartWaveZReturn;
            }
        }
        p->velocityX = MonsterInit_Half(p->velocityX);
        p->velocityZ = MonsterInit_Half(p->velocityZ);
    }
}
