#include "global.h"
#include "player/player.h"
#include "player/player_slot_status.h"
#include "scene/actor/scene_actors.h"
#include "bosses/count/count.h"

s32 Player_BeginPositionRequest(void *, void *, u32, u32, u32, u32, u32, u32, u32);
s32 Player_ApplyPositionRequest(void *, void *, u32, u32, u32, u32, u32, u32);
void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);
void SceneActors_SpawnGrabParticles(void *);
void Sound_PlaySongChecked(u32);
u32 Player_GetInputDirection(void *);

struct PackedOffset {
    s32 x : 16, y : 16, z : 16, pad : 16;
};

/* The tracked slot read back through an unsigned byte. */
static inline u8 SceneGraphicsActor_GetTrackedPlayer(struct Count *count)
{
    return count->trackedPlayer;
}

/* How far a facing cue has advanced past the value seen at the grab. */
static inline s32 SceneGraphicsActor_FacingDelta(s32 current, s32 previous)
{
    s32 before = previous - 0x100;
    return (current - before) & 0xff;
}

/* Quantize a player input direction to the matching body angle. */
static inline u8 SceneGraphicsActor_DirectionToAngle(u8 direction)
{
    return (((u32)direction << 29) + 0xA0000000) >> 24;
}

// confidence=low: hold the tracked player, taking health periodically, until the player
// changes facing often enough or time runs out.
void SceneActorAnimation_UpdatePlayerGrab(struct StateActor *p, int tick)
{
    struct Count *count = (struct Count *)p;
    s32 slot;
    s32 alternate;
    s32 normal;
    s32 sequence;
    s32 updated;
    s32 reset;
    s32 amount;
    s32 health;
    u8 *facing4;
    s32 facing;
    s32 shifted;
    s32 facing8;
    u8 *out;
    int tracked;
    struct ContactPosition *position;
    u32 offset;
    struct Player **list;
    struct Player *target;
    s32 previous;

    if (p->actionChanged) {
        p->actionChanged = 0;
        slot = count->trackedPlayer;
        switch (gPlayers[slot]->actionMode) {
            case 0:
            default:
                alternate = 19;
                normal = 57;
                break;
            case 2:
                alternate = 21;
                normal = 59;
                break;
            case 1:
                alternate = 20;
                normal = 58;
                break;
        }
        if (count->formFlags & 1)
            sequence = alternate;
        else
            sequence = normal;
        SceneActors_StartAnimation(p, &count->animation, (int)&count->animationResource, sequence,
                                   1, 4);
        facing4 = &p->animationFacing4;
        if (*facing4 <= 1) {
            u32 angle = 0;
            p->bodyDirection = angle;
            facing = 1;
        } else {
            u32 angle = 0x40;
            p->bodyDirection = angle;
            facing = 2;
        }
        *facing4 = facing;
        shifted = (p->bodyDirection + 0x70) >> 5;
        facing8 = 7;
        facing8 &= shifted;
        out = &p->animationFacing8;
        *out = facing8;
        position = count->base.playerPositions[((s8)SceneGraphicsActor_GetTrackedPlayer(count))];
        count->grabPosition = *position;
        slot = (s8)SceneGraphicsActor_GetTrackedPlayer(count);
        Player_BeginPositionRequest(gPlayers[slot], &count->animation.position, 0, 0, 0, 0, 1, 0,
                                    2);
        if (count->trackedPlayer >= 0) {
            u32 facing =
                ((struct Count *)p)->base.players[count->trackedPlayer]->facingChangeEffects;
            count->grabStartFacing = facing;
            count->grabLastFacing = facing;
        }
        count->shakeStrength = 0;
        count->grabFacingChanges = 0;
    }

    updated = p->actionTryUpdate(p);
    if (updated) {
        slot = count->trackedPlayer;
        Player_ApplyPositionRequest(gPlayers[slot], &count->grabPosition, 50,
                                    count->base.body.direction, 50, 0, 0, 0);
        return;
    }

    reset = p->actionReset(p);
    if (reset) {
        slot = count->trackedPlayer;
        Player_ApplyPositionRequest(gPlayers[slot], &count->grabPosition, 50,
                                    count->base.body.direction, 50, 0, 0, 0);
        return;
    }

    {
        u8 facing;
        u32 last;
        struct Player **players;
        struct Player *player;
        s8 *tracked = &count->trackedPlayer;
        offset = (*tracked) * 4;
        list = ((struct Count *)p)->base.players;
        player = *(struct Player **)((u8 *)list + offset);
        facing = player->facingChangeEffects;
        last = count->grabLastFacing;
        players = list;
        if (last != facing) {
            count->grabLastFacing = facing;
            count->grabFacingChanges++;
        }
        if (count->grabFacingChanges > 3) {
            count->shakeAngle =
                SceneGraphicsActor_DirectionToAngle(Player_GetInputDirection(player));
            count->shakeStrength = 16;
            count->grabFacingChanges = reset;
        }
        if (count->animation.frameIndex == 3 && count->animation.elapsed == 0) {
            slot = *tracked;
            amount = Player_BeginPositionRequest(gPlayers[slot], &count->animation.position, 0, 0,
                                                 0, 0, 1, count->grabHealthAmount, 2);
            health = count->base.health;
            SceneActors_SetHealth((struct StateActor *)count, health + amount);
            if (health != count->base.health) {
                struct ContactCollider *contact = &count->hitCollider;
                struct PackedOffset offset;
                offset.x = 24;
                offset.y = 0;
                offset.z = 24;
                DamageNumberDisplay_Show(contact, amount, 1, &count->base.body.position, &offset, 1);
            }
            SceneActors_SpawnGrabParticles(count);
            Sound_PlaySongChecked(844);
        }

        target = players[count->trackedPlayer];
        previous = count->grabStartFacing;
        if (SceneGraphicsActor_FacingDelta(target->facingChangeEffects, previous) > 15)
            count->trackedPlayerEscaped = 1;
        if (count->animation.status & 2) {
            if (PlayerSlot_ReadStatus(0, 4) || count->trackedPlayerEscaped || tick > 120)
                p->actionFinished = 1;
        }
    }
}
