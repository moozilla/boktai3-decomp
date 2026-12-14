#include "monsters/armor/scene_combat_actor.h"
#include "player/target_registry/target_registration.h"
#include "scene/collision/scene_body_api.h"

u32 TerrainOverlay_QueueAddActor(u32 *);
u32 ScaledShadow_InitializeDefaultLarge(void *a, void *b);
void Armor_InitPaletteController(struct SceneCombatActor *);
s32 AnimSprite_InitLinked(struct AnimSprite *, void *, u16, u32, u8, u8, u8,
                          const struct ContactPosition *);
u32 SceneBody_SetKeyframeDisplay(struct SceneActorBody *, void *);
void Armor_InitCombatColliders(struct SceneCombatActor *, u32);
void Armor_InitParts(void *, u32, u32);

static inline void Armor_ResetParticle(struct BouncingSceneParticle *particle)
{
    particle->update = NULL;
    particle->destroy = NULL;
}

s32 Armor_InitFromScript(struct SceneCombatActor *actor, u32 actorId, u32 unused)
{
    struct ContactPosition position;
    struct AnimSpriteResource *resource;
    u32 partCount;
    s32 i;

    position.x = 0x480;
    position.y = 0x100;
    position.z = 0x480;
    actor->fieldB34 = 0;
    actor->kind = 0;
    actor->flags = 0x8001;
    actor->heading = 0;
    actor->targetHeading = 0;
    actor->behavior = 0x2c;
    actor->behaviorPhase = 0;
    actor->behaviorCounter = 0;
    actor->action = 0x2f;
    actor->actionPhase = 0;
    actor->actionReady = 0;
    actor->actionCounter = 0;
    actor->animationComplete = 0;
    actor->attachmentTimer = 0;
    actor->attachment = NULL;

    if (Script_SeekToKeyword('p')) {
        position.x = Script_GetValue();
        position.y = Script_GetValue();
        position.z = Script_GetValue();
    }
    actor->heading = Script_GetKeywordValue('d', 0);
    actor->maxHealth = Script_GetKeywordValue('l', 5000);
    actor->health = actor->maxHealth;
    actor->maxGuardHealth = Script_GetKeywordValue('s', 3000);
    actor->guardHealth = actor->maxGuardHealth;
    actor->guardThreshold = Script_GetKeywordValue('b', actor->maxHealth >> 1);
    actor->kind = Script_GetKeywordValue('t', 0);
    actor->defeatScript = Script_GetKeywordValue('e', 0);
    actor->contactScript = Script_GetKeywordValue('f', 0);
    actor->attackScript = Script_GetKeywordValue('m', 0);
    actor->attack = Script_GetKeywordValue('A', 0);
    actor->defense = Script_GetKeywordValue('D', 0);
    actor->rewardId = Script_GetKeywordValue('E', 0);
    actor->contactHundredths = Script_GetKeywordValue('S', 0);
    actor->contactCooldown = 0;
    actor->circleDelay = 0;
    if (Script_SeekToKeyword('i'))
        actor->flags |= 0x800;

    resource = ScriptProc_Start(0xCB05, 0x761E);
    actor->animationData = *resource;
    ResourceHeader_Relocate(&actor->animationData, resource);
    AnimSprite_InitLinked(&actor->anim, &actor->animationData, 0, 0, 2, 0, 0x3c, &position);
    Anim_SetKeyframes(&actor->anim, &actor->animationData, 0, 1, 0);
    Armor_ResetParticle(&actor->looseParticles[0]);
    Armor_ResetParticle(&actor->looseParticles[1]);
    Armor_ResetParticle(&actor->facingMarker);
    for (i = 0; i < 9; i++)
        Armor_ResetParticle(&actor->fragments[i]);
    AnimData_Load(&actor->fragmentAnimations[0], 0x24B9);
    AnimData_Load(&actor->fragmentAnimations[1], 0x24B9);
    AnimData_Load(&actor->particleAnimation, 0x24B9);
    AnimData_Load(&actor->markerAnimation, 0x24B9);
    Armor_InitPaletteController(actor);

    SceneBody_Init(&actor->body, actor->actorId, &position, 0, 4, actor);
    TerrainOverlay_QueueAddActor(&actor->body.id);
    SceneBody_SetKeyframeDisplay(&actor->body, &actor->anim);
    actor->anim.position = position;
    TargetRegistry_RegisterActor(&actor->colliderGroup.motionTarget, &actor->body,
                                 Armor_ReceiveTargetEvent);
    MotionTarget_SetFlag(&actor->colliderGroup.motionTarget, MOTION_TARGET_UNAVAILABLE);
    ScaledShadow_InitializeDefaultLarge(&actor->shadow, &actor->anim.position);
    ProximityVolume_TranslateBounds(&actor->navigation, &position);
    Armor_InitCombatColliders(actor, actorId);
    actor->lastContactFlags = 0;

    partCount = 0;
    switch (actor->kind) {
        case ARMOR_KIND_BRONZE:
        case ARMOR_KIND_IRON:
            actor->state.anchor.step = 0;
            actor->state.anchor.attackCooldown = 0;
            actor->state.anchor.savedPosition.x = -0x8000; /* no position saved yet */
            actor->state.anchor.savedPosition.y = -0x8000;
            actor->state.anchor.savedPosition.z = -0x8000;
            break;
        case 2:
        case 3:
            actor->state.common.step = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.secondaryCooldown = 0;
            actor->state.common.sequenceTimer = 0;
            partCount = actor->kind == 2 ? 1 : 3;
            break;
        case 4:
        case 5:
            actor->state.common.step = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.mode = 0;
            actor->state.common.secondaryCooldown = 0;
            actor->state.common.sequenceTimer = 0;
            actor->state.common.modeTimer = 0;
            partCount = actor->kind == 4 ? 1 : 2;
            break;
        case 6:
        case 7:
        case 12:
        case 13:
            actor->state.common.step = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.secondaryCooldown = 0;
            actor->state.common.sequenceTimer = 0;
            actor->state.common.modeTimer = 0;
            actor->state.common.stepTimer = 0;
            actor->state.common.savedAttack = actor->attack;
            actor->state.common.savedDefense = actor->defense;
            actor->state.full.cycleTimer = 0;
            partCount = 3;
            break;
        case 8:
        case 9:
        case 14:
        case 15:
            actor->state.common.step = 0;
            actor->state.common.mode = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.secondaryCooldown = 0x1A4;
            actor->state.common.sequenceTimer = 0;
            actor->state.common.modeTimer = 0;
            actor->state.common.stepTimer = 0;
            actor->state.common.savedAttack = actor->attack;
            actor->state.common.savedDefense = actor->defense;
            partCount = 3;
            break;
        case 10:
            actor->state.common.step = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.secondaryCooldown = 0;
            actor->state.common.sequenceTimer = 0;
            partCount = 3;
            break;
        case 11:
            actor->state.common.step = 0;
            actor->state.common.mode = 0;
            actor->state.common.attackCooldown = 0;
            actor->state.common.secondaryCooldown = 0;
            actor->state.common.sequenceTimer = 0;
            actor->state.common.modeTimer = 0;
            partCount = 2;
            break;
    }
    Armor_InitParts(&actor->parts, partCount, actor->kind);
    return 0;
}
