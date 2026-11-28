#include "global.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/engine_globals.h"
#include "engine/ram.h"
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
    u8 collider[0xa8];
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
extern const s16 gUnk_086149C4[];
extern const struct Types gUnk_0824F760;
s32 sub_08249350(s32, s32);
void *Player_GetEffectivePosition(s32);
s32 Hresvelgr_GetHomingShotTargetAngle(void *, void *);
s32 Mod(s32, s32);
void *HresvelgrMotion_CreateConfigured(void *, s32, s32, s32, u32, s32);
void EffectEntry_Release(void *);

static inline void SetVelocity(struct Vec *out, u8 angle, u8 speed)
{
    s32 product = gUnk_086149C4[(angle + 64) & 255] * speed;
    s32 x, z;
    if (product >= 0)
        x = product >> 12;
    else
        x = -(-product >> 12);
    out->x = x;
    out->y = 0;
    z = gUnk_086149C4[angle] * speed;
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
void HresvelgrEffectPool_UpdateEntry(void *pool, struct Entry *entry)
{
    s32 reverse = 0;
    if (sub_08249350(entry->frame, entry->homingInterval) == 0) {
        s32 diff = Hresvelgr_GetHomingShotTargetAngle(entry, Player_GetEffectivePosition(0));
        s32 heading = entry->heading;
        u32 angleMask;
        diff -= heading;
        angleMask = 255;
        *(&diff) &= angleMask;
        if (diff > 128) {
            diff = 255 - diff;
            reverse = 1;
        }
        diff >>= entry->turnShift;
        if (reverse == 1)
            diff = heading - diff;
        else
            diff = heading + diff;
        entry->heading = diff & angleMask;
    }
    SetVelocity(&entry->velocity, entry->heading, entry->speed);
    AddVelocity(&entry->position, &entry->position, &entry->velocity);
    PlayerCue_StepSequence((struct ContactSwarmSprite *)entry, &entry->animation);
    Collider_SetPosition(entry->collider, &entry->position, 0);
    {
        u32 zero = 0;
        entry->collider[0x42] = zero;
    }
    Collider_Refresh(entry->collider);
    {
        u8 *trailCount = &entry->trailCount;
        if (*trailCount <= 3 && !(Frame(entry) & 31)) {
            s32 index;
            struct Types types;
            s32 angle, sample;
            const u16 *table = gRandomTable;
            gRandomIndex = (gRandomIndex + 1) & 1023;
            sample = table[gRandomIndex];
            index = Mod((sample >> 3) & 15, 4);
            types = gUnk_0824F760;
            gRandomIndex = (gRandomIndex + 1) & 1023;
            {
                s32 loaded = table[gRandomIndex];

                sample = loaded;
            }
            angle = ((sample >> 3) & 127) + 64;
            entry->trails[*trailCount] = HresvelgrMotion_CreateConfigured(
                &entry->position, index, angle, 96, types.values[index], 200);
            (*trailCount)++;
        }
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
