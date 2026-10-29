// MATCHING_CONCESSION: register-pinning
#include "global.h"

#include "engine.h"
#include "contact_actor.h"
#include "bouncing_object.h"
extern const u8 gUnk_08605B68[];

u8 *TerrainModifiers_FindCellOverride(s32, s32);
s32 Div(s32, s32);
void Sound_PlaySong(u32 song);

struct BouncingTerrainDefinition {
    u8 shape;
    u8 unused;
    u16 flags;
};

static inline struct BouncingTerrainDefinition *BouncingTerrain_GetDefinition(s32 cell)
{
    u8 *definition = TerrainModifiers_FindCellOverride(cell, 1);
    if (definition)
        return (struct BouncingTerrainDefinition *)(definition + 4);
    return (struct BouncingTerrainDefinition *)(gTerrainMap->cells + (cell * 4 + 12));
}

static inline s32 BouncingTerrain_GetHeight(struct BouncingTerrainDefinition *definition,
                                            struct ContactPosition *position)
{
    u32 kind = definition->shape >> 4;
    s32 height = (definition->shape & 15) << 8;
    switch (kind) {
        case 1:
            height -= (u8)position->z;
            break;
        case 2:
            height -= (u8)position->x;
            break;
    }
    return height;
}

static inline s32 BouncingObject_TerrainHeight(s32 cell, struct ContactPosition *position)
{
    struct BouncingTerrainDefinition *definition = BouncingTerrain_GetDefinition(cell);
    return BouncingTerrain_GetHeight(definition, position);
}

static inline s32 BouncingTerrain_GetCell(struct ContactPosition *position)
{
    s32 x = position->x >> 8;
    s32 z = position->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

static inline void BouncingObject_SubtractPosition(struct ContactPosition *result,
                                                   const struct ContactPosition *left,
                                                   const struct ContactPosition *right)
{
    result->x = left->x - right->x;
    result->y = left->y - right->y;
    result->z = left->z - right->z;
}

static inline s32 BouncingObject_HorizontalDistanceSquared(struct ContactPosition *p)
{
    return p->x * p->x + p->z * p->z;
}

static inline void BouncingObject_SetCell(struct BouncingObject *object, s32 cell)
{
    object->mapCell = cell;
}

static inline void BouncingObject_ClearFlags(struct BouncingObject *object)
{
    register u32 offset asm("r2") = (u32) & ((struct BouncingObject *)0)->flags;
    *(u16 *)((u8 *)object + offset) = 0;
}

static inline void BouncingObject_Deactivate(struct BouncingObject *obj)
{
    s8 *index;
    {
        struct BouncingPool *pool = gBouncingPool;
        s32 id;
        u32 *used;
        index = &obj->index;
        id = *index;
        used = &pool->used;
        *used &= ~(1U << id);
    }
    obj->state = 0;
    Sprite_Remove(obj);
    Shadow_Destroy(obj->registration);
    Collider_Remove(&obj->removalCollider);
    *(u8 *)index = 255;
    BouncingObject_ClearFlags(obj);
    obj->timer = 0;
}

static inline void BouncingObject_ApplyGravity(struct BouncingObject *obj,
                                               struct ContactSwarmSprite *sprite)
{
    struct ContactPosition *position;
    if (obj->flags & 1) {
        s32 height = sprite->position.y;
        u32 ground;
        s32 currentCell = obj->mapCell;
        position = &sprite->position;
        ground = BouncingObject_TerrainHeight(currentCell, position);
        if ((u32)height > ground)
            obj->velocity.y -= 4;
    } else {
        struct ContactPosition rel;
        struct ContactPosition *difference = &rel;
        position = &sprite->position;
        BouncingObject_SubtractPosition(difference, &obj->origin, position);
        if (BouncingObject_HorizontalDistanceSquared(difference) > 0x3FFFF && obj->stateFrame <= 8)
            return;
        obj->flags |= 1;
        obj->velocity.y -= 4;
    }
}

static inline u16 *BouncingObject_MapCellAddress(struct BouncingObject *object)
{
    register u32 offset asm("r5") = (u32) & ((struct BouncingObject *)0)->mapCell;
    return (u16 *)((u8 *)object + offset);
}

static inline u16 BouncingObject_TerrainBlockingFlags(s32 cell)
{
    u16 flags = BouncingTerrain_GetDefinition(cell)->flags;
    return flags & 3;
}

static inline void BouncingObject_StepPhysics(struct BouncingObject *obj,
                                              struct ContactSwarmSprite *sprite)
{
    union {
        struct ContactPackedVector packed;
        struct ContactPosition position;
    } np;
    u16 *previousCell;
    struct ContactPosition *pos;
    struct ContactPosition *velocity;
    s32 cell, oldCell, ground2, ground3, speed;
    u32 cellFlags;
    previousCell = BouncingObject_MapCellAddress(obj);
    pos = &sprite->position;
    velocity = &obj->velocity;
    oldCell = *previousCell;
    Math_Atan2(velocity->x, velocity->z);
    ground2 = BouncingObject_TerrainHeight(oldCell, pos);

    if (velocity->x + velocity->z + velocity->y != 0) {
        if (pos->y <= ground2) {
            velocity->x = Div(6 * velocity->x, 10);
            velocity->y = -Div(4 * velocity->y, 10);
            velocity->z = Div(6 * velocity->z, 10);
            {
                s32 x = velocity->x;
                s32 z = velocity->z;
                s32 y = velocity->y;
                speed = x + z + y;
            }
            if (speed < 0)
                speed = -speed;
            if (speed <= 2) {
                velocity->x = 0;
                velocity->y = 0;
                velocity->z = 0;
            } else {
                Sound_PlaySong(0x166);
            }
            pos->y = ground2;
        }

        np.packed.x = pos->x + velocity->x;
        np.packed.y = pos->y + velocity->y;
        np.packed.z = pos->z + velocity->z;
        cell = BouncingTerrain_GetCell(&np.position);
        ground3 = BouncingObject_TerrainHeight(cell, &np.position);
        cellFlags = BouncingTerrain_GetDefinition(cell)->flags;

        if (oldCell != cell) {
            if (ground2 < ground3 || BouncingObject_TerrainBlockingFlags(cell) != 0) {
                velocity->x = -Div(5 * velocity->x, 10);
                velocity->z = -Div(5 * velocity->z, 10);
                Sound_PlaySong(0x166);
            }
        }

        if (!(ground3 > 0 && (cellFlags & 0x40) == 0) && np.position.y <= ground3) {
            BouncingObject_Deactivate(obj);
            return;
        }

        pos->x += velocity->x;
        pos->y += velocity->y;
        pos->z += velocity->z;
    }
}

static inline u32 BouncingObject_StepPlayback(struct ContactSwarmSprite *sprite,
                                              struct DisplaySequenceState *state)
{
    const volatile u16 *command; /* preserve observed packed-command reads */
    u32 ended, duration, flags, bit;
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
        u32 mask;
        u32 sourceMask;
        register u32 savedDuration asm("r3");
        state->elapsed = elapsed;
        asm("" : "=r"(sourceMask), "=&r"(mask) : "0"(0xFFFF), "1"(0xFFFF));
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
                    ended = 1;
                } else {
                    state->index = index - 1;
                    ended = 0;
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
                    ended = 1;
                } else {
                    ended = 0;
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
        } else {
            ended = 0;
        }
    }
    return ended;
}

