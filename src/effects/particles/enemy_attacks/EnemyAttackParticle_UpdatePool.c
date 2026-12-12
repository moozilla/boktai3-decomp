#include "engine/math/math_shift.h"
#include "engine/engine_pause.h"
#include "effects/particles/enemy_particle.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/video/display_sequence_inline.h"
#include "player/player.h"
#include "scene/terrain/terrain_cell_probe.h"
#include "scene/terrain/terrain_sampling.h"

typedef s32 (*EnemyParticleCallback)(struct EnemyParticle *, s32);
void EnemyAttackParticle_ReleaseSlot(struct EnemyParticlePool *, struct EnemyParticle *, s32);

static inline void ComputeVelocity(struct ContactPosition *v, struct EnemyParticleParams *params)
{
    s32 angle = params->angle;
    s32 magnitude = params->speed;
    v->x = Math_ShiftTowardZero(magnitude * gSineTable[(angle + 0x40) & 0xff], 12);
    v->y = 0;
    v->z = Math_ShiftTowardZero(magnitude * gSineTable[angle & 0xff], 12);
}

s32 EnemyAttackParticle_UpdatePool(struct EnemyParticlePool *pool)
{
    struct EnemyParticle *base, *cursor;
    s32 i;

    if (Engine_PauseBits(0x400))
        return 0;
    {
        u32 busy = 4;
        if (gPlayerSlotStatus[0] & busy)
            return 0;
    }

    base = pool->slots;
    for (i = 0, cursor = base; i < 16; i++, cursor++, base++) {
        u32 live = pool->mask & (1 << i);
        s16 *ground = &base->params.groundHeight;
        if (live) {
            struct ContactSwarmSprite *sprite = &base->sprite;
            struct EnemyParticleParams *params = &base->params;
            struct ContactPosition *velocity;
            struct ContactPosition *position;
            s32 height;
            EnemyParticleCallback update = cursor->params.callback;

            if (update(base, i) == 1) {
                EnemyAttackParticle_ReleaseSlot(pool, base, i);
                continue;
            }
            if (cursor->flags & 1)
                ComputeVelocity(&base->velocity, params);
            velocity = &base->velocity;
            position = &sprite->position;
            position->x += cursor->velocity.x;
            position->y += velocity->y;
            position->z += velocity->z;

            params->verticalSpeed -= params->gravity;
            params->height += params->verticalSpeed;
            height = params->height;
            if (height < 0)
                sprite->position.y = *ground - ((~height + 1) >> 12);
            else
                sprite->position.y = (height >> 12) + *ground;

            if (sprite->position.y < 0 ||
                (u32)((cellProps(Terrain_GetCellIndex(&sprite->position))->shapeAndHeight & 15)
                      << 8) > sprite->position.y) {
                EnemyAttackParticle_ReleaseSlot(pool, base, i);
                continue;
            }

            if (cursor->params.script) {
                struct ContactSwarmSprite *animatedSprite = &base->sprite;
                struct DisplaySequenceState *state = &base->animation;
                const u16 *command = cursor->animation.commands + cursor->animation.index;

                animatedSprite->frame = *command >> 6;
                {
                    u32 sequenceFlip = cursor->animation.flags & 1;
                    u32 commandFlips = (*command & 0x30) >> 4;
                    if (sequenceFlip != (commandFlips & 1))
                        cursor->sprite.flags |= 4;
                    else
                        cursor->sprite.flags &= ~4;
                }
                {
                    u32 sequenceFlip = state->flags & 2;
                    u32 commandFlips = (*command & 0x30) >> 4;
                    if (sequenceFlip != (commandFlips & 2))
                        animatedSprite->flags |= 8;
                    else
                        animatedSprite->flags &= ~8;
                }
                if (++state->elapsed >= state->duration) {
                    DisplaySequence_SelectNext(state);
                    command = state->commands + state->index;
                    DisplaySequence_UpdateWeight(state, command);
                    if (!state->duration)
                        state->duration = 1;
                }
            }
            cursor->timer++;
        }
    }
    return 0;
}
