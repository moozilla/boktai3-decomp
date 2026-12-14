#include "global.h"
#include "engine/ram.h"
#include "scene/collision/contact_collider.h"
#include "scene/collision/collision_response.h"
#include "system/game_state/game_state.h"
#include "engine/video/render.h"
#include "scene/collision/contact_collider_manager.h"

void Collider_Register(struct ContactCollider *n)
{
    struct ContactCollider *p;
    if (gColliderManager == 0)
        return;
    p = gColliderManager->source;
    while ((p = p->next) != 0)
        if (p == n)
            return;
    gColliderManager->sourceTail->next = n;
    n->next = 0;
    gColliderManager->sourceTail = n;
    gColliderManager->sourceCount++;
}

void Collider_InsertPriorityList(struct ContactCollider *node)
{
    struct ContactCollider *entry;
    if (!gColliderManager)
        return;
    for (entry = gColliderManager->pending->next; entry; entry = entry->next) {
        if (entry == node)
            return;
    }
    entry = gColliderManager->pending;
    node->next = entry->next;
    entry->next = node;
    gColliderManager->pendingCount++;
}

void Collider_Refresh(struct ContactCollider *collider)
{
    if (collider->flags & 0x2000) {
        if ((collider->flags & CONTACT_COLLIDER_DISABLED) == 0)
            Collider_InsertPriorityList(collider);
    } else
        Collider_Register(collider);
}

void Collider_Remove(struct ContactCollider *n)
{
    struct ContactCollider *prev, *cur;
    if (gColliderManager == 0)
        return;
    prev = gColliderManager->source;
    cur = prev->next;
    while (cur) {
        if (cur == n) {
            if (cur == gColliderManager->sourceTail)
                gColliderManager->sourceTail = prev;
            prev->next = cur->next;
            gColliderManager->sourceCount--;
            break;
        }
        prev = cur;
        cur = cur->next;
    }
}

void Collider_Init(struct ContactCollider *collider, u16 id, u32 flags, u32 value, u32 contactFlags,
                   const struct ContactPosition *size, const struct ContactPosition *offset)
{
    collider->flags = flags;
    collider->collisionId = id;
    collider->unknown8 = value;
    collider->contactFlags = contactFlags;
    if (size != NULL)
        collider->bounds = *size;
    else {
        collider->bounds.x = 0;
        collider->bounds.y = 0;
        collider->bounds.z = 0;
    }
    if (offset != NULL)
        collider->offset = *offset;
    else {
        collider->offset.x = 0;
        collider->offset.y = 0;
        collider->offset.z = 0;
    }
    collider->costFlags = 0;
    collider->cost = 0;
    collider->statRewardFlags = 0;
    collider->reactionFlags = 0;
    collider->responseParameter = 0;
    collider->callback = NULL;
    collider->unknown47 = 1;
    collider->damageScale = 64;
}

void Collider_SetPosition(struct ContactCollider *collider, struct ContactPosition *position,
                          u16 value)
{
    collider->position.x = position->x;
    collider->position.y = position->y;
    collider->position.z = position->z;
    collider->unknown8 = value;
}

void Collider_SetSegment(struct ContactCollider *collider, struct ContactPosition *start,
                         struct ContactPosition *end, u16 value)
{
    collider->position = *start;
    collider->offset = *end;
    collider->unknown8 = value;
}

void Collider_SetAttackPowerAndForce(struct ContactCollider *collider, u16 power, u16 force)
{
    collider->unknown3C = power;
    collider->responseParameter = force;
}

void Collider_SetAttackProperties(struct ContactCollider *collider, s32 power, s32 knockbackPower,
                                  s32 weakness, u32 attributes, s32 invincibilityFrames)
{
    collider->unknown3C = power;
    collider->responseParameter = knockbackPower;
    collider->statRewardFlags = weakness;
    collider->reactionFlags = attributes;
    collider->responseValue = invincibilityFrames;
}

void Collider_SetContactMode(struct ContactCollider *collider, u8 scale)
{
    collider->damageScale = scale;
}

void Collider_SetBodyProperties(void *raw, u16 power, u32 reactionFlags, u32 rewardFlags)
{
    struct ContactCollider *collider = raw;
    collider->unknown3C = power;
    collider->reactionFlags = reactionFlags;
    collider->statRewardFlags = rewardFlags;
}

void Collider_SetCallback(struct ContactCollider *collider,
                          void (*callback)(struct ContactCollider *, struct ContactCollider *,
                                           void *),
                          void *owner)
{
    collider->callback = callback;
    collider->owner = owner;
}

int abs(int);
s32 Div(s32, s32);

