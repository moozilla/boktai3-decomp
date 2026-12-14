#include "global.h"
#include "player/player.h"
#include "engine/video/render.h"
#include "system/game_state/game_state.h"
#include "scene/collision/packed_contact_vector.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
// reads script keywords and initializes Hresvelgr pools colliders palettes shadow and callbacks; called by Hresvelgr_Create

s32 Script_GetKeywordValue(s32, s32);
s32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
void *ScriptProc_Start(u32, u32);
void ResourceHeader_Relocate(void *, void *);
void SceneActors_Register(struct HresvelgrTravelActor *, s32);
s32 SceneActors_Initialize(struct HresvelgrTravelActor *, s32, s32, void *, s32);
void Hresvelgr_CreateShotPool(s32, s32, s32);
void HresvelgrEffectPool_Create(s32, s32, s32);
void Hresvelgr_CreateProjectilePool(s32, s32, s32);
void Hresvelgr_CreateEffectPool(void);
void AnimSprite_InitLinked(void *, void *, int, int, int, int, int, void *);
void SceneActors_StartUnmirroredAnimation(struct HresvelgrTravelActor *, void *, void *, s32, s32,
                                          s32);
void SceneActors_SetHealthLimits(struct HresvelgrTravelActor *, s32, s32, s32);
void Hresvelgr_InitializeCollider(struct HresvelgrTravelActor *, u32);
void Hresvelgr_InitBodyCollider(struct HresvelgrTravelActor *, s32);
void Hresvelgr_InitLowerBodyCollider(struct HresvelgrTravelActor *, s32);
void SceneActors_SetEventScripts(struct HresvelgrTravelActor *, s32, s32);
void SceneActors_SetDamageCallback(struct HresvelgrTravelActor *, void *, void *, s32);
void Hresvelgr_InitializeRadialOffsets(struct HresvelgrTravelActor *);
void Hresvelgr_ResetBehaviorSelection(struct HresvelgrTravelActor *);
void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
void ScaledShadow_SetGraphic(void *, s32, s32);
void Hresvelgr_ApplyContactDamage(void);
s32 Hresvelgr_ApplyRequestedAction(void *);
void Hresvelgr_BeginDamageReaction(void);
void Hresvelgr_BeginRestAnimation(void *);
void Hresvelgr_MoveHoldStill(void *);

static inline void SetCallback(struct HresvelgrTravelActor *actor, void *callback)
{
    actor->base.actionTryUpdate = callback;
}

static inline void SetRequestCallback(struct HresvelgrTravelActor *actor, void *callback)
{
    actor->base.actionReset = callback;
}

