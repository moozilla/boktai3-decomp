// MATCHING_CONCESSION: register-pinning
#include "contact_swarm.h"
#include "player.h"
#include "engine.h"
#include "ram.h"
u32 Player_ConsumeStateEntry(struct Player *);
s32 Player_GetSmoothedDirection(struct Player *);
void Player_SetDirectionalVelocity(struct Player *, s32);
struct ReleaseAnimation {
    u8 pad[0x14C];
    struct ContactSwarmSprite sprite;
    u8 pad2[0x3FC - 0x14C - sizeof(struct ContactSwarmSprite)];
    struct DisplaySequenceState seq;
    const void *resource;
};
static inline s32 RandomSample(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}
static inline void Step_UpdateWaveringMovement(struct ContactSwarmSprite *sp,
                                               struct DisplaySequenceState *st)
{
    struct ContactSwarmSprite *sprite = sp;
    struct DisplaySequenceState *state = st;
    const volatile u16 *command;
    u32 duration;
    u32 flags;
    u32 bit;
    {
        u32 offset = state->index << 1;
        const volatile u16 *table;
        table = state->commands;
        command = (const volatile u16 *)((u32)table + offset);
    }
    sprite->frame = *command >> 6;
    {
        u32 input = state->flags;
        register u32 first asm("r1");
        u32 maskBit = 1;
        bit = maskBit;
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
        u32 bit;
        register u32 first asm("r1");
        bit = 2;
        asm("" : "+r"(bit));
        first = bit;
        first &= input;
        asm("" : "+r"(first));
        first = (u8)first;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }
    {
        u32 elapsed = state->elapsed + 1;
        register u32 mask asm("r5");
        register u32 temp asm("r1");
        register u32 savedDuration asm("r3");
        state->elapsed = elapsed;
        temp = 0xFFFF;
        asm("" : "+r"(temp));
        mask = temp;
        duration = state->duration;
        elapsed = (u16)elapsed;
        savedDuration = duration;
        if (elapsed >= duration) {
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
                } else {
                    state->index = index - 1;
                }
            } else {
                u32 index = state->index + 1;
                u32 frameCount;
                u32 endFlag;
                state->index = index;
                frameCount = state->frameCount;
                if ((index & mask) >= frameCount) {
                    endFlag = flags & 8;
                    asm("" : "+r"(endFlag));
                    endFlag = (u8)endFlag;
                    if (endFlag) {
                        state->elapsed = duration;
                        {
                            u32 lastIndex = frameCount - 1;
                            state->index = lastIndex;
                        }
                    } else {
                        state->index = 0;
                    }
                }
            }
            {
                u32 offset = state->index << 1;
                const volatile u16 *table;
                table = state->commands;
                command = (const volatile u16 *)((u32)table + offset);
            }
            state->frameWeight = *command & 15;
            {
                register s32 weight asm("r1") = state->frameWeight;
                s32 speed;
                speed = state->speed;
                speed = (speed * weight) >> 6;
                state->duration = speed;
                if (!(u8)speed)
                    state->duration = 1;
            }
        }
    }
}

static inline void Player_SetHeadingAndSide(struct Player *p, u32 heading, u8 side)
{
    p->heading = heading;
    p->side = side;
}
void Player_UpdateWaveringMovement(struct Player *p)
{
    u8 *timer;
    if (Player_ConsumeStateEntry(p))
        p->unk466[3] = 0;
    p->statusFlags &= ~1;
    timer = &p->unk466[3];
    if ((*timer) == 0) {
        s32 direction = Player_GetSmoothedDirection(p);
        s16 choice;
        if (direction & 1) {
            if (direction > 4) {
                p->heading = (8 - direction) >> 1;
                p->side = 1;
            } else {
                p->heading = direction >> 1;
                p->side = 0;
            }
            choice = RandomSample() & 7;
            if (choice <= 5) {
                p->facing = direction;
                p->unk466[3] = 9;
            } else if (choice <= 6) {
                p->facing = (direction + 7) & 7;
                p->unk466[3] = 3;
            } else {
                p->facing = (direction + 9) & 7;
                p->unk466[3] = 3;
            }
        } else {
            /* Preserve the dead literal carried across the original RNG path. */
            register u32 rngAuxiliary asm("r3") = 0x0403B714;
            choice = RandomSample() & 7;
            if (choice <= 5) {
                p->facing = direction;
                *timer = 9;
            } else {
                if (choice <= 6)
                    p->facing = (direction + 7) & 7;
                else
                    p->facing = (direction + 9) & 7;
                *timer = 3;
            }
            if (!(p->facing & 1)) {
                s32 sample = RandomSample();
                u32 facing = p->facing;
                s32 neighbor = ((sample & 1) << 1) + 7;
                direction = (facing + neighbor) & 7;
            } else
                direction = p->facing;
            asm("" : : "r"(rngAuxiliary));
            if (direction > 4) {
                p->heading = (8 - direction) >> 1;
                p->side = 1;
            } else {
                Player_SetHeadingAndSide(p, direction >> 1, 0);
            }
        }
    } else
        --(*timer);
    Player_SetDirectionalVelocity(p, 9);
    Anim_SetSequence(&((struct ReleaseAnimation *)p)->seq, ((struct ReleaseAnimation *)p)->resource,
                     0, p->heading, p->side);
    Step_UpdateWaveringMovement(&((struct ReleaseAnimation *)p)->sprite,
                                &((struct ReleaseAnimation *)p)->seq);
}
