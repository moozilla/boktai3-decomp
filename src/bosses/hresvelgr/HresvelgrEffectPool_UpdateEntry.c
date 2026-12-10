#include "global.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
#include "scene/collision/contact_collider.h"
#include "ui/hud/scene_indicator.h"

// confidence=low: updates homing effect entries, animation, trails and lifetime.

struct Types {
    u32 values[4];
};
struct Entry {
    u32 flags;
    u8 pad4[0xc];
    u16 tile;
    u8 pad12[0xa];
    struct Vec position;
    u8 pad24[8];
    struct DisplaySequenceState animation;
    struct ContactCollider collider;
    u8 pad90[0x54];
    struct Vec velocity;
    u8 padEC[0x6c];
    u8 frame, speed, trailCount;
    u8 pad15B[3];
    u16 lifetime, initialLifetime;
    u8 turnShift, heading;
    s16 homingInterval;
    u8 pad166[2];
    void *trails[4];
};
extern s16 gSineTable[];
static const struct Types sHresvelgrEffectPoolEntryTypes = {{8, 4, 2, 0xC}};
s32 sub_08249350(s32, s32);
void *Player_GetEffectivePosition(s32);
s32 Hresvelgr_GetHomingShotTargetAngle(void *, void *);
s32 Mod(s32, s32);
void *HresvelgrMotion_CreateConfigured(void *, s32, s32, s32, u32, s32);
void EffectEntry_Release(void *);

static inline void SetVelocity(struct Vec *out, u8 angle, u8 speed)
{
    s32 product = gSineTable[(angle + 64) & 255] * speed;
    s32 x, z;
    if (product >= 0)
        x = product >> 12;
    else
        x = -(-product >> 12);
    out->x = x;
    out->y = 0;
    z = gSineTable[angle] * speed;
    if (z >= 0)
        z >>= 12;
    else
        z = -(-z >> 12);
    out->z = z;
}
static inline void AddVelocity(struct Vec *out, struct Vec *position, struct Vec *velocity)
{
    u16 x = position->x;
    out->x = velocity->x + x;
    {
        u16 y = position->y;
        out->y = velocity->y + y;
    }
    {
        u16 z = position->z;
        out->z = velocity->z + z;
    }
}
static inline u32 Frame(struct Entry *entry)
{
    return entry->frame;
}

static inline void ContactCollider_RefreshWithDirection(struct ContactCollider *collider,
                                                        u32 direction)
{
    collider->direction = direction;
    Collider_Refresh(collider);
}

void HresvelgrEffectPool_UpdateEntry(void *pool, struct Entry *entry)
{
    s32 reverse = 0;
    s32 loaded;
    if (sub_08249350(entry->frame, entry->homingInterval) == 0) {
        s32 diff = Hresvelgr_GetHomingShotTargetAngle(entry, Player_GetEffectivePosition(0));
        u32 angleMask;
        s32 turn;
        s32 heading;
        diff -= entry->heading;
        angleMask = 255;
        diff &= 255;
        if (diff > 128) {
            diff = 255 - diff;
            reverse = 1;
        }
        turn = diff >> entry->turnShift;
        if (reverse == 1) {
            heading = entry->heading;
            heading -= turn;
        } else {
            heading = entry->heading;
            heading += turn;
        }
        entry->heading = heading & angleMask;
    }
    SetVelocity(&entry->velocity, entry->heading, entry->speed);
    AddVelocity(&entry->position, &entry->position, &entry->velocity);
    PlayerCue_StepSequence((struct ContactSwarmSprite *)entry, &entry->animation);
    Collider_SetPosition(&entry->collider, &entry->position, 0);
    ContactCollider_RefreshWithDirection(&entry->collider, 0);
    if (entry->trailCount <= 3 && !(Frame(entry) & 31)) {
        s32 index;
        struct Types types;
        s32 sample;
        const u16 *table = gRandomTable;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        sample = table[gRandomIndex];
        index = Mod((sample >> 3) & 15, 4);
        types = sHresvelgrEffectPoolEntryTypes;
        gRandomIndex = (gRandomIndex + 1) & 1023;
        loaded = table[gRandomIndex];

        sample = loaded;
        entry->trails[entry->trailCount] = HresvelgrMotion_CreateConfigured(
            &entry->position, index, ((sample >> 3) & 127) + 64, 96, types.values[index], 200);
        (entry->trailCount)++;
    }
    if (entry->lifetime)
        entry->lifetime--;
    if (entry->lifetime < (entry->initialLifetime >> 3))
        entry->flags |= 0x200;
    if (!(entry->lifetime & 31)) {
        entry->homingInterval =
            entry->homingInterval > 2 ? entry->homingInterval - 1 : entry->homingInterval;
        entry->speed++;
        if (entry->turnShift > 2)
            entry->turnShift >>= 1;
    }
    if (!entry->lifetime)
        EffectEntry_Release(entry);
}
