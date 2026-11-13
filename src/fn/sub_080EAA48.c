#include "octopus.h"

// Remaining differences: register allocation and instruction scheduling; see notes/codex-low.md.

struct Player;

s32 Div(s32, s32);

s32 Mod(s32, s32);

u8 *TerrainModifiers_FindCellOverride(s32, s32);

s32 Player_ApplyPositionRequest(struct Player *, struct SceneVec *, s32, u32, s32, s32, s32, u32);

s32 Player_BeginPositionRequest(struct Player *, struct SceneVec *, struct SceneVec *, s32, s32,
                                s32, s32, s32, u32);

void SceneActorReaction_ApplyHitResponse(void *, u32, struct ContactPosition *, u32, u32, u32);

void SceneHud_SetTimedState(u32, s32, u32, u32, u32, u32);

void DamageNumberDisplay_Show(void *, u32, s32, void *, void *, u32);

u32 Octopus_GetAnimationStatus(struct SceneActorRegistryResetView *);

void Octopus_UpdateActiveState(void);

extern s16 *gLinkSession;

extern const struct OctopusOffset gUnk_086062B0[2][5];

static inline void SetCtl(struct SceneActorRegistryResetView *actor, void *cb, u32 k)
{
    void *callback = cb;
    u32 kind = k;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = kind;
    actor->target = callback;
    actor->field2C8 = 0;
    {
        u32 *field = &actor->flags114;
        u32 mask = ~1;
        *field &= mask;
    }
    actor->word104 = 0;
}

static inline void SetState(struct SceneActorRegistryResetView *actor, u32 s, u32 p, u32 b)
{
    actor->state2A8 = s;
    actor->phase2A9 = p;
    actor->behavior2AA = b;
    actor->counter2AC = 0;
    actor->field2B1 = 1;
}

static inline u32 CellIndex(struct ContactPosition *p)
{
    s32 x = p->x >> 8, z = p->z >> 8;
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

static inline u32 CellHeight(struct ContactPosition *position, u32 cell)
{
    u32 shape, height;
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        data += 4;
    else {
        struct EngineMap *map = gTerrainMap;
        u32 offset = cell * 4 + 12;
        data = map->cells + offset;
    }
    shape = *data >> 4;
    height = (*data & 15) << 8;
    if (shape == 1)
        goto slopeZ;
    if (shape == 2)
        goto slopeX;
    goto done;
slopeZ:
    height -= *((u8 *)position + 4);
    goto done;
slopeX:
    height -= *(u8 *)position;
done:
    return height;
}

void SceneActorBehavior_PlayReactionSound(void *);

void Camera_RequestShake(u32);

void SpriteParticle_SpawnBatch(void *, u32, u32, u32, u32);

void SceneActorReaction_RestoreAlternateAfterDelay(void);

static inline void Hide(struct SceneActorRegistryResetView *a)
{
    u32 bit = 1;
    if (a->drawableKind == 0)
        *(u32 *)a->drawable |= bit;
    else {
        u8 *p = (u8 *)a->drawable + 0x20;
        *(u32 *)(p + 8) |= bit;
    }
}

static inline void Palette(struct SceneActorRegistryResetView *a, u32 bank)
{
    if (a->drawableKind == 0)
        AnimData_SelectPaletteBank((u8 *)a->drawable + 0x2C, bank);
    else
        *(u8 **)((u8 *)a->drawable + 0x68) = gPaletteBankData + bank * 32;
}

void SceneActorTerrain_DisableCollision(void *);

void Octopus_ReturnToRoutePoint(struct SceneActorRegistryResetView *actor)
{
    if (SceneActorReaction_TakePrepared(actor)) {
        struct SceneActorChaseGroup *group = &actor->group;
        u16 *bank;
        struct ContactPosition *dest;
        {
            struct ContactCollider *collider = &actor->colliderA;
            u32 flags = collider->flags;
            u32 bit = 4;
            bit |= flags;
            bit &= 0xFFF7;
            collider->flags = bit;
        }
        {
            u32 bit = 0x800;
            actor->flags2C0 = bit | actor->flags2C0;
        }
        SceneActorAnimation_SelectProfileEntry(actor, 0x14);
        {
            u16 *b = (void *)((u8 *)actor + 0x1E0);
            u32 v = *b + 3;
            u32 kind = actor->drawableKind;
            bank = b;
            if (kind == 0)
                AnimData_SelectPaletteBank((u8 *)actor->drawable + 0x2C, v);
            else
                *(u8 **)((u8 *)actor->drawable + 0x68) = gPaletteBankData + v * 32;
        }
        Hide(actor);
        ((struct ActorSprite *)actor->drawable)->priority = 3;
        SpriteParticle_SpawnBatch(&actor->body.position, 1, 2, 1, 0x154);
        Sound_PlaySong(0x1D9);
        SceneActorTerrain_DisableCollision(actor);
        {
            u16 *offset = &actor->paletteOffset;
            u32 value = *bank + *offset;
            Palette(actor, value);
        }
        SetCtl(actor, SceneActorControl_OnIdle, 16);
        SetState(actor, 3, 0, 0);
        dest = &actor->body.position;
        {
            struct SceneActorRegistryRoute *link = &group->homeRoute;
            dest->x = link->point->x;
            dest->z = link->point->z;
            dest->y = CellHeight(dest, CellIndex(dest));
        }
        if (actor->drawableKind == 0)
            *(struct ContactPosition *)((u8 *)actor->drawable + 0x1C) = actor->body.position;
        else
            *(struct ContactPosition *)((u8 *)actor->drawable + 0x40) = actor->body.position;
    }
}
