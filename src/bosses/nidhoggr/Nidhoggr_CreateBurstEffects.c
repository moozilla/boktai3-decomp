/* The current build ELF still exports these two original address names. */
#include "global.h"
#include "engine/video/display_sequence.h"
#include "scene/collision/contact_position.h"

struct NidhoggrPoolSprite {
    u32 flags;
    u8 unknown4[12];
    u16 frame;
    u8 unknown12[10];
    struct ContactPosition position;
    u8 unknown24[8];
};
struct NidhoggrAnimatedSlot {
    void (*update)(struct NidhoggrAnimatedSlot *);
    void (*onComplete)(struct NidhoggrAnimatedSlot *);
    u8 animationData[0x1c];
    struct NidhoggrPoolSprite sprite;
    struct DisplaySequenceState sequence;
    struct ContactPosition motion;
    u8 lifetime;
    u8 unknown69[3];
};
struct NidhoggrPool {
    struct NidhoggrAnimatedSlot slots[24];
    u32 activeSlots;
    u8 effects[48 * 0x188];
    u32 activeEffects[2];
    void *sequenceResource;
};
struct NidhoggrAnimatedSlot *EffectPool_AllocateSlot(struct NidhoggrPool *);
void Nidhoggr_StepMovingSpriteEffect(struct NidhoggrAnimatedSlot *);
void Nidhoggr_DestroySpriteEffect(struct NidhoggrAnimatedSlot *);
s32 AnimData_Load(void *, u32);
void AnimData_SelectPaletteBank(void *, u32);
void Sprite_Init(void *, void *, u32);
void Anim_RestartSequence(struct DisplaySequenceState *, void *, u32, u32, u32);
void ExplosionEffect_Create(void *, u32, u32, u32, u32);
static u8 sNidhoggrBurstSequences[] = {0x7, 0x8, 0x9, 0xA, 0xB, 0xB, 0x0, 0x0};
static const struct ContactPosition sNidhoggrBurstEffectMotions[] = {
    {54, 12, 31}, {0, 12, -62}, {-31, 12, 54}, {19, 51, 33}, {-38, 51}, {19, 51, -33}};

void Nidhoggr_CreateBurstEffects(struct NidhoggrPool *pool, struct ContactPosition *position)
{
    s32 i;
    for (i = 0; i <= 5; i++) {
        struct NidhoggrAnimatedSlot *slot = EffectPool_AllocateSlot(pool);
        const struct ContactPosition *motion;
        struct ContactPosition *output;
        if (!slot)
            return;
        AnimData_Load(slot->animationData, 0xc7ed);
        AnimData_SelectPaletteBank(slot->animationData, 0x1a6);
        Sprite_Init(&slot->sprite, slot->animationData, 0);
        Anim_RestartSequence(&slot->sequence, pool->sequenceResource, sNidhoggrBurstSequences[i], 0,
                             0);
        output = &slot->sprite.position;
        motion = &sNidhoggrBurstEffectMotions[i];
        output->x = position->x + motion->x;
        output->y = position->y + motion->y;
        output->z = position->z + motion->z;
        slot->motion = *motion;
        {
            void (*update)(struct NidhoggrAnimatedSlot *) = Nidhoggr_StepMovingSpriteEffect;
            void (*complete)(struct NidhoggrAnimatedSlot *) = Nidhoggr_DestroySpriteEffect;
            slot->update = update;
            slot->onComplete = complete;
        }
        slot->lifetime = 20;
    }
    ExplosionEffect_Create(position, 0x10, 0, 0, 0);
}
