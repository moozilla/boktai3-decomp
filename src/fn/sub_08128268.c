// MATCHING_CONCESSION: register-pinning
#include "global.h"

struct FragmentVector {
    union {
        struct {
            s16 x, y, z, pad;
        } point;
        u32 words[2];
    } data;
};
struct FragmentSequence {
    const u16 *commands;
    u8 flags, frameCount, frameWeight, duration;
    u16 index, unk_0A, speed, elapsed;
};
struct FragmentSprite {
    u32 flags;
    u8 unk_04[0xc];
    u16 frame;
    u8 unk_12[0xa];
    struct FragmentVector position;
    u8 unk_24[8];
};
struct FragmentBurst {
    struct FragmentSprite sprites[4];
    struct FragmentSequence sequences[4];
    struct FragmentVector origin, position;
    u8 collider[0x54];
    u16 age;
    u8 state;
    s8 slot;
    u32 completionScript;
    u16 timer;
    u8 enter;
};
struct FragmentBurstPool {
    u8 unk_00[0x34];
    void *sequences;
};
extern const s16 gUnk_086149C4[];
void Anim_SetSequence(void *, void *, u32, u32, u32);
void Collider_SetPosition(void *, void *, u32);
void Collider_Refresh(void *);
static inline s32 TruncateScale(s32 x)
{
    return x >= 0 ? x >> 12 : -((-x) >> 12);
}
/* Returns the generated Z component for the position update. */
static inline s32 BuildRadialOffset(struct FragmentVector *out, s32 angle, s32 scale)
{
    s32 z;
    out->data.point.x = TruncateScale(gUnk_086149C4[(angle + 64) & 255] * scale);
    out->data.point.y = 0;
    {
        u32 index = 255;
        index &= angle;
        z = TruncateScale(gUnk_086149C4[index] * scale);
        out->data.point.z = z;
    }
    return z;
}
/* Tentative: animate four radial burst sprites and advance after the last sequence ends. */
void FragmentBurst_UpdateRadialAnimation(struct FragmentBurstPool *pool, struct FragmentBurst *p)
{
    s32 i;
    u32 ended;
    struct FragmentVector *position;
    u32 unitBit;
    register u32 endMask asm("r12");
    if (p->enter) {
        struct FragmentVector offset;
        struct FragmentVector *offsetPtr;
        struct FragmentSprite *sprite;
        i = 0;
        position = &p->position;
        offsetPtr = &offset;
        sprite = p->sprites;
        for (; i < 4; i++) {
            u32 flipX, flipY;
            s32 offsetZ;
            sprite->flags &= ~0x10;
            {
                register const struct FragmentVector *source asm("r2") = position;
                u32 first = source->data.words[0];
                u32 second = source->data.words[1];
                sprite->position.data.words[0] = first;
                sprite->position.data.words[1] = second;
            }
            offsetZ = BuildRadialOffset(offsetPtr, i << 6, 128);
            sprite->position.data.point.x = offsetPtr->data.point.x + sprite->position.data.point.x;
            sprite->position.data.point.y = offsetPtr->data.point.y + sprite->position.data.point.y;
            {
                u32 positionZ = (u16)sprite->position.data.point.z;
                sprite->position.data.point.z = offsetZ + positionZ;
            }
            switch (i) {
                case 0:
                    flipX = 2;
                    flipY = 0;
                    break;
                case 1:
                    flipX = 2;
                    flipY = 1;
                    break;
                case 2:
                    flipX = 0;
                    flipY = 1;
                    break;
                default:
                    flipX = 0;
                    flipY = 0;
                    break;
            }
            Anim_SetSequence(&p->sequences[i], pool->sequences, 16, 0, flipX | flipY);
            sprite->flags &= ~1;
            sprite++;
        }
        p->timer = 0;
        p->enter = 0;
    }
    i = 0;
    position = &p->position;
    unitBit = 1;
    endMask = 8;
    for (; i < 4; i++) {
        register struct FragmentSprite *owner asm("r4") = &p->sprites[i];
        struct FragmentSequence *state = &p->sequences[i];
        const volatile u16 *command;
        u32 duration;
        register u32 flags asm("r1");
        command = state->commands + state->index;
        owner->frame = (*command) >> 6;
        {
            register u32 input asm("r0") = state->flags;
            u32 first;

            first = unitBit;
            first &= input;
            if (first != ((((*command) & 0x30) >> 4) & unitBit))
                owner->flags |= 4;
            else
                owner->flags &= ~4;
        }
        {
            u32 input = state->flags;
            u32 bit;
            register u32 first asm("r1");
            bit = 2;

            first = bit;
            first &= input;

            first = (u8)first;
            if (first != ((((*command) & 0x30) >> 4) & bit))
                owner->flags |= endMask;
            else
                owner->flags &= ~8;
        }
        {
            u32 elapsed = ++state->elapsed;
            u8 savedDuration;

            duration = state->duration;
            elapsed = (u16)elapsed;
            savedDuration = duration;
            if (elapsed >= duration) {
                state->elapsed = 0;
                flags = state->flags;
                if (flags & 4) {
                    u16 index = state->index;
                    if (index == 0) {
                        u32 hold = endMask;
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
                    u32 endFlag;
                    if (++state->index >= state->frameCount) {
                        endFlag = flags & endMask;

                        endFlag = (u8)endFlag;
                        if (endFlag) {
                            state->elapsed = duration;
                            {
                                u32 lastIndex = state->frameCount - 1;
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
                command = state->commands + state->index;
                state->frameWeight = (*command) & 15;
                {
                    s32 weight = state->frameWeight;
                    s32 speed;
                    speed = state->speed;
                    speed *= weight;
                    speed >>= 6;
                    state->duration = speed;
                    if (!((u8)speed))
                        state->duration = unitBit;
                }
            } else {
                ended = 0;
            }
        }
    }
    Collider_SetPosition(p->collider, position, 0);
    Collider_Refresh(p->collider);
    if (ended) {
        p->state = 3;
        p->enter = 1;
    } else {
        p->timer++;
    }
}
