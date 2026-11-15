// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "ram.h"
// confidence=low: hit callback slows this departure action.
struct Frames {
    u16 *data;
    u8 flags, count, multiplier, duration;
    u16 index, pad, rate, timer;
};
struct Render {
    u32 flags;
    u8 pad[12];
    u16 tile;
};
/* Tentative display and hit-sensitive departure fields. */
struct HitDepartureDrawable {
    struct Render sprite;
    u8 unknown14[0x18];
    struct Frames sequence;
    s32 sequenceId, ended, mode;
};
struct HitDepartureActor {
    u8 unknown0[0xAF], advance, unknownB0, entered;
    u8 unknownB2[0x1C6];
    s16 screenX;
    u8 unknown27A[0xE];
    s32 randomOffset;
    u8 unknown28C[4];
    s32 field290, targetX, field298;
    u8 unknown29C[0x24];
    struct HitDepartureDrawable foreground;
    u8 unknown308[0x88];
    void *sequenceResource;
    u32 unknown394;
    s32 phase;
    u32 unknown39C;
    void *player;
    u8 unknown3A4[0x1EC];
    s32 trackingState;
    u8 unknown594[0x2E];
    s16 hitCountdown;
};
int Anim_SetSequence(struct Frames *, void *, u16, int, int);
int Anim_RestartSequence(struct Frames *, void *, u16, int, int);
void Sound_PlaySong(int);
void SceneMover_ApproachScreenX(void *, int);
void ActorDisplay_UpdateScreenAnchor(void *);
void ActorDisplay_UpdateForegroundSprite(void *);
void ActorDisplay_UpdateAccentSprite(void *);
void SceneActors_EmitPeriodicParticles(void *, int);
int SceneMover_StepPastScreenX(void *, int, int);
int Player_GetHorizontalVelocity(void *);
void Player_GetWorldPosition(int, void *);
extern const u16 gUnk_086141BC[];
static inline int RandomValue(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gUnk_086141BC[gEffectRandomTableIndex];
}
static inline void StepPlayback(struct Frames *state, struct Render *sprite, u32 firstBit)
{
    const u16 *command;
    u32 duration;
    u32 flags;
    {
        u32 offset = state->index << 1;
        const u16 *table;
        table = state->data;
        command = (const u16 *)((u32)table + offset);
    }
    sprite->tile = *command >> 6;
    {
        u32 input = state->flags;
        register u32 first asm("r1");
        u32 maskBit = firstBit;
        u32 bit = maskBit;
        asm("" : "+r"(bit));
        first = bit;
        first &= input;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 4;
        else
            sprite->flags &= ~4;
    }
    {
        u32 input = state->flags;
        register u32 bit asm("r3");
        register u32 first asm("r1");
        bit = 2;
        first = bit;
        first &= input;
        first = (u8)first;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }
    {
        u32 timer = state->timer + 1;
        u32 mask;
        register u32 temp asm("r1");
        register u32 savedDuration asm("r3");
        state->timer = timer;
        temp = 0xFFFF;
        asm("" : "+r"(temp));
        mask = temp;
        asm("" : "+&r"(mask) : "r"(temp));
        duration = state->duration;
        timer = (u16)timer;
        savedDuration = duration;
        if (timer >= duration) {
            state->timer = 0;
            flags = state->flags;
            if (flags & 4) {
                u32 index = state->index;
                if (index == 0) {
                    u32 hold = 8;
                    hold &= flags;
                    if (hold) {
                        state->timer = savedDuration;
                    } else {
                        state->index = state->count - 1;
                    }
                } else {
                    state->index = index - 1;
                }
            } else {
                u32 index = state->index + 1;
                u32 count;
                u32 endFlag;
                state->index = index;
                count = state->count;
                if ((index & mask) >= count) {
                    endFlag = flags & 8;
                    asm("" : "+r"(endFlag));
                    endFlag = (u8)endFlag;
                    if (endFlag) {
                        state->timer = duration;
                        {
                            u32 lastIndex = count - 1;
                            state->index = lastIndex;
                        }
                    } else {
                        state->index = 0;
                    }
                }
            }
            {
                u32 offset = state->index << 1;
                const u16 *table;
                table = state->data;
                command = (const u16 *)((u32)table + offset);
            }
            {
                u32 value = *command;
                u32 low = 15;
                low &= value;
                state->multiplier = low;
            }
            {
                register s32 weight asm("r1") = state->multiplier;
                s32 rate;
                rate = state->rate;
                rate = (rate * weight) >> 6;
                state->duration = rate;
                if (!(u8)rate)
                    state->duration = 1;
            }
        }
    }
}