// confidence=low: Hresvelgr setup: reads script keywords into the 0x358-0x372 parameter block,
// creates the pools, sets callbacks and animation state.
s32 Hresvelgr_InitFromScript(struct HresvelgrTravelActor *actor, s32 id)
{
    struct HresvelgrTravelActor *state = actor;
    struct PackedContactVector position;
    struct AnimSpriteResource *resource;
    s32 slot;
    s32 i;
    s32 health;
    s32 damageKind;
    u8 heading;

    slot = Script_GetKeywordValue(0x74, 1);
    if (slot != 1)
        return -1;
    SceneActors_Register(state, 1);
    state->playerCount = Script_GetKeywordValue(0x50, 1);
    for (i = 0; i < state->playerCount; i++) {
        struct Player *player = gPlayers[i];

        if (player) {
            (&state->base.players[0])[i] = player;
            (&state->base.playerPositions[0])[i] = &player->body.position;
        } else {
            (&state->base.players[0])[i] = NULL;
            (&state->base.playerPositions[0])[i] = NULL;
        }
    }
    resource = ScriptProc_Start(0xCB05, 0xF771);
    if (!resource)
        return -1;
    actor->animationData = *resource;
    ResourceHeader_Relocate(&actor->animationData, resource);

    if (Script_SeekToKeyword(0x70)) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
        heading = (Script_GetValue() << 29 >> 24) + 0xA0;
    } else {
        position.x = gGameState->positionX;
        position.y = gGameState->positionY;
        position.z = gGameState->positionZ;
        heading = 0x40;
    }

    if (Script_SeekToKeyword(0x73)) {
        health = Script_GetValue();
        actor->lowerBodyDamageShift = Script_GetValue();
        actor->bodyDamageShift = Script_GetValue();
        actor->flinchThreshold = Script_GetValue();
        damageKind = Script_GetValue();
        actor->hitContactHundredths = Script_GetValue();
    } else {
        health = 1;
        actor->lowerBodyDamageShift = 0;
        actor->bodyDamageShift = 0;
        actor->flinchThreshold = 100;
        damageKind = 0;
        actor->hitContactHundredths = 0;
    }

    if (Script_SeekToKeyword(0x61)) {
        actor->attackPower = Script_GetValue();
        actor->attackKnockback = Script_GetValue();
        actor->attackInvincibility = Script_GetValue();
        actor->shotCount = Script_GetValue();
        actor->shotRange = Script_GetValue();
        actor->shotSpeed = Script_GetValue();
        actor->effectCount = Script_GetValue();
        actor->effectRange = Script_GetValue();
        actor->effectLifetime = Script_GetValue();
        actor->projectileCount = Script_GetValue();
        actor->projectileRange = Script_GetValue();
        actor->projectileLifetime = Script_GetValue();
        actor->releaseHeight = Script_GetValue();
        actor->backgroundState = Script_GetValue();
    } else {
        actor->attackPower = 50;
        actor->attackKnockback = 80;
        actor->attackInvincibility = 60;
        actor->shotCount = 8;
        actor->shotRange = 40;
        actor->shotSpeed = 15;
        actor->effectCount = 80;
        actor->effectRange = 80;
        actor->effectLifetime = 60;
        actor->projectileCount = 128;
        actor->projectileRange = 80;
        actor->projectileLifetime = 60;
        actor->releaseHeight = 120;
        actor->backgroundState = 8;
    }

    Hresvelgr_CreateShotPool(actor->shotCount, actor->shotRange, actor->shotSpeed);
    HresvelgrEffectPool_Create(actor->effectCount, actor->effectRange, actor->effectLifetime);
    Hresvelgr_CreateProjectilePool(actor->projectileCount, actor->projectileRange,
                                   actor->projectileLifetime);
    Hresvelgr_CreateEffectPool();
    SceneActors_Initialize(state, id, slot, &position, heading);
    actor->side = state->base.animationFacing4 >> 1;
    AnimSprite_InitLinked(&actor->animation, &actor->animationData, 0, 0, 2, 0, 0x3C, &position);
    SceneActors_StartUnmirroredAnimation(state, &actor->animation, &actor->animationData, 0x18, 1,
                                         0);
    SetCallback(state, Hresvelgr_ApplyContactDamage);
    SetRequestCallback(state, Hresvelgr_ApplyRequestedAction);
    SceneActors_SetHealthLimits(state, health, health, actor->lowerBodyDamageShift);
    Hresvelgr_InitializeCollider(actor, (u16)id);
    Hresvelgr_InitBodyCollider(actor, actor->bodyDamageShift);
    Hresvelgr_InitLowerBodyCollider(actor, actor->lowerBodyDamageShift);
    actor->experienceReward = Script_GetKeywordValue('E', 0);
    if (Script_SeekToKeyword(0x63)) {
        s32 first = Script_GetValue();
        s32 second = Script_GetValue();

        SceneActors_SetEventScripts(state, first, second);
    } else {
        SceneActors_SetEventScripts(state, 0, 0);
    }
    if (Script_SeekToKeyword(0x41)) {
        for (i = 0; i < 4; i++)
            state->base.eventArguments[i] = Script_GetValue();
    }
    for (i = 0; i < 16; i++)
        CpuCopy32(gPaletteBankData + (0x2F0 + i) * 0x20, actor->normalPalette[i], 0x20);
    for (i = 0; i < 0x70; i++)
        actor->flashPalette[i >> 4][i & 0xF] = 0x1084;
    actor->animation.paletteBank = 0x2F0;
    actor->animation.palette = actor->normalPalette[0];
    ScaledShadow_Initialize(actor->scaledShadow, &actor->animation.position, 0x40, 0x40, 0x40, 0x40,
                            0x2000, 1, 6, 0, 0);
    ScaledShadow_SetGraphic(actor->scaledShadow, 0x1C1B, 7);
    actor->unknown37E = 0;
    actor->unknown380 = 0;
    actor->cameraState = 0;
    SceneActors_SetDamageCallback(state, &actor->bodyColliders[0], Hresvelgr_BeginDamageReaction,
                                  damageKind);
    Hresvelgr_InitializeRadialOffsets(actor);
    Hresvelgr_ResetBehaviorSelection(actor);
    actor->hazards = NULL;

    if (Script_SeekToKeyword(0x44)) {
        switch (Script_GetValue()) {
            case 0:
                Hresvelgr_StartAction(state, 2, 0, 1);
                Hresvelgr_StartReaction(state, Hresvelgr_BeginRestAnimation, 0x1D);
                break;
            case 1:
                Hresvelgr_StartAction(state, 2, 0, 0);
                Hresvelgr_StartReaction(state, Hresvelgr_MoveHoldStill, 0x1C);
                break;
        }
    }
    return 0;
}