static inline s32 ScaleSigned(s32 value)
{
    if (value >= 0)
        value >>= 6;
    else
        value = -(-value >> 6);
    return value;
}

static inline void ApplyDamageScales(struct ContactCollider *attacker,
                                     struct ContactCollider *defender)
{
    if (attacker->damageScale != 64) {
        if (attacker->statRewardFlags == 16) {
            s32 factor = gGameState->sunLevel;
            defender->cost += Div((defender->cost << 1) * factor, 100);
        } else
            defender->cost = ScaleSigned(defender->cost * attacker->damageScale);
    }
    if (defender->damageScale != 64)
        defender->cost = ScaleSigned(defender->cost * defender->damageScale);
    if (!defender->cost)
        defender->cost = 1;
}

static inline void ApplyBackAttackBonus(struct ContactCollider *attacker,
                                        struct ContactCollider *defender, u32 amount)
{
    if ((defender->flags & 0x100) && (attacker->flags & 0x100)) {
        s32 delta = defender->direction - attacker->direction;
        if (delta < 0)
            delta = -delta;
        if (delta <= 32) {
            defender->cost += amount >> 2;
            defender->costFlags |= 8;
        }
    }
}

void Collision_CalculateDamageResponse(struct ContactCollider *attacker,
                                       struct ContactCollider *defender)
{
    u32 damage;
    u32 defense, kind, attack;
    if (defender->cost)
        return;
    if (ContactCollider_TestReactionFlags(attacker, 0x1000))
        damage = attacker->unknown3C;
    else
        damage = attacker->unknown3C;
    if ((s32)damage <= 0)
        damage = 1;
    attack = attacker->reactionFlags;
    if (attack & 0x2000)
        defense = 0;
    else
        defense = defender->reactionFlags & 63;
    kind = defender->statRewardFlags & 63;
    if (attack & 64) {
        defender->cost = 0;
        defender->costFlags = 1;
        ApplyBackAttackBonus(attacker, defender, defender->cost);
    } else if (attack & 63) {
        if (kind & attack) {
            u32 step = (damage * 5) >> 5; /* 5/32 of the power */
            defender->cost = damage + step * 5;
            defender->costFlags = 4;
        } else if (defense & attack) {
            u32 step = (damage * 5) >> 5;
            defender->cost = damage - step * 5;
            defender->costFlags = 2;
        } else {
            defender->cost = damage + ((damage * 5) >> 5);
            defender->costFlags = 1;
        }
        ApplyBackAttackBonus(attacker, defender, damage);
        ApplyDamageScales(attacker, defender);
    } else {
        defender->cost = damage;
        defender->costFlags = 1;
        ApplyBackAttackBonus(attacker, defender, damage);
        ApplyDamageScales(attacker, defender);
    }
}

// Computes the damage `def` takes from `atk` (attribute vs. resistance), once per hit.

int abs(int);
void Collision_CalculateElementalResponse(struct ContactCollider *atk, struct ContactCollider *def)
{
    s32 dmg;
    u32 attr, defAttr, resist;

    if (def->cost != 0)
        return;
    if (ContactCollider_TestReactionFlags(atk, 0x1000))
        dmg = atk->unknown3C;
    else
        dmg = atk->unknown3C - def->unknown3C;
    if (dmg <= 0)
        dmg = 1;
    attr = atk->reactionFlags;
    if (attr & 0x2000)
        defAttr = 0;
    else
        defAttr = def->reactionFlags & 0x7F;
    resist = def->statRewardFlags & 0x7F;
    attr &= 0x7F;
    if (attr == 0) {
        def->cost = dmg;
        def->costFlags = 1;
    } else if (defAttr == 0) {
        def->cost = (dmg * 5) >> 2;
        def->costFlags = 1;
    } else if (defAttr == 0x40) {
        def->cost = (dmg * 3) >> 2;
        def->costFlags = 2;
    } else if (attr == 0x40) {
        def->cost = (dmg * 5) >> 2;
        def->costFlags = 1;
    } else if (defAttr & attr) {
        def->cost = (dmg * 3) >> 2;
        def->costFlags = 2;
    } else if (resist & attr) {
        def->cost = (dmg * 3) >> 1;
        def->costFlags = 4;
    } else {
        def->cost = (dmg * 5) >> 2;
        def->costFlags = 1;
    }
    if ((def->flags & 0x100) && (atk->flags & 0x100)) {
        if (abs(def->direction - atk->direction) <= 32) {
            def->cost = (def->cost * 3u) >> 1;
            def->costFlags |= 8;
        }
    }
    if (def->cost == 0)
        def->cost = 1;
}

