#include "objects/solar_roots/solar_root.h"

void SceneBody_Init(void *, u32, void *, u32, u32, void *);
void TerrainOverlay_QueueAddActor(void *);

// confidence=low: adds the next solar root from script keywords n (id), p (position), r, h,
// A (hits required), l (maximum health) and s (initial state).
void SolarRoot_InitEntryFromScript(struct SolarRootManager *manager)
{
    struct SolarRootEntry *entry = &manager->entries[manager->count];
    struct DisplaySequenceSprite *sprite;

    if (Script_SeekToKeyword('n'))
        entry->collisionId = Script_GetValue();
    else
        entry->collisionId = 0;
    if (Script_SeekToKeyword('p')) {
        entry->position.x = Script_GetValue();
        entry->position.y = Script_GetValue();
        entry->position.z = Script_GetValue();
    } else {
        entry->position.x = 0;
        entry->position.y = 0;
        entry->position.z = 0;
    }
    entry->terrainCell = cellIndexAt((struct Pos16 *)&entry->position);
    {
        u32 spriteResource = 0xC3C3;

        sprite = &entry->sprite;
        AnimData_Load(&entry->animation, spriteResource);
        Sprite_Init(sprite, &entry->animation, 0);
    }
    sprite->priority = 3;
    if (Script_SeekToKeyword('r') && Script_GetValue())
        sprite->flags |= 4;
    sprite->position = entry->position;
    if (Script_SeekToKeyword('h')) {
        entry->bodyEnabled = Script_GetValue();
        if (entry->bodyEnabled) {
            SceneBody_Init(entry->body, entry->collisionId, &sprite->position, 0, 7, entry);
            TerrainOverlay_QueueAddActor(entry->body);
        }
    } else {
        entry->bodyEnabled = 0;
    }
    entry->hitCount = 0;
    if (Script_SeekToKeyword('A'))
        entry->hitsRequired = Script_GetValue();
    else
        entry->hitsRequired = 3;
    entry->health = 0;
    if (Script_SeekToKeyword('l'))
        entry->maxHealth = Script_GetValue();
    else
        entry->maxHealth = 3;
    GrowthEffect_InitCollider(entry);
    entry->flashTimer = 0;
    if (Script_SeekToKeyword('s'))
        entry->state = Script_GetValue();
    else
        entry->state = 0;
    if (entry->state != SOLAR_ROOT_STATE_IDLE) {
        AnimatedMarker_RegisterOccupiedCell(entry);
        SolarRoot_SetFrame(sprite, 2);
        sprite->priority = 2;
        SolarRoot_SetUpdate(entry, SolarRoot_UpdateCooldown);
        {
            struct ContactCollider *collider = &entry->collider;
            collider->contactFlags = 32;
        }
    } else {
        SolarRoot_RegisterCellEffect(entry);
        entry->occupiesCell = 0;
        SolarRoot_SetFrame(sprite, 0);
        sprite->priority = 3;
        SolarRoot_SetUpdate(entry, SolarRoot_UpdateIdle);
        {
            struct ContactCollider *collider = &entry->collider;
            collider->contactFlags = 16;
        }
    }
    entry->flashIndex = 0;
    manager->count++;
}
