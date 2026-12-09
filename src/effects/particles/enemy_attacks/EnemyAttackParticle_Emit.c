#include "engine/math/math_shift.h"
#include "effects/particles/enemy_particle.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/ram.h"
extern const s16 gUnk_086149C4[];
void EnemyAttackParticle_CreatePool(void);
struct EnemyParticle *EnemyAttackParticle_FindFreeSlot(struct EnemyParticlePool *, s32 *);
void Memory_Copy(void *, const void *, s32);
s32 Mod(s32, s32);
void Sprite_LinkToList(void *, u32);
u32 Anim_SetSequence(void *, void *, u32, u32, u32);

static inline void ComputeVelocity(struct ContactPosition *velocity,
                                   struct EnemyParticleParams *params)
{
    s32 angle = params->angle;
    s32 speed = params->speed;

    velocity->x = Math_ShiftTowardZero(speed * gUnk_086149C4[(angle + 0x40) & 0xff], 12);
    velocity->y = 0;
    velocity->z = Math_ShiftTowardZero(speed * gUnk_086149C4[angle & 0xff], 12);
}

s32 EnemyAttackParticle_Emit(struct EnemyParticleParams *params, struct ContactPosition *position)
{
    struct EnemyParticlePool *pool = gEnemyParticlePool;
    struct EnemyParticle *particle;
    s32 slot;
    struct ContactSwarmSprite *sprite;

    if (!pool) {
        EnemyAttackParticle_CreatePool();
        return -1;
    }
    particle = EnemyAttackParticle_FindFreeSlot(pool, &slot);
    if (!particle)
        return -1;
    Memory_Copy(&particle->params, params, sizeof(*params));
    particle->timer = 0;
    ComputeVelocity(&particle->velocity, params);
    particle->sprite.position = *position;
    AnimData_Load(particle->graphics, params->resource);
    sprite = &particle->sprite;
    sprite->frame = params->frame;
    if (params->bank >= 0)
        AnimData_SelectPaletteBank(particle->graphics, params->bank);
    particle->sprite.flags &= ~1;
    particle->sprite.flags |= params->spriteFlags;
    Sprite_LinkToList(&particle->sprite, 0);
    if (particle->params.script) {
        particle->scriptProc = ScriptProc_Start(0x922E, particle->params.script);
        if (particle->params.mode == 0) {
            Anim_SetSequence(&particle->animation, (void *)particle->scriptProc,
                             (u16)particle->params.sequence, 0, 0);
            // concession-ok(duplicate-branches): the ROM at 0820D7BC tests mode 4 and keeps two copies of the four-direction Anim_SetSequence call; the original had a separate arm for mode 4 whose facing coincides with the default's
        } else if (particle->params.mode == 4) {
            u32 direction = (((u16)particle->params.angle + 0x60) >> 6) & 3;

            Anim_SetSequence(&particle->animation, (void *)particle->scriptProc,
                             (u16)particle->params.sequence, direction, 0);
        } else {
            u32 direction = (((u16)particle->params.angle + 0x60) >> 6) & 3;

            Anim_SetSequence(&particle->animation, (void *)particle->scriptProc,
                             (u16)particle->params.sequence, direction, 0);
        }
        PlayerCue_StepSequence(&particle->sprite, &particle->animation);
    }
    particle->params.groundHeight = particle->sprite.position.y;
    if (params->shadow)
        particle->sprite.flags |= 0x200;
    pool->mask |= 1 << slot;
    return 0;
}