// Collider contact helper: the push-out offset along the side `pusher` faces (+x, +z, -x, -z)

// that separates box `pusher` from box `pushed`.

void Collider_CalculateFacingSeparation(struct ContactCollider *pusher,
                                        struct ContactCollider *pushed, struct ContactPosition *out)
{
    s32 side = ((pusher->direction + 0x20) & 0xFF) >> 6;

    if (side == 0) {
        out->x = pusher->x + pusher->bounds.x + pushed->bounds.x - pushed->x;
        out->y = 0;
        out->z = 0;
    } else if (side == 1) {
        out->x = 0;
        out->y = 0;
        out->z = pusher->z + pusher->bounds.z + pushed->bounds.z - pushed->z;
    } else if (side == 2) {
        out->x = pusher->x - pusher->bounds.x - pushed->bounds.x - pushed->x;
        out->y = 0;
        out->z = 0;
    } else {
        out->x = 0;
        out->y = 0;
        out->z = pusher->z - pusher->bounds.z - pushed->bounds.z - pushed->z;
    }
}

// Builds a center/half-extent box from two corner points.

static inline s32 Half(s16 n)
{
    if (n >= 0)
        return n >> 1;
    return (s16) - ((-n) >> 1);
}

static inline s16 Abs16(s16 v)
{
    return v < 0 ? -v : v;
}

void Collider_BuildSegmentBounds(struct ContactPosition *start, struct ContactPosition *end,
                                 struct ContactCollider *box)
{
    u16 halfSpan;
    halfSpan = Half(start->x - end->x);
    box->x = Half(start->x + end->x);
    box->bounds.x = Abs16(halfSpan);
    halfSpan = Half(start->y - end->y);
    box->y = Half(start->y + end->y);
    box->bounds.y = Abs16(halfSpan);
    halfSpan = Half(start->z - end->z);
    box->z = Half(start->z + end->z);
    box->bounds.z = Abs16(halfSpan);
    box->offset.x = 0;
    box->offset.y = 0;
    box->offset.z = 0;
}

// Clips segment segmentStart->segmentEnd against the box (boxCenter, halfSize) on its near

// face along axis 0; writes the hit point to out (planeHit on the axis, firstCross and secondCross on the others) and returns 1 when the

// interpolated axes 1 and 2 fall inside the box.

u32 Collider_TestSegmentXAxis(s16 *segmentStart, s16 *segmentEnd, s16 *boxCenter, s16 *halfSize,
                              s16 *out)
{
    s16 start = segmentStart[0];
    s16 delta = segmentEnd[0] - start;
    s16 planeHit, firstCross, secondCross;
    s16 center;

    if (delta == 0)
        return 0;
    center = boxCenter[0];
    if (center < start) {
        planeHit = center + halfSize[0];
        if (planeHit > start)
            planeHit = start;
    } else {
        planeHit = center - halfSize[0];
        if (planeHit < start)
            planeHit = start;
    }
    firstCross =
        segmentStart[1] + Div((segmentEnd[1] - segmentStart[1]) * (planeHit - start), delta);
    if (firstCross < boxCenter[1] - halfSize[1] || firstCross > boxCenter[1] + halfSize[1])
        return 0;
    secondCross =
        segmentStart[2] + Div((segmentEnd[2] - segmentStart[2]) * (planeHit - start), delta);
    if (secondCross < boxCenter[2] - halfSize[2] || secondCross > boxCenter[2] + halfSize[2])
        return 0;
    out[0] = planeHit;
    out[1] = firstCross;
    out[2] = secondCross;
    return 1;
}

// Clips segment segmentStart->segmentEnd against the box (boxCenter, halfSize) on its near

// face along axis 1; writes the hit point to out (planeHit on the axis, firstCross and secondCross on the others) and returns 1 when the

// interpolated axes 2 and 0 fall inside the box.

u32 Collider_TestSegmentYAxis(s16 *segmentStart, s16 *segmentEnd, s16 *boxCenter, s16 *halfSize,
                              s16 *out)
{
    s16 start = segmentStart[1];
    s16 delta = segmentEnd[1] - start;
    s16 planeHit, firstCross, secondCross;
    s16 center;

    if (delta == 0)
        return 0;
    center = boxCenter[1];
    if (center < start) {
        planeHit = center + halfSize[1];
        if (planeHit > start)
            planeHit = start;
    } else {
        planeHit = center - halfSize[1];
        if (planeHit < start)
            planeHit = start;
    }
    firstCross =
        segmentStart[2] + Div((segmentEnd[2] - segmentStart[2]) * (planeHit - start), delta);
    if (firstCross < boxCenter[2] - halfSize[2] || firstCross > boxCenter[2] + halfSize[2])
        return 0;
    secondCross =
        segmentStart[0] + Div((segmentEnd[0] - segmentStart[0]) * (planeHit - start), delta);
    if (secondCross < boxCenter[0] - halfSize[0] || secondCross > boxCenter[0] + halfSize[0])
        return 0;
    out[1] = planeHit;
    out[2] = firstCross;
    out[0] = secondCross;
    return 1;
}

