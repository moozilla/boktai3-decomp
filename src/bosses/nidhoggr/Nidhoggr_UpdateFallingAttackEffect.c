#include "bosses/nidhoggr/nidhoggr_effect_pool.h"
#include "engine/ram.h"
#include "engine/video/display_animation.h"
#include "engine/engine.h"
#include "system/game_state/game_state.h"
#include "bosses/nidhoggr/nidhoggr_animation.h"

void Nidhoggr_CreateFallingAttackTrail(void *, void *);
void Nidhoggr_CreateFallingAttackGroundBurst(void *, void *);
void Nidhoggr_CreateTimedPositionEffect(void *, void *);
void EffectPool_CreateTimedEffect(void *, void *);
void ScaledShadow_Enable(void *);
u8 *TerrainModifiers_FindCellOverride(int, int);
static inline u8 *cell(int index)
{
    u8 *p = TerrainModifiers_FindCellOverride(index, 1);
    if (p)
        return p + 4;
    return gTerrainMap->cells + 12 + index * 4;
}

static inline void EndEffect(struct NidhoggrOwnedEffect *effect)
{
    effect->update = 0;
    if (effect->onComplete) {
        Callback_InvokeActor(effect, effect->onComplete);
        effect->onComplete = 0;
    }
}

// confidence=low: rising effect retargets the player before descending and emitting an impact.
void Nidhoggr_UpdateFallingAttackEffect(struct NidhoggrOwnedEffect *effect)
{
    PlayerCue_StepSequence(&effect->sprite, &effect->sequence);
    if (!(effect->age & 3))
        Nidhoggr_CreateFallingAttackTrail(&((struct Nidhoggr *)effect->owner)->effectPool,
                                          &effect->sprite.position);
    switch (effect->state) {
        case 0:
            if (effect->age > 15) {
                effect->state = 1;
                effect->anchor = 0;
                effect->motion.x = 0;
                effect->motion.y = 0x33;
                effect->motion.z = 0;
                effect->referenceCoordinate = effect->sprite.position.y;
            } else
                effect->motion.y += 0x33;
            break;
        case 1:
            if (effect->sprite.position.y - effect->referenceCoordinate > 0x1000) {
                struct Nidhoggr *boss = (struct Nidhoggr *)effect->owner;
                struct ContactPosition *position, *saved;
                int x, z, index, slope, height;
                u8 *c;
                struct ContactPosition v;

                effect->sprite.position.x = gGameState->positionX;
                effect->sprite.position.z = gGameState->positionZ;
                effect->motion.y = -0x33;
                effect->state++;
                Anim_RestartSequence(&effect->sequence, boss->effectPool.sequenceResource, 4, 0, 0);
                position = &effect->sprite.position;
                x = position->x >> 8;
                z = position->z >> 8;
                saved = position;
                if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
                    index = 0;
                else
                    index = gTerrainMap->rows[z] + x;
                c = cell(index);
                slope = *c >> 4;
                height = (*c & 15) << 8;
                switch (slope) {
                    case 1:
                        height -= (u8)position->z;
                        break;
                    case 2:
                        height -= (u8)position->x;
                        break;
                }
                effect->referenceCoordinate = height;
                {
                    struct ContactCollider *collider = &effect->attackCollider;
                    s32 mask = ~4;

                    collider->flags &= mask;
                }
                ScaledShadow_Enable(effect->shadow);
                v.x = saved->x;
                v.y = effect->referenceCoordinate;
                v.z = effect->sprite.position.z;
                EffectPool_CreateTimedEffect(&boss->effectPool, &v);
            }
            break;
        case 2:
            if (effect->sprite.position.y - effect->referenceCoordinate <= 0x87f) {
                Sound_PlaySongChecked(0x1b5);
                effect->state++;
            }
        case 3:
            if (effect->sprite.position.y < effect->referenceCoordinate + 0x100) {
                struct Nidhoggr *boss = (struct Nidhoggr *)effect->owner;
                struct ContactPosition v;

                v.x = effect->sprite.position.x;
                v.y = effect->sprite.position.y;
                v.z = effect->sprite.position.z;
                if (effect->referenceCoordinate <= 0) {
                    v.y -= 0x100;
                    Nidhoggr_CreateFallingAttackGroundBurst(&boss->effectPool, &v);
                } else {
                    v.y -= 0x80;
                    Nidhoggr_CreateTimedPositionEffect(&v, boss);
                }
                EndEffect(effect);
            }
            break;
        case 255: {
            struct Nidhoggr *boss = (struct Nidhoggr *)effect->owner;

            Nidhoggr_CreateTimedPositionEffect(&effect->sprite.position, boss);
        }
            EndEffect(effect);
            break;
    }
}