// confidence=low: phase meanings inferred from state entry and motion calls.
void SceneActors_UpdateHitSensitiveDeparture(struct HitDepartureActor *arg, int time)
{
    struct HitDepartureActor *p = arg;
    int tick = time;
    struct HitDepartureActor *base = p;
    u8 *enter;
    enter = &p->entered;
    if (*enter) {
        struct Frames *f;
        struct Render *r;
        register int zero = 0;
        *enter = zero;
        r = &p->foreground.sprite;
        p->field298 = 0;
        p->field290 = 0;
        p->targetX = 40;
        ((struct HitDepartureDrawable *)r)->sequenceId = 2;
        f = &p->foreground.sequence;
        Anim_SetSequence(f, p->sequenceResource, 2, 0, 0);
        StepPlayback(f, r, 1);
        {
            register u32 offset asm("r2") = (u32) & ((struct HitDepartureActor *)0)->phase;
            s32 *slot;
            slot = (s32 *)((u8 *)base + offset);
            asm("" : : "r"(offset));
            *slot = 0;
        }
        Sound_PlaySong(0x586);
    }
    switch ((u32)base->phase) {
        case 0:
            if (tick > 90) {
                struct Frames *f;
                struct Render *r;
                register u32 one asm("r5");
                s32 *mode = &base->foreground.mode;
                one = 1;
                *mode = one;
                base->foreground.sequenceId = 3;
                f = &base->foreground.sequence;
                Anim_SetSequence(f, base->sequenceResource, 3, 0, 0);
                r = &base->foreground.sprite;
                StepPlayback(f, r, one);
                base->phase = 1;
            }
            base->randomOffset = RandomValue() & 1;
            goto moving;

        case 1: {
            register s32 phaseTick = tick;
            asm("" : "+r"(phaseTick));
            if (phaseTick > 150) {
                base->foreground.mode = 0;
                base->phase = 2;
                base->targetX = 160;
            }
            base->randomOffset = RandomValue() & 3;
        moving:
            SceneMover_ApproachScreenX(p, base->targetX);

            ActorDisplay_UpdateScreenAnchor(p);
            ActorDisplay_UpdateForegroundSprite(p);
            ActorDisplay_UpdateAccentSprite(p);
            SceneActors_EmitPeriodicParticles(p, tick);
            break;
        }

        case 2: {
            int velocity = Player_GetHorizontalVelocity(base->player);
            s16 position[8];
            if (velocity < 0x6000)
                velocity = 0x6000;
            if (base->hitCountdown > 0)
                velocity >>= 1;
            SceneMover_StepPastScreenX(p, base->targetX, velocity);
            base->randomOffset = RandomValue() & 7;
            ActorDisplay_UpdateScreenAnchor(p);
            ActorDisplay_UpdateForegroundSprite(p);
            ActorDisplay_UpdateAccentSprite(p);
            SceneActors_EmitPeriodicParticles(p, tick);
            if (base->foreground.ended)
                base->foreground.mode = 1;
            Player_GetWorldPosition(0, position);
            if (base->screenX > 159 || tick > 420) {
                base->foreground.mode = 0;
                base->foreground.sequenceId = 3;
                base->foreground.sequence.flags |= 4;
                Anim_RestartSequence(&base->foreground.sequence, base->sequenceResource,
                                     (u16)base->foreground.sequenceId, 0, 0);
                base->targetX = 60;
                base->phase = 4;
            } else if (base->trackingState == 1) {
                base->targetX = 60;
                base->phase = 3;
            }
            break;
        }

        case 3:
            SceneMover_ApproachScreenX(p, base->targetX);
            base->randomOffset = RandomValue() & 1;
            ActorDisplay_UpdateScreenAnchor(p);
            ActorDisplay_UpdateForegroundSprite(p);
            ActorDisplay_UpdateAccentSprite(p);
            SceneActors_EmitPeriodicParticles(p, tick);
            base->foreground.mode = 0;
            base->foreground.sequenceId = 3;
            base->foreground.sequence.flags |= 4;
            Anim_RestartSequence(&base->foreground.sequence, base->sequenceResource,
                                 (u16)base->foreground.sequenceId, 0, 0);
            base->phase = 4;
            base->targetX = 60;
            break;

        case 4:
            SceneMover_ApproachScreenX(p, base->targetX);
            base->foreground.sequence.flags |= 4;
            base->randomOffset = RandomValue() & 1;
            ActorDisplay_UpdateScreenAnchor(p);
            ActorDisplay_UpdateForegroundSprite(p);
            ActorDisplay_UpdateAccentSprite(p);
            SceneActors_EmitPeriodicParticles(p, tick);
            if (base->foreground.ended) {
                base->foreground.sequence.flags &= ~4;
                p->advance = 1;
            }
            break;
    }
}
