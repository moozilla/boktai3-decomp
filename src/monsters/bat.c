#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/collision/scene_body_api.h"
#include "global.h"
#include "monsters/bat.h"
#include "scene/actor/scene_actor_state.h"
#include "engine/video/render.h"
#include "engine/engine_globals.h"
#include "engine/video/display_sequence_inline.h"
#include "monsters/scene_actor_init_group.h"
#include "monsters/scene_actor_init_graphics.h"

void *Heap_Alloc(u32);

void Memory_Clear(void *, u32);

void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);

void Bat_InitProfile(void *);

void Bat_OnUpdate(void);

void Bat_GetFlightSpeed(void);

void Bat_UpdateFacingAnimation(void);

void Bat_ResetDirectionalAnimation(void);

void Bat_UpdateStagger(void);

void Bat_UpdateDefeatBlink(void);

void SceneActorReaction_OnEnemyDefault(void);

void SceneActorReaction_ResolveDamage(void);

void SceneActorPlacement_PlayResponseAndResetState(void);

void SceneActorReaction_SinkAndRemove(void);

void Bat_ResetToHome(void);

void Bat_WakeFromRoost(void);

void Bat_TryNoticePlayer(void);

void SceneActorScript_OnCommand(void *actor, const u16 *command);

void Bat_Update(void);

void Bat_Destroy(void *);

void AnimData_SelectPaletteBank(void *, s32);

void Bat_InitColliders(void *);

void SceneActorPlacement_HideActor(void *, s32);

void SceneActorAnimation_SelectDirectionalEntry(void *, s32);

void Anim_Step(void *, void *);

void SceneActorBehavior_InstallCallbackTables(void *);

void Bat_InstallActionCallbacks(void *);

void Bat_InstallFlightBehaviors(void *);

void Bat_InstallScriptedCallbacks(void *);

void Bat_RestartFlight(void *);

void ActorShadow_Disable(void *);

void SceneActorBehavior_InitializeShadow(void *);

void SceneActorTerrain_ReadScriptParameters(void *);

u8 SceneActorRegistry_LinkActor(void *);

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *);
void SceneActorPlacement_ShowActor(struct ChaseActor *, s32);
void SceneActorPlacement_ResumeResetControl(struct RoomActor *);
void SceneActorScript_ApplyRouteStartCommand(struct ChaseActor *, const u16 *);
void SceneActorScript_ApplyTargetResetCommand(struct ChaseActor *, const u8 *);
void Bat_LeaveRoost(struct ChaseActor *);
void Bat_OnVisibilityCommand(struct ChaseActor *, const u16 *);
static void (*sBatScriptCommands[])() = {
    SceneActorControl_RestoreInactiveDefaults,
    SceneActorPlacement_HideActor,
    SceneActorPlacement_ShowActor,
    SceneActorPlacement_ResumeResetControl,
    SceneActorScript_ApplyRouteStartCommand,
    SceneActorScript_ApplyTargetResetCommand,
    Bat_LeaveRoost,
    Bat_OnVisibilityCommand,
};

extern SceneActorCommandHandler gMonsterBaseScriptCommands[];

static inline void MonsterInit_InitializeBody(struct ChaseActor *actor)
{
    struct SceneActorBody *body = &actor->base.body;
    struct ContactPosition origin;
    s32 mode, firstLimit, secondLimit;
    s32 scriptVariant;
    actor->base.behaviorFlags = 0;
    actor->base.statusFlags = 0;
    actor->base.enabled = 0;
    actor->base.bounceTenths = 8;
    actor->base.placementFlags = MonsterInit_ReadKeywordHalfword('M', 0);
    ZeroFill8(&origin);
    mode = Script_GetKeywordValue('N', 0);

    MonsterInit_ReadTargeting(&MonsterInit_ReadAttacks(actor)->base.tracking);

    if (Script_SeekToKeyword('l')) {
        firstLimit = MonsterInit_ReadWord(0x12C);
        secondLimit = MonsterInit_ReadWord(0x12C);
    } else {
        firstLimit = 0;
        secondLimit = 0;
    }

    if (Script_GetKeywordValue('b', 0))
        MonsterInit_SetStatusFlags(actor, 0x200);
    actor->base.findScript = MonsterInit_ReadKeywordHalfword('F', 0);
    actor->base.scriptId = MonsterInit_ReadKeywordHalfword('R', 0);

    if (Script_SeekToKeyword('A')) {
        MonsterInit_SetInitialHealth(actor, MonsterInit_ReadHalfword(0));
        actor->base.bodyPower = MonsterInit_ReadByte(0);
        actor->base.defense = MonsterInit_ReadByte(0);
        actor->base.contactReward = MonsterInit_ReadByte(0);
        actor->base.bodyAttributes = MonsterInit_ReadHalfword(0);
        actor->base.bodyWeakness = MonsterInit_ReadHalfword(0);
    }

    MonsterInit_InitializeHealth(actor, MonsterInit_GetInitialHealth(actor), firstLimit, secondLimit);

    if (Script_SeekToKeyword('X')) {
        actor->base.experience = MonsterInit_ReadWord(0);
        actor->base.fieldA1 = MonsterInit_ReadByte(0);
    }
    actor->base.hudKind = MonsterInit_ReadKeywordHalfword('K', 2);
    scriptVariant = (s16)MonsterInit_ReadKeywordHalfword('V', -1);
    if ((s16)scriptVariant < 0)
        scriptVariant = 0xFFFF;
    actor->base.hudLabel = scriptVariant;
    if (Script_GetKeywordValue('H', 0))
        MonsterInit_SetStatusFlags(actor, 0x800);

    SceneBody_Init(body, mode, &origin, 0, 4, actor);
    SceneBody_SetSprite(body, actor->base.drawableKind ? 0 : actor->base.drawable);
    SceneBody_SetMovementProbe(body, actor->base.movementProbe, 0x40, 0x40);
}

