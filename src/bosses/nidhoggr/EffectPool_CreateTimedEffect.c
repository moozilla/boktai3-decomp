#include "bosses/nidhoggr/nidhoggr_effect_pool.h"

struct NidhoggrSmallEffect *EffectPool_AllocateSlot(struct NidhoggrEffectPool *);
void NidhoggrEffect_TickSpriteLifetime(void);
void Nidhoggr_DestroySpriteEffect(void);

void EffectPool_CreateTimedEffect(struct NidhoggrEffectPool *pool, struct ContactPosition *position)
{
    struct NidhoggrSmallEffect *effect = EffectPool_AllocateSlot(pool);

    if (effect != NULL) {
        void (*update)(void);
        void (*onComplete)(void);

        AnimData_Load(effect->animationData, 0xC7ED);
        AnimData_SelectPaletteBank(effect->animationData, 0x1AA);
        Sprite_Init(&effect->sprite, effect->animationData, 0);
        Anim_RestartSequence(&effect->sequence, pool->sequenceResource, 6, 0, 0);
        effect->sprite.position = *position;
        update = NidhoggrEffect_TickSpriteLifetime;
        onComplete = Nidhoggr_DestroySpriteEffect;
        effect->update = update;
        effect->onComplete = onComplete;
        effect->lifetime = 100;
    }
}
