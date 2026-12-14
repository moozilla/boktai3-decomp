#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "engine/video/render.h"
#include "player/player.h"
#include "scene/actor/motion_track.h"
#include "bosses/vanargand/positioned_effect_coordinates.h"
#include "engine/video/anim_sprite.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
#include "bosses/vanargand/vanargand_part_layout.h"

typedef u8 (*VanargandUpdateCallback)(struct VanargandPairAttack *);

s32 __divsi3(s32, s32);

struct VanargandPaletteSelection {
    s32 bank;
};
static inline void ApplyPaletteBank(struct VanargandPairAttack *p, struct VanargandPairAttack *self,
                                    s32 bank)
{
    switch (bank) {
        case 0x6F: {
            CpuSet(gPaletteBankData + 0xDE0, p->palettes, 0x04000020);
            CpuSet(p->fadeA, gBgPaletteBuffer, 0x04000068);
            Vanargand_SetStageColors(p->transition);
            break;
        }
        case 0x82:
            CpuSet(gPaletteBankData + 0x1040, p->palettes, 0x04000020);
            CpuSet(p->fadeB, gBgPaletteBuffer, 0x04000068);
            break;
        case 0x7F:
            CpuSet(gPaletteBankData + 0xFE0, p->palettes, 0x04000018);
            CpuSet(p->fadeC, gBgPaletteBuffer, 0x04000068);
            break;
        default:
            CpuSet(gPaletteBankData + 0x3240, self->palettes, 0x04000008);
            break;
    }
    Vanargand_ResetPaletteTransition(self);
}
static inline void ApplyPaletteSelection(struct VanargandPairAttack *p,
                                         struct VanargandPairAttack *self,
                                         const struct VanargandPaletteSelection *selection)
{
    ApplyPaletteBank(p, self, selection->bank);
}