// Clips segment segmentStart->segmentEnd against the box (boxCenter, halfSize) on its near

// face along axis 2; writes the hit point to out (planeHit on the axis, firstCross and secondCross on the others) and returns 1 when the

// interpolated axes 0 and 1 fall inside the box.

u32 Collider_TestSegmentZAxis(s16 *segmentStart, s16 *segmentEnd, s16 *boxCenter, s16 *halfSize,
                              s16 *out)
{
    s16 start = segmentStart[2];
    s16 delta = segmentEnd[2] - start;
    s16 planeHit, firstCross, secondCross;
    s16 center;

    if (delta == 0)
        return 0;
    center = boxCenter[2];
    if (center < start) {
        planeHit = center + halfSize[2];
        if (planeHit > start)
            planeHit = start;
    } else {
        planeHit = center - halfSize[2];
        if (planeHit < start)
            planeHit = start;
    }
    firstCross =
        segmentStart[0] + Div((segmentEnd[0] - segmentStart[0]) * (planeHit - start), delta);
    if (firstCross < boxCenter[0] - halfSize[0] || firstCross > boxCenter[0] + halfSize[0])
        return 0;
    secondCross =
        segmentStart[1] + Div((segmentEnd[1] - segmentStart[1]) * (planeHit - start), delta);
    if (secondCross < boxCenter[1] - halfSize[1] || secondCross > boxCenter[1] + halfSize[1])
        return 0;
    out[2] = planeHit;
    out[0] = firstCross;
    out[1] = secondCross;
    return 1;
}

u32 Collider_TestSegmentBounds(const struct ContactPosition *start,
                               const struct ContactPosition *end, struct ContactCollider *collider,
                               void *output)
{
    const s16 *center = &collider->x;
    const struct ContactPosition *bounds = &collider->bounds;
    if (Collider_TestSegmentXAxis(start, end, center, bounds, output))
        return 1;
    if (Collider_TestSegmentYAxis(start, end, center, bounds, output))
        return 1;
    if (Collider_TestSegmentZAxis(start, end, center, bounds, output))
        return 1;
    return 0;
}

static inline s32 Box_OverlapsAxis(struct ContactCollider *a, struct ContactCollider *b, s32 i)
{
    s32 x = (&a->bounds.x)[i];
    s32 y = (&b->bounds.x)[i];
    s16 e = x + y;
    s32 hit = 0;
    s32 pa = (&a->x)[i];
    if (pa - e <= (&b->x)[i] && (&b->x)[i] - e <= pa)
        hit = 1;
    return hit;
}

static inline s32 Collider_BoxesOverlap(struct ContactCollider *a, struct ContactCollider *b)
{
    s32 result = 0;
    if (Box_OverlapsAxis(a, b, 0) && Box_OverlapsAxis(a, b, 1) && Box_OverlapsAxis(a, b, 2))
        result = 1;
    return result;
}

// Replace the segment candidate with its enclosing box for the broad-phase test.
static inline void BuildSegmentBounds(struct ContactCollider **candidate,
                                      struct ContactCollider *storage)
{
    struct ContactCollider *segment = *candidate;

    Collider_BuildSegmentBounds((struct ContactPosition *)&segment->x, &segment->offset, storage);
    *candidate = storage;
}

u32 Collider_TestSegmentCollision(struct ContactCollider *segment, struct ContactCollider *target)
{
    struct ContactCollider box;
    struct ContactPosition hit;
    struct ContactCollider *bounds = segment;

    BuildSegmentBounds(&bounds, &box);
    if (!Collider_BoxesOverlap(bounds, target) ||
        !Collider_TestSegmentBounds((struct ContactPosition *)&segment->x, &segment->offset, target,
                                    &hit))
        return 0;

    if (!(target->flags & 2)) {
        target->hitPoint = hit;
        segment->hitPoint = hit;
    } else {
        target->hitPoint = hit;
    }
    return 1;
}

