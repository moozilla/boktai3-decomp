// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "display_animation.h"
#include "scene_vec.h"
#include "engine.h"
#include "ram.h"
extern u32 gUnk_02000560;
s32 Mod(s32, s32);
void Sound_PlaySong(u32);
void Collider_SetPosition(void *, void *, u32);
void DamageNumberDisplay_Show(void *, s32, u32, void *, void *, u32);
void SceneHud_SetTimedState(void *, s32, s32, s32, u32, s32);
void sub_08014634(s32, s32, void *, void *, void *, s32, s32);
void sub_082086B8(void);
void CannonTurret_FireAimedVolley(void);
void Anim_SetDurationScale(void *, u16);
static inline void CopyPosition(struct SceneVec *out, const struct SceneVec *in)
{
    *out = *in;
}
static inline u32 Paused(u32 mask)
{
    return (gEngineFlags | gScenePauseFlags) & mask;
}
struct ColliderView {
    u8 pad[6];
    u16 flags;
};
struct CannonTurret {
    u8 unknown0[0x18];
    u32 timer;
    u8 unknown1c[8];
    union {
        struct DisplaySequenceSprite sprite;
        struct {
            u8 unknown0[0x1c];
            struct SceneVec position;
        } spatial;
    } display;
    u8 graphics[0x1c];
    struct ColliderView collider;
    u8 unknown74[4];
    u8 damageOrigin[8];
    u8 damageVector[0x2f];
    u8 kind;
    u16 invulnerability;
    u8 unknownb2[0x56];
    void (*state)(void);
    struct DisplaySequenceState sequence;
    u8 unknown11c[0xc];
    s16 flash, unknown12a, damage, damaged, dead, health, alert, maxHealth;
    u8 unknown138[4];
    s16 hudKind;
    u8 unknown13e[6];
    s16 hudDuration;
    u8 unknown146[2];
    void *hud;
    u32 effect, savedEffect;
    u8 unknown154[0x10];
    void *resource;
};
struct EffectVector {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};
static inline u32 CannonTurret_RandomSample(const u16 *table)
{
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    return table[gRandomIndex];
}

static inline u8 CannonTurret_MaskedFlags(u8 value, u32 mask)
{
    mask &= value;
    return mask;
}
static inline u32 CannonTurret_StepAnimation(struct CannonTurret *owner)
{
    struct DisplaySequenceSprite *sprite = &owner->display.sprite;
    struct DisplaySequenceState *state = &owner->sequence;
    const volatile u16 *command;
    u32 ended;
    u32 duration;
    u32 flags;
    register u32 bit asm("r4");
    {
        u32 offset = state->index << 1;
        const volatile u16 *table;
        table = state->commands;
        command = (const volatile u16 *)(((u32)table) + offset);
    }
    sprite->frame = (*command) >> 6;
    {
        u8 input = state->flags;
        register u32 first asm("r2");
        bit = 1;
        first = bit;
        first &= input;
        if (first != ((((*command) & 0x30) >> 4) & bit))
            sprite->flags |= 4;
        else
            sprite->flags &= ~4;
    }
    {
        u8 input = state->flags;
        register u32 bit asm("r4");
        register u32 first asm("r2");
        bit = 2;
        first = bit;
        first &= input;
        first = (u8)first;
        if (first != ((((*command) & 0x30) >> 4) & bit))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }
    {
        u8 savedDuration;
        if (++state->elapsed >= (savedDuration = duration = state->duration)) {
            state->elapsed = 0;
            flags = state->flags;
            if (flags & 4) {
                u32 index = state->index;
                if (index == 0) {
                    u32 hold = 8;
                    hold &= flags;
                    if (hold) {
                        state->elapsed = savedDuration;
                    } else {
                        state->index = state->frameCount - 1;
                    }
                    ended = 1;
                } else {
                    state->index = index - 1;
                    ended = 0;
                }
            } else {
                u8 frameCount;
                u32 endFlag;
                if (++state->index >= (frameCount = state->frameCount)) {
                    endFlag = CannonTurret_MaskedFlags(flags, 8);
                    if (endFlag) {
                        state->elapsed = duration;
                        {
                            u32 lastIndex = frameCount - 1;
                            state->index = lastIndex;
                        }
                    } else {
                        state->index = 0;
                    }
                    ended = 1;
                } else {
                    ended = 0;
                }
            }
            {
                u32 offset = state->index << 1;
                const volatile u16 *table;
                table = state->commands;
                command = (const volatile u16 *)(((u32)table) + offset);
            }
            state->frameWeight = (*command) & 15;
            {
                s32 weight = state->frameWeight;
                s32 speed;
                s32 delay;
                speed = state->speed;
                delay = (speed * weight) >> 6;
                state->duration = delay;
                if (!((u8)delay))
                    state->duration = 1;
            }
        } else {
            ended = 0;
        }
    }
    return ended;
}

