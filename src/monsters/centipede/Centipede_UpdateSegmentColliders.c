#include "global.h"
#include "player/player.h"
#include "scene/collision/contact_position.h"
#include "scene/collision/contact_collider.h"
#include "monsters/centipede/centipede_body.h"

/* Each frame: move every remaining segment's body collider to the segment, and its attack
 * collider too while the player is within 0x100 horizontally. While motion flag 0x100 (an
 * attack in progress) is set the attack collider's flag 0x100 is cleared and attack slot 1
 * applies, else the flag is set and slot 0 applies. The walk keeps one byte pointer per
 * member and both spellings of the attack collider (position + 0x2C and segments + offset):
 * a plain segments[index] loop does not match (tried 2026-12-13). */

static inline u32 HasMotionFlag(struct RoomActor *a, u32 m)
{
    return a->motionFlags & m;
}
static inline u32 HasStatusFlag(u32 m, u32 *a)
{
    return *a & m;
}

static inline u8 SegmentFlagSet(u32 m, u8 *a)
{
    if (*a & m)
        return TRUE;
    return FALSE;
}

static inline u8 Centipede_IsUnavailable(struct RoomActor *p)
{
    if (p != NULL) {
        if (HasMotionFlag(p, 0x40) || HasStatusFlag(ROOM_ACTOR_STATUS_INACTIVE, &p->statusFlags))
            return TRUE;
        if (p->health > 0)
            return FALSE;
        return TRUE;
    }
    return FALSE;
}

static inline void Centipede_SetSegmentAttack(void *collider, struct RoomActor *actor, s32 slot)
{
    u32 power = actor->attacks.power[slot];
    u32 knockback = actor->attacks.knockback[slot];
    u32 attributes = actor->attacks.attributes[slot];
    u32 invincibilityFrames = actor->attacks.invincibilityFrames[slot];
    Collider_SetAttackProperties(collider, power, knockback, 0, attributes, invincibilityFrames);
}

void Centipede_UpdateSegmentColliders(struct RoomActor *actor)
{
    struct TentacleBody *trail = actor->context;
    s32 index;
    struct ContactPosition delta;
    struct ContactPosition *distance;
    u8 *position, *attackCollider, *contactCollider, *flags;
    s32 offset;

    if (Centipede_IsUnavailable(actor))
        return;
    index = 0;
    if (index >= trail->segmentCount)
        return;
    distance = &delta;
    attackCollider = (u8 *)&trail->segments[0].attackCollider;
    position = (u8 *)&trail->segments[0].sprite.position;
    contactCollider = (u8 *)&trail->segments[0].bodyCollider;
    offset = 0;
    flags = &trail->segments[0].animation.status;
    do {
        if (!SegmentFlagSet(1, flags)) {
            struct Player *player;
            const struct ContactPosition *origin;
            const struct ContactPosition *source;
            s32 xSquare, zSquare, range;
            Collider_SetPosition(contactCollider, position, 0);
            Collider_Refresh(contactCollider);
            player = gPlayers[0];
            origin = (void *)position;
            source = &player->body.position;
            distance->x = (u16)source->x - (u16)origin->x;
            distance->y = (u16)source->y - (u16)origin->y;
            distance->z = (u16)source->z - (u16)origin->z;
            xSquare = distance->x * distance->x;
            zSquare = distance->z * distance->z;
            range = xSquare + zSquare;
            if (range <= 0xffff) {
                Collider_SetPosition(attackCollider, position, 0);
                Collider_Refresh(attackCollider);
                if (HasMotionFlag(actor, 0x100)) {
                    {
                        u32 mask = 0x100;
                        ((struct ContactCollider *)(position + 0x2C))->flags &= ~mask;
                    }
                    Centipede_SetSegmentAttack(attackCollider, actor, 1);
                } else {
                    {
                        struct ContactCollider *f =
                            &((struct TentacleAnimationSegment *)((u8 *)trail->segments + offset))
                                 ->attackCollider;
                        f->flags |= 0x100;
                    }
                    Centipede_SetSegmentAttack(attackCollider, actor, 0);
                }
            }
        }
        attackCollider += sizeof(struct TentacleAnimationSegment);
        position += sizeof(struct TentacleAnimationSegment);
        contactCollider += sizeof(struct TentacleAnimationSegment);
        offset += sizeof(struct TentacleAnimationSegment);
        flags += sizeof(struct TentacleAnimationSegment);
        index++;
    } while (index < trail->segmentCount);
}