static inline void BouncingObject_Blink(struct BouncingPool *pool, struct BouncingObject *obj)
{
    u32 timer;
    s32 idx;
    u16 savedElapsed, savedIndex;
    u8 animation;
    u8 *animationSlot;
    if (obj->animationDelay != 0) {
        obj->animationDelay--;
    } else {
        timer = obj->timer;
        if (timer <= 0x1D)
            idx = 3;
        else if (timer <= 0x31)
            idx = 2;
        else if (timer <= 0x59)
            idx = 1;
        else
            return;
        savedElapsed = obj->sequence.elapsed;
        savedIndex = obj->sequence.index;
        animationSlot = &obj->animation;
        if (*animationSlot == 1) {
            Anim_SetSequence(&obj->sequence, pool->sequenceResource, 2, 0, 0);
            animation = 2;
        } else {
            Anim_SetSequence(&obj->sequence, pool->sequenceResource, 1, 0, 0);
            animation = 1;
        }
        *animationSlot = animation;
        obj->sequence.elapsed = savedElapsed;
        obj->sequence.index = savedIndex;
        obj->animationDelay = gUnk_08605B68[idx];
    }
}

// confidence=low: per-frame update of one bouncing object (ground contact, velocity, sequence, timer)
void sub_08068BE4(struct BouncingPool *pool, struct BouncingObject *obj)
{
    struct ContactSwarmSprite *sprite = &obj->sprite;
    struct ContactPosition *position;

    if (obj->enter) {
        sprite->flags &= ~1;
        obj->stateFrame = 0;
        obj->enter = 0;
    }

    BouncingObject_SetCell(obj, BouncingTerrain_GetCell(&obj->sprite.position));

    BouncingObject_ApplyGravity(obj, sprite);
    BouncingObject_StepPhysics(obj, sprite);
    position = &obj->sprite.position;

    Collider_SetPosition(&obj->removalCollider, position, 0);
    if (obj->collisionDelay != 0) {
        obj->collisionDelay--;
    } else {
        Collider_SetPosition(&obj->bodyCollider, position, 0);
        Collider_Refresh(&obj->bodyCollider);
    }

    BouncingObject_Blink(pool, obj);
    BouncingObject_StepPlayback(sprite, &obj->sequence);

    obj->stateFrame++;
    if (obj->timer != 0) {
        obj->timer--;
    } else {
        obj->state = 2;
        obj->enter = 1;
    }
}