s32 CannonTurret_UpdateCombat(struct CannonTurret *p)
{
    struct SceneVec position;
    struct EffectVector velocity;
    struct EffectVector size;
    register struct ColliderView *collider asm("r6");
    u32 ended;
    if (Paused(0x400))
        goto paused;
    {
        u32 mask = 4;
        if (gUnk_02000560 & mask) {
        paused:
            return 0;
        }
    }
    Callback_InvokeActor(p, p->state);
    p->display.sprite.flags &= ~1;
    {
        register struct ColliderView *c asm("r4");
        if (p->dead == 0) {
            c = &p->collider;
            c->flags &= ~4;
            Collider_SetPosition(c, &p->display.spatial.position, 0);
        } else {
            c = &p->collider;
            c->flags |= 4;
        }
        collider = c;
    }
    if (p->damage > 0 && p->dead == 0) {
        p->health -= p->damage;
        p->effect = p->savedEffect;
        Sound_PlaySong(0x13e);
        if (p->damage > 0) {
            DamageNumberDisplay_Show(collider, p->damage, 0, p->damageOrigin, p->damageVector, 1);
            SceneHud_SetTimedState(p->hud, p->health, p->maxHealth, p->hudKind, p->kind == 4,
                                   p->hudDuration);
        }
        if (p->health <= 0) {
            const u16 *table;
            s32 count;
            p->dead = 1;
            p->invulnerability = 0;
            CopyPosition(&position, &p->display.spatial.position);
            {
                struct SceneVec *v = &position;
                v->y += 200;
            }
            velocity.x = -4;
            table = (const u16 *)0x0203B400;
            velocity.y = CannonTurret_RandomSample(table) & 7;
            velocity.z = -4;
            size.x = 24;
            size.y = (CannonTurret_RandomSample(table) & 7) + 3;
            size.z = 24;
            count = (CannonTurret_RandomSample(table) & 3) + 4;
            sub_08014634(count, 2, &position, &velocity, &size, 15, 15);
            Anim_RestartSequence(&p->sequence, p->resource, 10, 0, 0);
            AnimData_SelectPaletteBank(p->graphics, 0x1bc);
            p->flash = 0;
            p->state = sub_082086B8;
            p->timer = 0;
            Sound_PlaySong(0x52c);
        }
        p->flash = 8;
        p->damaged = 1;
        p->damage = 0;
    }
    if (Mod(p->timer, 240) == 0 && p->dead == 0 && p->state != CannonTurret_FireAimedVolley) {
        Anim_SetSequence(&p->sequence, p->resource, 9, 0, 8);
        Anim_SetDurationScale(&p->sequence, 32);
        p->alert = 1;
    }
    if (p->flash > 0) {
        AnimData_SelectPaletteBank(p->graphics, 0x192);
        p->flash--;
    } else
        AnimData_SelectPaletteBank(p->graphics, 0x1bc);
    if (p->invulnerability) {
        p->invulnerability--;
        if (((p->invulnerability) >> 2) & 1)
            p->display.sprite.flags |= 1;
        else
            p->display.sprite.flags &= ~1;
    }
    ended = CannonTurret_StepAnimation(p);
    if (ended && p->alert != 0 && p->dead == 0) {
        Anim_SetSequence(&p->sequence, p->resource, 8, 0, 0);
        p->alert = 0;
    }
    p->timer++;
}
