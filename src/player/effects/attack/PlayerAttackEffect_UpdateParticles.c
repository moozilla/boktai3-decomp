#include "global.h"
#include "engine/video/display_sequence_inline.h"

// confidence=low: updates attack particles and advances their animation or lifetime.
#include "scene/collision/contact_swarm.h"
#include "player/effects/player_attack_particles.h"
void PlayerAttackEffect_EmitPaletteBaseTrail(u8 *);
void PlayerAttackEffect_EmitPaletteZeroTrail(u8 *);
void PlayerAttackEffect_EmitPaletteFiveTrail(u8 *);
void PlayerAttackEffect_EmitPaletteTwoTrail(u8 *);
void PlayerAttackEffect_EmitPaletteThreeTrail(u8 *);
void PlayerAttackEffect_EmitPaletteFourTrail(u8 *);
static void (*sPlayerAttackParticleHandlers[])(u8 *) = {
    PlayerAttackEffect_EmitPaletteBaseTrail,  PlayerAttackEffect_EmitPaletteZeroTrail,
    PlayerAttackEffect_EmitPaletteFiveTrail,  PlayerAttackEffect_EmitPaletteTwoTrail,
    PlayerAttackEffect_EmitPaletteThreeTrail, PlayerAttackEffect_EmitPaletteFourTrail,
};
extern s16 gSineTable[];

enum { DISPLAY_SPRITE_HIDDEN = 1 };
static inline s32 Divide4096(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}
static inline void CircleVector(struct ContactPosition *vector, s32 angle, s32 radius)
{
    vector->x = Divide4096(gSineTable[(angle + 64) & 255] * radius);
    vector->y = 0;
    vector->z = Divide4096(gSineTable[angle & 255] * radius);
}
struct SpriteRef {
    struct DisplaySequenceSprite *sprite;
};
static inline struct SpriteRef SpriteRef_FromSprite(struct DisplaySequenceSprite *sprite)
{
    struct SpriteRef ref;
    ref.sprite = sprite;
    return ref;
}
static inline u32 AddParticleFrame(u32 base, u32 frame)
{
    return frame + base;
}
static inline u32 StepParticles(struct DisplaySequenceSprite *owner,
                                struct DisplaySequenceState *state)
{
    u32 ended;
    const u16 *command;
    {
        u32 offset = DisplaySequence_GetIndex(state) << 1;
        const u16 *table;
        table = state->commands;
        command = (const u16 *)((u32)table + offset);
    }
    owner->frame = *command >> 6;
    {
        u32 first = state->flags & 1;
        if (first != (((*command & 0x30) >> 4) & 1))
            owner->flags |= 4;
        else
            owner->flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 8;
        else
            owner->flags &= ~8;
    }
    if (++state->elapsed >= state->duration) {
        state->elapsed = 0;
        if (state->flags & 4) {
            if (state->index == 0) {
                if (state->flags & 8)
                    state->elapsed = state->duration;
                else
                    state->index = state->frameCount - 1;
                ended = 1;
            } else {
                state->index--;
                ended = 0;
            }
        } else {
            if (++state->index >= state->frameCount) {
                if (state->flags & 8) {
                    state->elapsed = state->duration;
                    state->index = state->frameCount - 1;
                } else {
                    state->index = 0;
                }
                ended = 1;
            } else {
                ended = 0;
            }
        }
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(DisplaySequence_ReadCommand(command), 15);
        state->duration = (state->frameWeight * (s32)state->speed) >> 6;
        if (state->duration == 0)
            state->duration = 1;
    } else {
        ended = 0;
    }
    return ended;
}

void PlayerAttackEffect_UpdateParticles(struct AttackParticleEffect *p)
{
    struct ContactPosition delta;
    s32 i;
    struct DisplaySequenceSprite *spriteCursor;
    Callback_InvokeActor(p, sPlayerAttackParticleHandlers[p->element]);
    p->previous = p->current;
    p->current = 0;
    i = 0;
    for (spriteCursor = p->sprites; i < 16; ++spriteCursor, ++i) {
        struct AttackParticleSlot *slot = &p->slots[i];
        u32 old = slot->life;
        struct DisplaySequenceSprite *sprite = spriteCursor;
        if (old == 0)
            sprite->flags |= DISPLAY_SPRITE_HIDDEN;
        else {
            u32 time = old - 1;
            slot->life = time;
            if (slot->mode == 0) {
                u32 frame = 0;
                if (time == 0) {
                    slot->life = frame;
                    sprite->flags |= DISPLAY_SPRITE_HIDDEN;
                } else {
                    frame = old - 2;
                    if (frame > 2)
                        frame = 2;
                    sprite->frame = AddParticleFrame(slot->sequence, frame);
                }
            } else if (StepParticles(SpriteRef_FromSprite(sprite).sprite, &p->sequences[i])) {
                sprite->flags |= DISPLAY_SPRITE_HIDDEN;
                slot->life = 0;
            } else {
                slot->life = 5;
                if (*p->side)
                    slot->angle -= 60;
                else
                    slot->angle += 60;
                CircleVector(&delta, slot->angle, 16);
                sprite->position.x += delta.x;
                sprite->position.y += delta.y;
                sprite->position.z += delta.z;
            }
        }
    }
}