void PositionList_UpdateTranslatedCoordinates(struct ContactCollider **first,
                                              struct ContactCollider **second)
{
    struct ContactCollider *next;
    struct ContactCollider *node;
    struct ContactCollider *other;
    struct ContactCollider *otherNext;
    next = *first;
    while (next) {
        node = next;
        next = next->next;
        node->x = node->position.x + node->offset.x;
        node->y = node->position.y + node->offset.y;
        node->z = node->position.z + node->offset.z;
    }
    otherNext = *second;
    while (otherNext) {
        other = otherNext;
        otherNext = otherNext->next;
        if (!(other->flags & CONTACT_COLLIDER_DISABLED)) {
            other->x = other->position.x + other->offset.x;
            other->y = other->position.y + other->offset.y;
            other->z = other->position.z + other->offset.z;
        }
    }
}

s32 Box_Overlaps(struct ContactCollider *, struct ContactCollider *);
s32 sub_08249240(void *, void *, void *);

void Collision_ProcessPairs(struct ContactCollider **listA, struct ContactCollider **listB)
{
    struct ContactCollider *source;
    struct ContactCollider *nextTarget;
    struct ContactCollider *cur;
    struct ContactCollider *other;
    s32 (*overlaps)(struct ContactCollider *, struct ContactCollider *) = Box_Overlaps;
    u32 suppressCallback, priorityMask;
    PositionList_UpdateTranslatedCoordinates(listA, listB);
    cur = *listA;
    while (cur != 0) {
        source = cur;
        cur = source->next;
        nextTarget = *listB;
        if (nextTarget != 0) {
            suppressCallback = 2;
            do {
                other = nextTarget;
                nextTarget = other->next;
                if ((source->contactFlags & other->contactFlags) != 0)
                    continue;
                if ((other->flags & CONTACT_COLLIDER_DISABLED) != 0)
                    continue;
                if (other->collisionId != 0 && other->collisionId == source->collisionId)
                    continue;
                if ((source->flags & 1) == 0 && (other->flags & 1) != 0)
                    continue;
                if ((source->flags & 0x1000) != 0 && (other->flags & 0x1000) == 0)
                    continue;
                if (overlaps(source, other) == 0)
                    continue;
                other->cost = 0;
                priorityMask = 0x200000;
                if ((source->statRewardFlags & priorityMask) != 0) {
                    if ((source->flags & suppressCallback) == 0 && other->callback != 0)
                        other->callback(source, other, other->owner);
                    if ((other->flags & suppressCallback) == 0 && source->callback != 0)
                        source->callback(source, other, source->owner);
                } else {
                    if ((other->flags & suppressCallback) == 0 && source->callback != 0)
                        source->callback(source, other, source->owner);
                    if ((source->flags & suppressCallback) == 0 && other->callback != 0)
                        other->callback(source, other, other->owner);
                }
            } while (nextTarget != 0);
        }
    }
}

s32 PositionQueue_FlushPending(struct ContactColliderManager *manager)
{
    if (manager->pendingCount) {
        if (gEnginePauseFlags) {
            struct ContactCollider *pending;
            manager->pendingCount = 0;
            pending = manager->pending;
            pending->next = NULL;
            manager->pendingTail = pending;
        } else {
            struct ContactCollider *pending;
            if (manager->sourceCount)
                Collision_ProcessPairs(manager->pending, manager->source);
            manager->pendingCount = 0;
            pending = manager->pending;
            pending->next = NULL;
            manager->pendingTail = pending;
        }
    }
    return 0;
}

void Collider_OnManagerDestroy(void)
{
    gColliderManager = 0;
}

void Collider_ResetManagerLists(void)
{
    struct ContactColliderManager *manager = gColliderManager;
    if (manager != NULL) {
        manager->source = &manager->sourceHead;
        manager->pending = &manager->pendingHead;
        manager->sourceHead.next = NULL;
        manager->pendingHead.next = NULL;
        manager->sourceTail = &manager->sourceHead;
        manager->pendingTail = &manager->pendingHead;
        manager->sourceCount = 0;
        manager->pendingCount = 0;
    }
}

u8 *Task_Create(u32, u32);

void Task_SetCallbacks(u8 *, void *, void *);

void Collider_OnManagerDestroy(void);

void Collider_ResetManagerLists(void);

struct ContactColliderManager *Collider_EnsureManager(void)
{
    struct ContactColliderManager *p;
    if (gColliderManager != 0)
        return gColliderManager;
    p = Task_Create(0xb, sizeof(struct ContactColliderManager));
    if (p != 0) {
        Task_SetCallbacks(p, PositionQueue_FlushPending, Collider_OnManagerDestroy);
        gColliderManager = p;
        Collider_ResetManagerLists();
    }
    return p;
}

struct ContactColliderManager *Collider_GetManager(void)
{
    return gColliderManager;
}
