#include "bosses/sabata/sabata.h"
#include "system/game_state/game_state.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "player/player.h"
#include "scene/camera/camera_tracking.h"
s32 Script_GetValue(void);
void SceneActors_Register(void *, s32);
void SceneActors_Initialize(void *, u32, s32, void *, u32);
void CellObject_Init(void *, void *);
void SceneBody_SetMovementProbe(void *, void *, u32, u32);
void TerrainOverlay_QueueAddActor(void *);
void AnimSprite_InitLinked(void *, void *, s32, s32, s32, s32, s32, void *);
void Anim_SelectPaletteBank(void *, s32);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
void SpriteComponent_Init(void *);
void SpriteComponent_ConfigureCollider(void *, s32, s32, s32);
void *SabataFrost_Create(void);
void SabataMove_Stand(void);
void Sabata_ApplyPendingDamage(void);
void Sabata_StartRequestedMove(void);
void SceneActors_SetHealthLimits(void *, s32, s32, s32);
void SabataImpact_InitAttackCollider(struct Sabata *);
void SabataImpact_InitBodyCollider(struct Sabata *, s32);
void SabataImpact_InitProximityCollider(struct Sabata *);
void SceneActors_SetEventScripts(void *, s32, s32);
void Sabata_InitChargeParticles(struct Sabata *);
void Shadow_Initialize(void *, void *, s32);
void ProximityVolume_InitializeCallbacks(void *);
void ProximityVolume_SetParameter(void *, s32);
void CameraFollow_Initialize(void *, void *, void *, s32);
void SceneActors_SetDamageCallback(void *, void *, void *, s32);
void Sabata_OnDamage(void);
void ProjectileTask_Destroy(void);
void *TimedEffect_GetOrCreateManager(s32);

/* Set Sabata up from his script: keywords t (slot, must be 2), B (pause class), i (cutscene
 * instance), P (players), p (position and facing), s (health, the two stage thresholds,
 * defense), a (projectile power, spin radius, hazard and frost-area parameters, summon
 * parameter), e (the two stage scripts), c (defeat scripts) and A (event arguments). He starts
 * in the AI's first step, standing. -1 if the script is not for slot 2 or his graphics are
 * missing. */