static inline void MonsterInit_ReadBatPalette(struct ChaseActor *actor, u16 base, u16 alternate)
{
    s32 bank;
    actor->base.paletteOffset = MonsterInit_ReadKeywordHalfword('C', 0);
    actor->base.basePaletteBank = base;
    actor->base.paletteAlternateBank = alternate;
    MonsterInit_SetAlternatePaletteOffset(actor, MonsterInit_GetPaletteOffset(actor) + 0x2D4);
    bank = MonsterInit_GetPaletteBase(actor) + MonsterInit_GetPaletteOffset(actor);
    if (MonsterInit_GetDrawableKind(actor) == 0)
        AnimData_SelectPaletteBank(actor->base.drawable + 0x2C, bank);
    else
        *(u8 **)(actor->base.drawable + 0x68) = gPaletteBankData + (bank << 5);
    if (MonsterInit_GetDrawableKind(actor) == 1)
        MonsterInit_SetWidgetPalette((void *)(actor->base.drawable + 0x20),
                                     SceneActorRegistry_GetTotalLinks() - 0x5FFF);
}

static inline void MonsterInit_InstallPrimary(struct ChaseActor *actor, void *cb0, void *cb1,
                                              void *cb2, void *cb3, void *cb4, void *hidden,
                                              void *cb5, void *cb6, void *defaultReaction,
                                              void *targetQuery, void *damage, void *contact)
{
    MonsterInit_SetBehaviorFlags(actor, 0x2000);
    actor->base.onUpdate = cb0;
    MonsterInit_WriteCallback(&actor->base.animationQuery.opaque, cb1);
    actor->base.onEntry = cb2;
    actor->base.onAlternateEntry = cb3;
    actor->base.onStanding = cb4;
    actor->base.onReaction = cb5;
    actor->base.onDefeat = cb6;
    actor->base.onHidden = hidden;
    actor->base.defaultReaction = defaultReaction;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque, 0);
    MonsterInit_WriteCommandTable(&actor->base.commandTable.handlers, gMonsterBaseScriptCommands);
    actor->base.routeReset = 0;
    actor->base.targetQuery = targetQuery;
    actor->base.sinkCallback = SceneActorReaction_SinkAndRemove;
    actor->base.onDamage = damage;
    actor->base.onContact = contact;
    actor->base.onLanding = 0;
    MonsterInit_ClearMotion(actor);
}

static inline void Bat_InstallCompletionCallbacks(struct ChaseActor *actor)
{
    actor->base.onMessage = SceneActorScript_OnCommand;
    actor->base.update = (SceneActorResultCallback)Bat_Update;
    actor->base.destroy = (SceneActorResultCallback)Bat_Destroy;
}

static inline void MonsterInit_InstallBatRoutes(struct ChaseActor *actor)
{
    MonsterInit_WriteCommandTable(&actor->base.commandTable.handlers, sBatScriptCommands);
    actor->base.routeReset = Bat_ResetToHome;
    actor->base.reactionGate = Bat_WakeFromRoost;
    MonsterInit_WriteCallback(&actor->base.contactQuery.opaque,
                              Bat_TryNoticePlayer);
}