s32 Script_GetKeywordValue(u32, s32);
s32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
static inline u16 ReadScriptHalfword(void)
{
    return Script_GetValue();
}
void SceneActors_Register(void *, s32);
void SceneActors_SetEventScripts(void *, s32, s32);
void SceneActors_Initialize(void *, void *, s32, void *, s32);
u8 *ScriptProc_Start(u32, u32);
void SceneBackdrop_Initialize(void *, void *);
void Vanargand_InitAnimatedAttachment(void *, void *);
void Vanargand_InitSpriteGroup(void *, void *, void *, void *);
void Vanargand_InitPart(void *, void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
void SceneActors_SetHealthLimits(void *, s32, s32, s32);
void PositionedEffect_InitAttackCollider(void *);
void PositionedEffect_InitRadialAttackColliders(void *);
void PositionedEffect_InitContactCollider(void *);
void Vanargand_Idle(void *, s32);
void Vanargand_HoldScriptPoseA(void *, s32);
void Vanargand_HoldScriptPoseC(void *, s32);
void *Vanargand_CreatePartController(void *, void *, s32);
void PairedSceneActor_InitHalves(void *, s32, s32, s32, s32, s32, s32, s32, s32);
void Vanargand_SetPartAnimationParameter(void *, s32);
void PairedSceneActor_SetResetValues(void *, s32, s32);
void Vanargand_SetPairedEffectParameter(void *, s32);
u8 Vanargand_ApplyPendingDamage(struct VanargandPairAttack *);
u8 Vanargand_EnterRequestedState(struct VanargandPairAttack *);
void *VanargandProjectilePool_Create(s32, s32);
void *VanargandAfterimagePool_Create(void);
static inline void SetPosition(struct ContactPosition *position, s32 x, s32 y, s32 z)
{
    position->x = x;
    position->y = y;
    position->z = z;
}

// Initializes script parameters, palettes, paired parts and the selected starting mode.
s32 Vanargand_Init(struct VanargandPairAttack *p, void *arg)
{
    struct Player **targets;
    struct VanargandPairAttack *self = p;
    struct SceneVec position;
    s32 healthParameter;
    s32 type = Script_GetKeywordValue('t', 5);
    s32 health;
    s32 limitA, limitB;
    s32 effect;
    s32 mode;
    s32 facing;
    s32 i;
    struct VanargandPaletteSelection selection;
    if (type != 5)
        return -1;
    SceneActors_Register(p, 5);
    p->targetCount = 1;

    targets = p->players;
    for (i = 0; i < p->targetCount; i++) {
        struct Player *value = gPlayers[i];
        if (value) {
            targets[i] = value;
            p->playerPositions[i] = &value->position;
        } else {
            targets[i] = 0;
            p->playerPositions[i] = 0;
        }
    }
    if (Script_SeekToKeyword('s')) {
        Script_GetValue();
        healthParameter = Script_GetValue();
    } else
        healthParameter = 100;
    if (Script_SeekToKeyword('a')) {
        p->parameter584 = ReadScriptHalfword();
        p->parameter = ReadScriptHalfword();
        p->parameter588 = ReadScriptHalfword();
        p->drainDamage = ReadScriptHalfword();
        p->projectileAttack = ReadScriptHalfword();
        p->contactForce = ReadScriptHalfword();
    } else {
        p->parameter584 = 1;
        p->parameter = 2;
        p->parameter588 = 4;
        p->drainDamage = 8;
        p->projectileAttack = 16;
        p->contactForce = 32;
    }
    if (Script_SeekToKeyword('L')) {
        health = Script_GetValue();
        limitA = Script_GetValue();
        limitB = Script_GetValue();
    } else {
        health = 1000;
        limitA = limitB = 300;
    }
    if (Script_SeekToKeyword('S')) {
        for (i = 0; i < 3; i++)
            p->partThresholds[i] = ReadScriptHalfword();
    } else {
        for (i = 0; i < 3; i++)
            p->partThresholds[i] = 200;
    }
    if (Script_SeekToKeyword('V')) {
        for (i = 0; i < 3; i++)
            p->thresholds[i] = ReadScriptHalfword();
    } else {
        for (i = 0; i < 3; i++)
            p->thresholds[i] = 200;
    }
    if (Script_SeekToKeyword('W')) {
        Script_GetValue();
        p->part.targetDefense = ReadScriptHalfword();
        effect = Script_GetValue();
    } else {
        p->part.targetDefense = 0;
        effect = 0;
    }
    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
        facing = 32;
    } else {
        position.x = 640;
        position.y = 768;
        position.z = 640;
        facing = 32;
    }
    if (Script_SeekToKeyword('m'))
        p->variant = Script_GetValue();
    else
        p->variant = 1;
    p->experienceReward = Script_GetKeywordValue('E', 0);
    mode = Script_GetKeywordValue('D', 0);
    if (Script_SeekToKeyword('e')) {
        for (i = 0; i < 3; i++)
            p->stageQueued[i] = Script_GetValue();
    } else {
        for (i = 0; i < 3; i++)
            p->stageQueued[i] = 0;
    }
    if (Script_SeekToKeyword('c')) {
        s32 a = Script_GetValue();
        s32 b = Script_GetValue();
        SceneActors_SetEventScripts(self, a, b);
    } else
        SceneActors_SetEventScripts(self, 0, 0);
    SceneActors_Initialize(self, arg, type, &position, facing);
    CpuSet(gPaletteBankData + 0xDE0, p->palettes, 0x04000080);
    CpuSet(ScriptProc_Start(0x92B3, 0x454B) + 0x14, p->fadeA, 0x04000080);
    CpuSet(ScriptProc_Start(0x92B3, 0xEEE9) + 0x14, p->fadeB, 0x04000080);
    CpuSet(ScriptProc_Start(0x92B3, 0xF392) + 0x14, p->fadeC, 0x04000080);
    SceneBackdrop_Initialize(p, &p->backdrop);
    Vanargand_InitAnimatedAttachment(p, &p->animation);
    Vanargand_InitSpriteGroup(p, &p->arc, &p->backdrop.shifted, &p->arcEnd);
    if (p->variant)
        Vanargand_InitPart(p, &p->part);
    else
        SetPosition(&p->part.sprite.position, 0x33B, 0x100, 0x33B);
    Vanargand_LoadStagePalette(p, p);
    SceneActors_StartUnmirroredAnimation(self, &p->animation, &p->animationResource, 2, 1, 0);
    SceneActors_SetHealthLimits(self, health, health, healthParameter);
    PositionedEffect_InitAttackCollider(p);
    PositionedEffect_InitRadialAttackColliders(p);
    PositionedEffect_InitContactCollider(p);
    switch (mode) {
        case 0:
            Vanargand_StartAction(self, VANARGAND_MODE_FIGHT, 0, VANARGAND_FIGHT_IDLE);
            Vanargand_EnterState(self, VANARGAND_STATE_IDLE, Vanargand_Idle);
            p->pair = Vanargand_CreatePartController(&p->backdrop.position, p->palettes, 1);
            break;
        case 1:
            Vanargand_StartAction(self, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_POSE_A);
            Vanargand_EnterState(self, VANARGAND_STATE_SCRIPT_POSE_A, Vanargand_HoldScriptPoseA);
            p->pair = Vanargand_CreatePartController(&p->backdrop.position, p->palettes, 0);
            SetPosition(&self->body.position, 0x33B, 0x100, 0x33B);
            p->lowered = 1;
            break;
        case 2:
            Vanargand_StartAction(self, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_IDLE);
            Vanargand_EnterState(self, VANARGAND_STATE_IDLE, Vanargand_Idle);
            p->pair = Vanargand_CreatePartController(&p->backdrop.position, p->palettes, 1);
            p->lowered = 0;
            break;
        case 3:
            Vanargand_StartAction(self, VANARGAND_MODE_SCRIPTED, 0, VANARGAND_SCRIPT_POSE_C);
            Vanargand_EnterState(self, VANARGAND_STATE_SCRIPT_POSE_C, Vanargand_HoldScriptPoseC);
            p->pair = Vanargand_CreatePartController(&p->backdrop.position, p->palettes, 0);
            selection.bank = 0x82;
            // concession-ok(dead-code): the bank loader is the same switch Vanargand_LoadStagePalette expands with a variable bank (0x6F/0x7F, case 1 above); this call names bank 0x82, so its other arms cannot run here
            ApplyPaletteSelection(p, p, &selection);
            SetPosition(&self->body.position, 0x33B, 0x100, 0x33B);
            p->lowered = 1;
            break;
    }
    if (!p->pair)
        return -1;
    if (p->variant == 1) {
        PairedSceneActor_InitHalves(p->pair, 0x60, 0x400, 300, p->parameter584, 0x80, 60, 0, 3);
        Vanargand_SetPartAnimationParameter(p->pair, 1);
    } else {
        PairedSceneActor_InitHalves(p->pair, 0x60, 0x400, 300, p->parameter584, 0x80, 60, 0, 1);
        Vanargand_SetPartAnimationParameter(p->pair, 0);
    }
    PairedSceneActor_SetResetValues(p->pair, limitA, limitB);
    Vanargand_SetPairedEffectParameter(p->pair, effect);
    {
        VanargandUpdateCallback callback = Vanargand_ApplyPendingDamage;
        self->callback = callback;
    }
    {
        VanargandUpdateCallback callback = Vanargand_EnterRequestedState;
        self->modeCallback = callback;
    }
    p->projectilePool = VanargandProjectilePool_Create(p->projectileAttack, 10);
    p->frameCounter = 0;
    p->impactShake = 0;
    MotionTrack_Reset(&p->track);
    p->afterimages = VanargandAfterimagePool_Create();
    p->hitDuration = 0;
    p->hitFlags = 0;
    p->damage = 0;
    p->accumulatedDamage = 0;
    p->flashTimer = 0;
    p->delay = 0;
    p->paletteFrame = 0;
    p->paletteMode = 0;
    p->paletteSelector = 0;
    p->paletteShift = 0;
    p->attackRow = 0;
    p->attackColumn = 0;
    p->attackChoice = 0;
    p->healthLevel = 3 - __divsi3(self->healthRatio, 43);
    p->lowered = 0;
    p->unknown5BE = 0;
    p->transition = 0;
    p->debugValue = 1;
    return 0;
}