s32 Sabata_InitFromScript(struct Sabata *sabata, u32 taskArgument)
{
    void *callback;
    struct PackedPosition {
        s32 x : 16;
        s32 y : 16;
        s32 z : 16;
        s32 pad : 16;
    } pos;
    s32 mode;
    s32 count;
    s32 i;
    s32 initialHealth;
    u32 flags;
    u8 *res;
    u32 *dst;
    struct Player **src;
    u8 *targets;
    struct ContactPosition **cameraTarget;
    struct ContactPosition *volumePosition;
    struct Sabata *actor = sabata;

    gGameState->flags868 |= 0x400;

    mode = Script_GetKeywordValue(0x74, 2);
    if (mode != 2)
        return -1;
    SceneActors_Register(sabata, 2);
    sabata->pauseClass = Script_GetKeywordValue(0x42, 0);
    sabata->base.locked = Script_GetKeywordValue(0x69, 0);
    count = Script_GetKeywordValue(0x50, 1);
    sabata->playerCount = count;
    i = 0;
    if (i < count) {
        targets = &sabata->playerCount;
        dst = (u32 *)sabata->base.players;
        src = gPlayers;
        do {
            struct Player *player = *src;
            if (player) {
                dst[0] = (u32)player;
                dst[1] = (u32)&player->body.position;
            } else {
                dst[0] = 0;
                dst[1] = 0;
            }
            dst++;
            src++;
            i++;
        } while (i < *targets);
    }

    res = ScriptProc_Start(0xCB05, 0xDE23);
    if (res == 0)
        return -1;
    sabata->animationResource = *(struct AnimSpriteResource *)res;
    ResourceHeader_Relocate(&sabata->animationResource, res);

    if (Script_SeekToKeyword(0x70)) {
        pos.x = Script_GetValue();
        pos.y = Script_GetValue();
        pos.z = Script_GetValue();
        flags = ((Script_GetValue() << 29) + 0xA0000000u) >> 24;
    } else {
        pos.x = gGameState->positionX;
        pos.y = gGameState->positionY;
        pos.z = gGameState->positionZ;
        flags = 0x40;
    }
    sabata->floorHeight = pos.y;

    if (Script_SeekToKeyword(0x73)) {
        initialHealth = Script_GetValue();
        sabata->stageHealth[0] = Script_GetValue();
        sabata->stageHealth[1] = Script_GetValue();
        sabata->defense = Script_GetValue();
    } else {
        initialHealth = 0x3E8;
        sabata->defense = 0x14;
    }

    if (Script_SeekToKeyword(0x61)) {
        sabata->projectilePower = Script_GetValue();
        sabata->spinRadius = Script_GetValue();
        sabata->hazardParameter = Script_GetValue();
        sabata->proximityVolumeParameter = Script_GetValue();
        sabata->summonParameter = Script_GetValue();
    } else {
        sabata->projectilePower = 0x10;
        sabata->spinRadius = 0x10;
        sabata->hazardParameter = 0x10;
        sabata->proximityVolumeParameter = 0x10;
        sabata->summonParameter = 0x20;
    }

    SceneActors_Initialize(actor, taskArgument, mode, &pos, flags);
    CellObject_Init(sabata->cellObject, &pos);
    SceneBody_SetMovementProbe(&actor->base.body, sabata->cellObject, 0x23, 0x23);
    TerrainOverlay_QueueAddActor(&actor->base.body);
    AnimSprite_InitLinked(&sabata->graphics, &sabata->animationResource, 0, 0, 2, 0, 0x3C, &pos);
    Anim_SelectPaletteBank(&sabata->graphics, 0x34);
    SceneActors_StartUnmirroredAnimation(actor, &sabata->graphics, &sabata->animationResource, 0xF4, 1, 0);
    SpriteComponent_Init(sabata->spinEffect);
    SpriteComponent_ConfigureCollider(sabata->spinEffect, sabata->spinRadius, 0x40, 0x1E);
    sabata->frostEmitter = SabataFrost_Create();

    actor->stage = 0;
    actor->base.actionMode = 0;
    actor->base.actionIndex = 0;
    actor->base.actionPhase = 0;
    actor->base.actionTimer = 0;
    actor->base.actionEnter = 1;
    callback = SabataMove_Stand;
    actor->base.actionState = 1;
    actor->base.actionCallback = callback;
    actor->base.callbackFrame = 0;
    actor->base.actionChanged = 1;
    actor->base.reactionPhase = 0;
    actor->base.reactionTimer = 0;
    BossActor_SetDamageHook(&actor->base, Sabata_ApplyPendingDamage);
    BossActor_SetRequestHook(&actor->base, Sabata_StartRequestedMove);

    SceneActors_SetHealthLimits(actor, initialHealth, initialHealth, 0);
    SabataImpact_InitAttackCollider(sabata);
    SabataImpact_InitBodyCollider(sabata, 0);
    SabataImpact_InitProximityCollider(sabata);

    if (Script_SeekToKeyword(0x65)) {
        cameraTarget = &actor->base.playerPositions[0];
        volumePosition = &actor->base.body.position;
        for (i = 0; i < 2; i++)
            sabata->stageScripts[i] = Script_GetValue();
    } else {
        cameraTarget = &actor->base.playerPositions[0];
        volumePosition = &actor->base.body.position;
        for (i = 0; i < 2; i++)
            sabata->stageScripts[i] = 0;
    }

    if (Script_SeekToKeyword(0x63)) {
        s32 first = Script_GetValue();
        s32 second = Script_GetValue();
        SceneActors_SetEventScripts(actor, first, second);
    } else {
        SceneActors_SetEventScripts(actor, 0, 0);
    }

    if (Script_SeekToKeyword(0x41)) {
        s32 *p;
        i = 0;
        p = actor->base.eventArguments;
        for (; i <= 3 && Script_GetPc() != 0; i++)
            *p++ = Script_GetValue();
    }

    Sabata_InitChargeParticles(sabata);
    Shadow_Initialize(sabata->shadow, &sabata->graphics.position, 0);
    ProximityVolume_InitializeCallbacks(sabata->proximityVolume);
    ProximityVolume_SetParameter(sabata->proximityVolume, sabata->proximityVolumeParameter);
    sabata->movementMode = SABATA_MOVEMENT_CHASE;
    sabata->unknown4E1 = 0;
    sabata->quickTurn = 0;
    sabata->quickTurnTimer = 0;

    {
        u8 *srcp;
        for (i = 0; i < 16; i++) {
            srcp = gPaletteBankData + 0x680 + i * 0x20;
            CpuSet(srcp, &sabata->normalPalette[i * 16], 0x04000008);
        }
        srcp = gPaletteBankData + 0x3240;
        for (i = 0; i < 16; i++)
            CpuSet(srcp, &sabata->hitPalette[i * 16], 0x04000008);
        srcp = gPaletteBankData + 0x3240;
        for (i = 0; i < 16; i++)
            CpuSet(srcp, &sabata->lightHitPalette[i * 16], 0x04000008);
        CpuSet(srcp, sabata->blendPalette, 0x04000008);
    }

    sabata->graphics.palette = sabata->normalPalette;
    sabata->paletteMode = 0;
    sabata->paletteBank = 0x34;
    sabata->paletteTimer = 0;
    sabata->paletteShift = 5;
    sabata->unknown50C[0] = 1;
    CameraFollow_Initialize(&sabata->camera, *cameraTarget, &sabata->graphics.position, 1);
    CameraTracking_SetRange(&sabata->camera, 0, 0x8C);
    SceneActors_SetDamageCallback(actor, &sabata->bodyCollider, Sabata_OnDamage,
                                  sabata->defense);
    ProximityVolume_TranslateBounds(&sabata->route, volumePosition);
    ProjectileTask_Destroy();
    TimedEffect_GetOrCreateManager(0x11);
    sabata->frontalContact = 0;
    sabata->proximityRewardFlags = 0;
    sabata->cameraShakeFrames = 0;
    return 0;
}