s32 Bat_Init(void *object)
{
    struct Bat *bat = object;
    struct ChaseActor *actor = object;
    struct ContactPosition origin;
    u32 hidden;
    s32 groundHeight;
    s32 offset;
    bat->flags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    MonsterInit_SetCategory(actor, MONSTER_CATEGORY_BAT);
    Bat_InitProfile(actor);
    if (actor->base.drawableKind == 0) {
        u8 *heap;
        actor->base.drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->base.drawable, 0x5C);
        heap = MonsterInit_Drawable(actor);
        MonsterInit_InitializeSprite(heap, 0xDA6D, 0x5BB7);
        if (actor->base.category == MONSTER_CATEGORY_LUN || MonsterInit_GetCategory(actor) == MONSTER_CATEGORY_GHOST)
            heap[7] = 1;
        actor->base.body.direction = 0;
    } else {
        u8 *heap;
        void *resource;
        actor->base.drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->base.drawable, 0x80);
        heap = actor->base.drawable;
        ZeroFill8(&origin);
        resource = ScriptProc_Start(0xCB05, 0xDA6D);
        *(struct DisplayResourceHeader *)heap = *(struct DisplayResourceHeader *)resource;
        ResourceHeader_Relocate(heap, resource);
        AnimSprite_InitLinked(heap + 0x20, heap, 0, 0, 2, 2, 0x3C, &origin);
        actor->base.animationIndex = 0xFF;
    }
    MonsterInit_InitializeBody(actor);
    if (Script_SeekToKeyword('g')) {
        bat->attackInterval = MonsterInit_ReadByte(0);
        bat->maxElapsed = MonsterInit_ReadByte(0);
    } else {
        bat->attackInterval = 0x3C;
        bat->maxElapsed = 3;
    }
    if (Script_GetKeywordValue('E', 0) == 0)
        actor->base.body.direction = 0;
    else
        actor->base.body.direction = 0x40;
    if (Script_SeekToKeyword('p')) {
        struct ContactPosition position;
        actor->base.body.position.x = MonsterInit_ReadHalfword(0);
        actor->base.body.position.y = MonsterInit_ReadHalfword(0);
        actor->base.body.position.z = MonsterInit_ReadHalfword(0);
        position = actor->base.body.position;
        if (MonsterInit_GetDirection(actor) == 0)
            position.x += 0x80;
        else
            position.z += 0x80;
        bat->initialPosition = position;
        actor->base.terrainCell = MonsterInit_CellId(&bat->initialPosition);
        groundHeight = MonsterInit_TerrainHeight(actor->base.terrainCell, &bat->initialPosition);
        actor->base.groundHeight = groundHeight;
        offset = (u16)actor->base.body.position.y - groundHeight;
        actor->base.heightOffset = offset;
        bat->height = offset;
        actor->base.body.position.y = actor->base.groundHeight;
        bat->roostGround = actor->base.groundHeight;
        bat->previousGround = actor->base.groundHeight;
    }
    MonsterInit_ReadBatPalette(actor, 0x2D2, 0x192);

    Bat_InitColliders(actor);
    MonsterInit_InstallPrimary(
        actor, Bat_OnUpdate, Bat_GetFlightSpeed, 0,
        Bat_UpdateFacingAnimation, Bat_ResetDirectionalAnimation, 0,
        Bat_UpdateStagger, Bat_UpdateDefeatBlink,
        SceneActorReaction_OnEnemyDefault, 0, SceneActorReaction_ResolveDamage,
        SceneActorPlacement_PlayResponseAndResetState);
    MonsterInit_InstallBatRoutes(actor);
    MonsterInit_SetStatusFlags(actor, 0x02100408);
    MonsterInit_SetMotionFlags(actor, 0x60);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    hidden = 0;
    if (MonsterInit_TestMotionFlags(actor, 4)) {
        MonsterInit_SetStatusFlags(actor, 0x2000);
        hidden = 1;
    }
    if (hidden != 1) {
        SceneActorTerrain_EnterState(actor, SCENE_ACTOR_STATE_ACTIVE, 0, BAT_ACTION_ROOST);
        SceneActorChase_SetControl(actor, MonsterInit_GetStandingControl(actor), 0);
    }
    MonsterInit_InitializeRegion(actor);
    if (MonsterInit_TestMotionFlags(actor, 0x40))
        MonsterInit_MaskColliderFlags(&actor->base.colliderA, ~0x100);
    if (Script_GetKeywordValue('S', 0) || !MonsterInit_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);
    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (actor->base.drawableKind == 0)
        DisplaySequence_Step(actor->base.drawable);
    else
        Anim_Step(actor->base.drawable + 0x20, actor->base.drawable);
    MonsterInit_InitializeReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    Bat_InstallActionCallbacks(actor);
    Bat_InstallFlightBehaviors(actor);
    Bat_InstallScriptedCallbacks(actor);
    actor->base.bounceTenths = 2;
    MonsterInit_Drawable(actor)[7] = 1;
    if (Script_GetKeywordValue('T', 0) == 0) {
        Bat_RestartFlight(actor);
    } else {
        bat->flags |= BAT_FLAG_ROOSTING;
        ActorShadow_Disable(actor->base.shadow);
    }
    MonsterInit_SaveControl(MonsterInit_SavedControlOf(actor), actor);
    Bat_InstallCompletionCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}

void Heap_Free(void *);

s32 Bat_Init(void *);

void Bat_Create(void)
{
    void *bat = Heap_Alloc(sizeof(struct Bat));
    if (bat != 0) {
        Memory_Clear(bat, sizeof(struct Bat));
        if (Bat_Init(bat) < 0) {
            Bat_Destroy(bat);
            Heap_Free(bat);
        }
    }
}
