#include "player/player.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
struct SpawnOffset {
    u32 x : 16;
    u32 y : 16;
    u32 z : 16;
};
void Player_FlushQueuedEffects(struct Player *);
s32 EffectGroup_Spawn(void *, u32, u32, struct SpawnOffset *);
void Sound_PlaySong(u32);

void Player_SpawnMovementModifierEffects(struct Player *p, u32 kind, s32 count)
{
    struct SpawnOffset off;
    s32 i, spawned;
    u16 index;
    u32 *indexPtr;
    const u16 *table;
    if (!(gEngineFlags & 0x1000))
        return;
    if (p->movementModifierActive != 0) {
        if (p->movementModifierKind != kind) {
            if (p->movementModifierKind == 3)
                return;
            Player_FlushQueuedEffects(p);
        }
    }
    if (p->movementModifierActive == 0) {
        p->savedEffectTick = p->facingChangeEffects;
        p->terrainDamageTimer = 0;
    }
    table = gRandomTable;
    indexPtr = &gRandomIndex;
    index = *indexPtr + 1;
    index &= 0x3ff;
    off.x = (table[index] % 16) - 7;
    index = (index + 1) & 0x3ff;
    *indexPtr = index;
    off.y = -(table[index] % 32);
    off.z = 0;

    spawned = 0;
    for (i = 0; i < count; i++) {
        if (EffectGroup_Spawn(&p->effectGroup, kind, 0xe10, &off) >= 0)
            spawned = 1;
    }
    if (spawned) {
        if (p->movementModifierKind == 1)
            Sound_PlaySong(0x191);
        else if (p->movementModifierKind == 2) {
            p->particleEmissionCount += 10;
            Sound_PlaySong(0x133);
        } else if (p->movementModifierKind == 3) {
            Sound_PlaySong(0x133);
            p->directionFrame = 10;
            if (p->positionResetValue == 0)
                p->positionResetValue = 1;
            p->contactSpecial = 0;
        }
    }
    p->scriptStatus[0] = 0;
}
