#include "global.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/collision/contact_position.h"

#include "monsters/dragon_puppy.h"

void DragonPuppy_HandleDefeat(struct DragonPuppy *);
u32 DragonPuppy_UpdateAttackTiming(struct DragonPuppy *);

static inline u32 NextRandom(void)
{
    const u16 *table = gRandomTable;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return table[gRandomIndex];
}

u32 DragonPuppy_UpdateAttackWindup(struct DragonPuppy *p)
{
    if (p->initialDead == 0) {
        if (p->unknown13A < 0 && p->ticks == 1)
            DragonPuppy_HandleDefeat(p);
        if ((s32)p->ticks > p->unknown13A - 60 && p->unknown13A > 0) {
            p->sprite.position.x = (NextRandom() & 7) + p->initialPosition.x - 4;
            p->sprite.position.y = (NextRandom() & 7) + p->initialPosition.y - 4;
            p->sprite.position.z = (NextRandom() & 7) + p->initialPosition.z - 4;
            if ((s32)p->ticks > p->unknown13A && p->unknown13A > 0) {
                p->sprite.position = p->initialPosition;
                Anim_SetSequence(&p->animation, p->deathAnimation, 3, p->deathVariant, 0);
                p->update = DragonPuppy_UpdateAttackTiming;
                p->ticks = 0;
                p->health = p->maxHealth;
                p->attackIndex = 0;
                p->defeated = 0;
            }
        }
    }
}
