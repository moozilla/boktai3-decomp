#include "monsters/statue.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
void TrapSpellParticles_CreateDefaultBurst(void *, s32, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                                           s32);
void Statue_RecordDefeat(void *);
s32 Statue_UpdateDeath(struct Statue *statue)
{
    if (!(statue->initialDead)) {
        if ((statue->timer) <= 11) {
            struct ContactPosition position;
            struct ContactPosition *raised = &position;
            u32 random;
            *raised = statue->sprite.position;
            raised->y += 200;
            gRandomIndex = (gRandomIndex + 1) & 0x3ff;
            random = (u8)((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
            TrapSpellParticles_CreateDefaultBurst(&position, 128, 32, 12, 12, 24, random, 32, 32, 1,
                                                  1, 512);
        }
        if ((statue->timer) == 12) {
            Statue_RecordDefeat(statue);
        }
    }
    return 0;
}
