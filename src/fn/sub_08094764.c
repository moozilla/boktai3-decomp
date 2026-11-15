// MATCHING_CONCESSION: register-pinning
#include "global.h"
extern const u8 gUnk_08605DB8[];

struct Bee32Block {
    u32 w[8];
};

s32 Script_SeekToKeyword(u32);
s32 Script_GetKeywordValue(u32, s32);
s32 Script_GetValue(void);
u8 *Script_GetPc(void);
void *Heap_Alloc(u32);
void Memory_Clear(void *, u32);
void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void SceneActorAnimation_InitEnemySequence(void *, u32);
void CpuSet(const void *, void *, u32);
void *ScriptProc_Start(u32, u32);
void ResourceHeader_Relocate(void *, void *);
void Widget_InitLinked(void *, void *, s32, s32, s32, s32, s32, void *);
void SceneActorRegistry_SetObjectContext(void *, void *, s32, s32);
void SceneActorControl_OnIdle(void);
void Bee_OnUpdate(void);
void sub_08093094(void);
void Bee_UpdateTurnAnimation(void);
void Bee_ResetIdleAnimation(void);
void Bee_UpdateMovementStop(void);
void Bee_UpdateDefeat(void);
void SceneActorReaction_OnEnemyDefault(void);
void SceneActorReaction_ResolveDamage(void);
void SceneActorPlacement_PlayResponseAndResetState(void);
void SceneActorReaction_SinkAndRemove(void);
void Slime_SetStateFlag(void);
void Bee_ResetRoute(void);
void SceneActorScript_OnCommand(void);
void Bee_OnPlayerInteraction(void);
void Bee_Destroy(void);
void Bee_OnDetectionCheck(void);
void Bee_InitProfile(void *);
void *TerrainModifiers_FindCellOverride(s32, s32);
s32 Div(s32, s32);
void SceneBody_Init(void *, s32, void *, s32, s32, void *);
void SceneBody_SetSprite(void *, void *);
void SceneBody_SetMovementProbe(void *, void *, s32, s32);
void AnimData_SelectPaletteBank(void *, u32);
extern u8 *gPaletteBankData;
s32 SceneActorScript_GetManagerField62(void);
void Bee_InitColliders(void *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorAnimation_SelectDirectionalEntry(void *, s32);
void Anim_Step(void *);
void SceneActorBehavior_InstallCallbackTables(void *);
void Bee_InitActionPreset(void *);
void Bee_InitBehaviorHandlers(void *);
void Bee_InitReactionHandlers(void *);
void SceneActorBehavior_InitializeShadow(void *);
void SceneActorTerrain_ReadScriptParameters(void *);
u8 SceneActorRegistry_LinkActor(void *);
void *Region_FindContaining(void *);

struct BeeVector {
    s16 x, y, z, pad;
} __attribute__((aligned(4)));
union BeePosition {
    struct BeeVector v;
    u32 words[2];
};
struct BeeRange {
    u32 word0;
    u8 unknown4[10];
    u8 behavior, flags;
    u16 extent, extentCopy;
    u8 unknown14[4];
    u32 threshold, squared, squaredCopy;
};
struct BeeDefaults {
    u32 flags2CC, flags2D0;
    u8 direction, state, phase, behavior;
    void *control;
    u8 controlKind;
    u8 unknown11[3];
    u16 height, motionFlags;
};

struct BeeActor {
    u8 unknown0[0x4];
    u8 *drawable;
    u8 drawableKind;
    u8 unknown9[0x37];
    u8 movementProbe[0x10];
    u32 id;
    u8 unknown54[0x5];
    u8 direction;
    u16 palette;
    union BeePosition position;
    union BeePosition motion;
    u8 unknown6C[0x2C];
    u8 category;
    u8 unknown99;
    u16 field9A;
    s16 health;
    u8 property9E;
    u8 property9F;
    u8 propertyA0;
    u8 propertyA1;
    u16 propertyA2;
    u16 propertyA4;
    u16 propertyA6;
    u16 propertyA8;
    u16 propertyAA;
    u32 propertyAC;
    u16 baseHealth;
    u16 propertyB2;
    u16 parametersB4[4];
    u16 parametersBC[4];
    u16 parametersC4[4];
    u32 parametersCC[4];
    struct BeeRange rangeState;
    u8 unknown100[4];
    u32 word104;
    u32 word108;
    u32 word10C;
    u32 word110;
    u32 flags114;
    struct BeeDefaults defaults;
    u8 unknown130[0xA];
    u16 colliderFlags;
    u8 unknown13C[0x3C];
    u16 responseSound;
    u8 unknown17A[0x66];
    u16 paletteBase;
    u16 paletteOther;
    u16 paletteActive;
    u16 paletteOffset;
    u8 unknown1E8[0x4];
    u32 scriptR;
    u32 scriptF;
    u8 unknown1F4[0x28];
    void *callback21C;
    void *callback220;
    void *callback224;
    void *callback228;
    void *callback22C;
    void *callback230;
    void *callback234;
    void *callback238;
    void *callback23C;
    void *callback240;
    u8 unknown244[4];
    void *callback248;
    void *callback24C;
    void *callback250;
    u8 unknown254[0x4];
    void *callback258;
    void *callback25C;
    void *callback260;
    void *callback264;
    void *callback268;
    void *callback26C;
    void *callback270;
    void *callback274;
    void *callback278;
    u8 unknown27C[0x2C];
    u8 state;
    u8 phase;
    u8 behavior;
    u8 unknown2AB[0x1];
    u32 counter;
    u8 controlPending;
    u8 entered;
    u8 prepared;
    u8 unknown2B3[0x1];
    u8 enabled;
    u8 controlKind;
    u8 unknown2B6[0x1];
    u8 field2B7;
    u8 unknown2B8[0x6];
    u16 groundHeight;
    u16 motionFlags;
    u8 unknown2C2[0x6];
    u16 field2C8;
    u8 unknown2CA[0x2];
    u32 flags2CC;
    u32 flags2D0;
    u16 flags2D4;
    u8 unknown2D6[0x12];
    u16 field2E8;
    u16 height;
    u8 unknown2EC[0x8];
    u16 terrainCell;
    u8 unknown2F6[0x2];
    u16 field2F8;
    u16 region;
    u8 unknown2FC[0x8];
    u32 word304;
    u8 unknown308[0xCC];
};
static inline u8 Bee_DrawableKind(void *object)
{
    struct BeeActor *actor = object;
    return actor->drawableKind;
}
static inline u32 Bee_ReadCategory(void *object)
{
    struct BeeActor *actor = object;
    return actor->category;
}

static inline u16 Bee_ReadPaletteBase(void *object)
{
    struct BeeActor *actor = object;
    return actor->paletteBase;
}

static inline u16 Bee_ReadPaletteOffset(void *object)
{
    struct BeeActor *actor = object;
    return actor->paletteOffset;
}
static inline void Bee_FillVector(u32 *fill, void *dest, u32 value)
{
    *fill = value;
    CpuSet(fill, dest, 0x05000002);
}

struct BeeSequenceState {
    const u16 *commands;
    u8 flags, frameCount, frameWeight, duration;
    u16 index, unknownA, speed, elapsed;
};
struct BeeSequenceDrawable {
    u32 flags;
    u8 unknown4[0xC];
    u16 frame;
    u8 unknown12[0x36];
    struct BeeSequenceState sequence;
};
static inline void Bee_StepSequence(void *obj)
{
    struct BeeSequenceDrawable *owner = obj;
    struct BeeSequenceState *state;
    const volatile u16 *command;
    u32 duration, flags, bit;
    state = &owner->sequence;
    {
        u32 offset = state->index << 1;
        const volatile u16 *table;
        table = owner->sequence.commands;
        command = (const volatile u16 *)((u32)table + offset);
    }
    owner->frame = *command >> 6;
    {
        u32 input = state->flags;
        register u32 first asm("r1");
        register u32 maskBit asm("r3") = 1;
        bit = maskBit;
        first = bit;
        first &= input;
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 4;
        else
            owner->flags &= ~4;
    }
    {
        u32 input = state->flags;
        u32 bit;
        register u32 first asm("r1");
        bit = 2;
        asm("" : "+r"(bit));

        first = bit;
        first &= input;

        asm("" : "+r"(first));
        first = (u8)first;
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 8;
        else
            owner->flags &= ~8;
    }
    {
        u32 elapsed = state->elapsed + 1;
        register u32 mask asm("r5");
        register u32 temp asm("r1");
        register u32 savedDuration asm("r3");
        state->elapsed = elapsed;
        temp = 0xFFFF;
        asm("" : "+r"(temp));

        mask = temp;
        duration = state->duration;
        elapsed = (u16)elapsed;
        savedDuration = duration;
        if (elapsed >= duration) {
            state->elapsed = 0;
            flags = state->flags;
            if (flags & 4) {
                u32 index = state->index;
                if (index == 0) {
                    u32 hold = 8;
                    hold &= flags;
                    if (hold) {
                        state->elapsed = savedDuration;
                    } else {
                        state->index = state->frameCount - 1;
                    }
                } else {
                    state->index = index - 1;
                }
            } else {
                u32 index = state->index + 1;
                u32 frameCount;
                u32 endFlag;
                state->index = index;
                frameCount = state->frameCount;
                if ((index & mask) >= frameCount) {
                    endFlag = flags & 8;

                    asm("" : "+r"(endFlag));
                    endFlag = (u8)endFlag;
                    if (endFlag) {
                        state->elapsed = duration;
                        {
                            u32 lastIndex = frameCount - 1;
                            state->index = lastIndex;
                        }
                    } else {
                        state->index = 0;
                    }
                }
            }
            {
                u32 offset = state->index << 1;
                const volatile u16 *table;
                table = state->commands;
                command = (const volatile u16 *)((u32)table + offset);
            }
            state->frameWeight = *command & 15;
            {
                register s32 weight asm("r1") = state->frameWeight;
                s32 speed;
                speed = state->speed;
                speed = (speed * weight) >> 6;
                state->duration = speed;
                if (!(u8)speed)
                    state->duration = 1;
            }
        }
    }
}

static inline void Bee_SetFlags2CC(struct BeeActor *actor, u32 mask)
{
    actor->flags2CC |= mask;
}
static inline void Bee_SetFlags2D0(struct BeeActor *actor, u32 mask)
{
    actor->flags2D0 |= mask;
}
static inline void Bee_SetMotionFlags(struct BeeActor *actor, u16 mask)
{
    actor->motionFlags |= mask;
}
static inline u32 Bee_OffsetPackedWord(u32 word, s32 offset)
{
    register u32 low asm("r1") = (u16)(word + offset);
    register u32 high asm("r0") = word & 0xFFFF0000;
    asm("" : "+r"(high));
    word = high;
    word |= low;
    return word;
}

struct BeeTerrainMap {
    u32 unknown0;
    u8 *cells;
    u8 unknown8[0x1C];
    u16 rows[1];
};
extern struct BeeTerrainMap *gTerrainMap;
extern u32 gTerrainWidth, gTerrainHeight;
static inline u32 Bee_FindPositionCell(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= gTerrainWidth || (u32)z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}
static inline u32 Bee_CellAtPosition(const struct BeeVector *position)
{
    return Bee_FindPositionCell(position->x >> 8, position->z >> 8);
}
static inline void Bee_WriteTerrainCell(struct BeeActor *actor, u16 cell)
{
    actor->terrainCell = cell;
}

static inline u8 *Bee_CellData(u32 cell)
{
    u8 *data = TerrainModifiers_FindCellOverride(cell, 1);
    if (data)
        return data + 4;
    return gTerrainMap->cells + 12 + cell * 4;
}
static inline s32 Bee_GroundHeight(u32 cell, struct BeeVector *position)
{
    u8 *data = Bee_CellData(cell);
    u32 shape = *data >> 4;
    s32 height = (*data & 15) << 8;
    u32 slope;
    switch (shape) {
        case 1:
            slope = *(u8 *)&position->z;
            break;
        case 2:
            slope = *(u8 *)&position->x;
            break;
        default:
            return height;
    }
    return height - slope;
}

static inline void Bee_SetKeyframePalette(void *object, s32 value)
{
    struct BeeKeyframeState {
        u8 unknown0[0x3A];
        u16 palette;
    };
    struct BeeKeyframeState *state = object;
    state->palette = value;
}

static inline void **Bee_InstallCallbacks(struct BeeActor *actor, void *update, void *contact,
                                          void *zero, void *turn, void *stop, void *defeat,
                                          void *reaction, void *damage)
{
    register void *stopControl asm("r8") = stop;
    register void *defeatControl asm("r9") = defeat;
    register void *reactionControl asm("r10") = reaction;
    register void *damageControl asm("r12") = damage;
    Bee_SetFlags2CC(actor, 0x2000);
    actor->callback274 = update;
    actor->callback260 = contact;
    actor->callback224 = zero;
    actor->callback228 = turn;
    actor->callback22C = Bee_ResetIdleAnimation;
    actor->callback230 = stopControl;
    actor->callback234 = defeatControl;
    actor->callback220 = zero;
    actor->callback278 = reactionControl;
    actor->callback270 = zero;
    {
        void **tableField = &actor->callback250;
        actor->callback248 = zero;
        actor->callback26C = zero;
        actor->callback238 = SceneActorReaction_SinkAndRemove;
        actor->callback264 = damageControl;
        actor->callback268 = SceneActorPlacement_PlayResponseAndResetState;
        actor->callback240 = zero;
        actor->word104 = 0;
        actor->word108 = 0;
        actor->word10C = 0;
        actor->word110 = 0;
        actor->flags114 = 0;
        return tableField;
    }
}

static inline s32 Bee_ReadInteger(s32 *out)
{
    if (Script_GetPc()) {
        *out = Script_GetValue();
        return 1;
    }
    return 0;
}
static inline s32 Bee_ReadParameterValue(s32 fallback)
{
    s32 value;
    if (!Bee_ReadInteger(&value))
        value = fallback;
    return value;
}

static inline s32 Bee_ReadValue(s32 fallback)
{
    return Bee_ReadParameterValue(fallback);
}

static inline u16 Bee_ReadMotionFlags(void *object)
{
    struct BeeActor *actor = object;
    return actor->motionFlags;
}
static inline u16 Bee_MotionFlags(void *object, u32 mask)
{
    struct BeeActor *actor = object;
    u16 value = Bee_ReadMotionFlags(actor);
    return value & mask;
}
static inline u8 Bee_TestMotionFlags(struct BeeActor *actor, u32 mask)
{
    if (Bee_MotionFlags(actor, mask))
        return 1;
    return 0;
}
static inline u8 Bee_RangeHasFlags(struct BeeRange *range, u32 mask)
{
    if (range->flags & mask)
        return 1;
    return 0;
}
static inline void Bee_SetRanges(struct BeeRange *range, s32 first, s32 second, u32 behavior)
{
    range->word0 = 0;
    range->extent = first;
    range->extentCopy = second;
    range->squared = first * first;
    range->squaredCopy = second * second;
    range->behavior = behavior;
    if (Bee_RangeHasFlags(range, 4))
        range->threshold = range->squared;
    else
        range->threshold = Div(range->squared * 8 - range->squared, 10);
}

static inline void *Bee_IdleCallback(struct BeeActor *actor)
{
    return actor->callback22C;
}
static inline void *Bee_TurnCallback(struct BeeActor *actor)
{
    register u32 offset asm("r6") = 0x228;
    asm("" : "+r"(offset));
    {
        register void **slot asm("r0") = (void *)((u8 *)actor + offset);
        return *slot;
    }
}

static inline void Bee_InstallControl(struct BeeActor *actor, void *callback, u32 kind)
{
    u32 zero = 0;
    u8 *prepared = &actor->prepared;
    *prepared = 1;
    actor->controlPending = zero;
    actor->controlKind = kind;
    actor->callback21C = callback;
    actor->field2C8 = zero;
    {
        u32 *flags = &actor->flags114;
        u32 mask = ~1;
        *flags &= mask;
    }
    actor->word104 = zero;
}
static inline void Bee_InstallInitialControl(struct BeeActor *actor, void *callback, u32 kind)
{
    u32 zero = 0;
    u8 *prepared = &actor->prepared;
    asm("" : "+r"(prepared) : : "r6");
    *prepared = 1;
    actor->controlPending = zero;
    actor->controlKind = kind;
    actor->callback21C = callback;
    actor->field2C8 = zero;
    {
        u32 *flags = &actor->flags114;
        u32 mask = ~1;
        *flags &= mask;
    }
    actor->word104 = zero;
}
static inline void Bee_SetDefaultControl(struct BeeActor *actor, void *callback)
{
    actor->callback21C = callback;
    actor->prepared = 1;
    actor->controlPending = 0;
}
static inline u8 Bee_InCurrentRegion(struct BeeActor *actor)
{
    if (*(u32 *)(*(u8 **)0x02000710 + 0x5A0) == actor->region)
        return 1;
    return 0;
}

static inline void Bee_WriteRegion(struct BeeActor *actor, u32 value)
{
    actor->region = value;
}

static inline s32 Bee_ReadParameters(struct BeeActor *actor)
{
    s32 i;
    if (Script_SeekToKeyword(0x61)) {
        for (i = 0; i <= 3; i++) {
            actor->parametersB4[i] = Bee_ReadParameterValue(0x18);
            actor->parametersBC[i] = Bee_ReadParameterValue(0x18);
            actor->parametersCC[i] = Bee_ReadParameterValue(0);
            actor->parametersC4[i] = Bee_ReadParameterValue(0);
        }
    } else {
        i = 0;
    }

    return i;
}

static inline void Bee_EnterState(struct BeeActor *actor, u32 state, u32 phase, u32 behavior)
{
    actor->state = state;
    actor->phase = phase;
    actor->behavior = behavior;
    actor->counter = 0;
    actor->entered = 1;
}

static inline u16 Bee_ReadHeight(void *object)
{
    struct BeeActor *actor = object;
    return actor->height;
}

static inline u32 Bee_ReadFlags2CC(void *object)
{
    struct BeeActor *actor = object;
    return actor->flags2CC;
}

static inline u32 Bee_ReadFlags2D0(void *object)
{
    struct BeeActor *actor = object;
    return actor->flags2D0;
}

static inline u32 Bee_ReadState(void *object)
{
    struct BeeActor *actor = object;
    return actor->state;
}

static inline u8 Bee_ReadPhase(void *object)
{
    struct BeeActor *actor = object;
    return actor->phase;
}

static inline u8 Bee_ReadBehavior(void *object)
{
    struct BeeActor *actor = object;
    return actor->behavior;
}

static inline void *Bee_ReadCallback21C(void *object)
{
    struct BeeActor *actor = object;
    return actor->callback21C;
}

static inline u8 Bee_ReadControlKind(void *object)
{
    struct BeeActor *actor = object;
    return actor->controlKind;
}
static inline void Bee_SaveDefaults(struct BeeActor *actor, const u8 *direction)
{
    struct BeeDefaults *out = &actor->defaults;
    out->motionFlags = Bee_ReadMotionFlags(actor);
    out->height = Bee_ReadHeight(actor);
    out->flags2CC = Bee_ReadFlags2CC(actor);
    out->flags2D0 = Bee_ReadFlags2D0(actor);
    out->direction = *direction;
    out->state = Bee_ReadState(actor);
    out->phase = Bee_ReadPhase(actor);
    out->behavior = Bee_ReadBehavior(actor);
    out->control = Bee_ReadCallback21C(actor);
    out->controlKind = Bee_ReadControlKind(actor);
}

static inline s32 Bee_ReadRangeValue(s32 fallback)
{
    if (Script_GetPc())
        return Script_GetValue();
    return fallback;
}

static inline void Bee_ReadRanges(struct BeeRange *range)
{
    s32 extent, extentCopy, behavior;
    if (Script_SeekToKeyword(0x65)) {
        extent = Bee_ReadRangeValue(0x30);
        if (Script_GetPc())
            behavior = (u8)Script_GetValue();
        else
            behavior = 0x40;
        extentCopy = extent;
    } else {
        extent = 0x30;
        extentCopy = 0x30;
        behavior = 0x40;
    }
    Bee_SetRanges(range, extent, extentCopy, behavior);
}

static inline void Bee_InitializeStats(struct BeeActor *actor, u16 baseHealth, s32 first,
                                       s32 second)
{
    register s32 health asm("r1") = baseHealth;
    s32 secondary = second;
    actor->flags2D4 = 0;
    Bee_SetDefaultControl(actor, SceneActorControl_OnIdle);
    health = (s16)health;
    if (health <= 0)
        health = 0;
    actor->health = health;
    actor->propertyAA = 0;
    if (secondary <= 0)
        secondary = first;
    actor->propertyA6 = first;
    actor->propertyA8 = secondary;
    actor->region = 0;
}

static inline void Bee_InitializeBody(struct BeeActor *actor, u32 *fill)
{
    u32 tmp2[2];
    void *body = &actor->id;
    u32 *flags = &actor->flags2CC;
    u32 zero = 0;
    s32 mode, secondary, primary, limit;
    *flags = zero;
    actor->flags2D0 = 0;
    actor->enabled = 0;
    actor->field2E8 = 8;
    actor->motionFlags = Script_GetKeywordValue(0x4D, 0);
    Bee_FillVector(fill, tmp2, zero);
    mode = Script_GetKeywordValue(0x4E, 0);

    Bee_ReadParameters(actor);

    Bee_ReadRanges(&actor->rangeState);

    if (Script_SeekToKeyword(0x6C)) {
        primary = Bee_ReadRangeValue(0x12C);
        secondary = Bee_ReadRangeValue(0x12C);
    } else {
        primary = 0;
        secondary = 0;
    }

    if (Script_GetKeywordValue(0x62, 0))
        Bee_SetFlags2D0(actor, 0x200);
    actor->scriptF = (u16)Script_GetKeywordValue(0x46, 0);
    actor->scriptR = (u16)Script_GetKeywordValue(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        actor->baseHealth = Bee_ReadValue(0);
        actor->property9E = Bee_ReadValue(0);
        actor->property9F = Bee_ReadValue(0);
        actor->propertyA0 = Bee_ReadValue(0);
        actor->propertyA2 = Bee_ReadValue(0);
        actor->propertyA4 = Bee_ReadValue(0);
    }

    Bee_InitializeStats(actor, actor->baseHealth, primary, secondary);

    if (Script_SeekToKeyword(0x58)) {
        actor->propertyAC = Bee_ReadValue(0);
        actor->propertyA1 = Bee_ReadValue(0);
    }
    actor->propertyB2 = Script_GetKeywordValue(0x4B, 2);
    limit = (s16)Script_GetKeywordValue(0x56, -1);
    if ((s16)limit < 0)
        limit = 0xFFFF;
    actor->field9A = limit;
    if (Script_GetKeywordValue(0x48, 0))
        Bee_SetFlags2D0(actor, 0x800);

    SceneBody_Init(body, mode, tmp2, 0, 4, actor);
    SceneBody_SetSprite(body, Bee_DrawableKind(actor) ? 0 : actor->drawable);
    SceneBody_SetMovementProbe(body, actor->movementProbe, 0x40, 0x40);
}

struct BeeContext {
    u8 unknown0[0x3D4];
    u32 routeFlags;
    u16 routeHeight;
    u16 routeGround;
    u8 routeReturnMode;
    u8 unknown3DD[0x4C];
    u8 routeDirection;
    u8 unknown42A[0x2];
    u16 routeDuration;
    u8 unknown42E[0x12];
    void *routeAnchor;
    u8 unknown444[0x44];
    struct BeeVector savedPosition;
};

static inline u8 *Bee_GetDrawable(struct BeeActor *actor)
{
    return actor->drawable;
}
static inline void Bee_LoadResource(void *resource, u32 hash)
{
    AnimData_Load(resource, hash);
}
static inline void Bee_LoadSequence(void *drawable, u32 hash)
{
    SceneActorAnimation_InitEnemySequence(drawable, hash);
}
static inline void Bee_SetCategory(struct BeeActor *actor, u32 category)
{
    actor->category = category;
}

static inline void Bee_ClearRoute(struct BeeContext *context, u32 *outZero)
{
    u32 *flags = &context->routeFlags;
    u32 zero = 0;
    *flags = zero;
    *outZero = zero;
}

struct BeeKeyframeDrawable {
    u8 unknown0[0x20];
    u8 unknown20[0x3A];
    u16 palette;
};
static inline void Bee_ApplyPalette(struct BeeActor *actor, u32 base, u32 other)
{
    u32 combined;
    actor->paletteOffset = Script_GetKeywordValue(0x43, 0);
    actor->paletteBase = base;
    actor->paletteOther = other;
    actor->paletteActive = Bee_ReadPaletteOffset(actor) + base;
    combined = Bee_ReadPaletteBase(actor) + Bee_ReadPaletteOffset(actor);
    if (Bee_DrawableKind(actor) == 0)
        AnimData_SelectPaletteBank(actor->drawable + 0x2C, combined);
    else
        *(u8 **)(actor->drawable + 0x68) = gPaletteBankData + combined * 32;
    if (Bee_DrawableKind(actor) == 1) {
        u32 value = SceneActorScript_GetManagerField62();
        Bee_SetKeyframePalette(actor->drawable + 0x20, value - 0x5FFF);
    }
}

static inline void Bee_SetSpecialHandlers(struct BeeActor *actor)
{
    actor->callback248 = Bee_ResetRoute;
    actor->callback23C = Slime_SetStateFlag;
    actor->callback270 = Bee_OnDetectionCheck;
}
struct BeeCollider {
    u8 unknown0[6];
    u16 flags;
};
static inline void Bee_ClearColliderFlags(struct BeeCollider *collider, u32 mask)
{
    collider->flags &= ~mask;
}

static inline void Bee_ClearResetWord(u32 zero, u32 *word)
{
    asm("" : "+r"(word) : : "r0");
    *word = zero;
}

static inline void Bee_InitializeTables(struct BeeActor *actor)
{
    Bee_ClearResetWord(0, &actor->word304);
    Bee_EnterState(actor, 0, 2, 0);
    Bee_InstallInitialControl(actor, Bee_TurnCallback(actor), 1);

    SceneActorBehavior_InstallCallbackTables(actor);
    Bee_InitActionPreset(actor);
    Bee_InitBehaviorHandlers(actor);
    Bee_InitReactionHandlers(actor);
}
static inline void Bee_SetScriptCallbacks(struct BeeActor *actor)
{
    actor->callback24C = SceneActorScript_OnCommand;
    actor->callback258 = Bee_OnPlayerInteraction;
    actor->callback25C = Bee_Destroy;
}

static inline void Bee_SavePosition(struct BeeVector *out, u32 xy, u32 z)
{
    u32 *words = (void *)out;
    words[0] = xy;
    words[1] = z;
}
static inline u8 Bee_GetDirection(struct BeeActor *actor)
{
    return actor->direction;
}

s32 Bee_Init(struct BeeActor *actor)
{
    struct BeeContext *context = (void *)actor;
    u32 zero;
    u32 fill;
    u32 tmp[2];
    void *res;
    u32 flag;
    s32 routeDirection, groundHeight;
    u32 xy, z;

    Bee_ClearRoute(context, &zero);
    SceneActorRegistry_SetObjectContext(actor, actor, zero, 0);
    Bee_SetCategory(actor, 0x14);
    Bee_InitProfile(actor);

    if (Bee_DrawableKind(actor) == 0) {
        u8 *heap;
        actor->drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->drawable, 0x5C);
        heap = Bee_GetDrawable(actor);
        Bee_LoadResource(heap + 0x2C, 0x9506);
        Sprite_Init(heap, heap + 0x2C, 0);
        Bee_LoadSequence(heap, 0x62C7);
        if (Bee_ReadCategory(actor) == 0x11 || Bee_ReadCategory(actor) == 0x17)
            heap[7] = 1;
        actor->direction = 0;
    } else {
        u8 *heap;
        actor->drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->drawable, 0x80);
        heap = Bee_GetDrawable(actor);
        Bee_FillVector(&fill, tmp, zero);
        res = ScriptProc_Start(0xCB05, 0x9506);
        *(struct Bee32Block *)heap = *(struct Bee32Block *)res;
        ResourceHeader_Relocate(heap, res);
        Widget_InitLinked(heap + 0x20, heap, 0, 0, 2, 2, 0x3C, tmp);
        actor->field2B7 = 0xFF;
    }

    Bee_InitializeBody(actor, &fill);

    if (Script_SeekToKeyword(0x50)) {
        routeDirection = Bee_ReadValue(0x68);
        context->routeDirection = routeDirection;
        context->routeReturnMode = 0;
        context->routeDuration = Bee_ReadValue(0x64);
    }

    if (Script_SeekToKeyword(0x70)) {
        actor->position.v.x = Bee_ReadValue(0);
        actor->position.v.y = Bee_ReadValue(0);
        actor->position.v.z = Bee_ReadValue(0);
        xy = actor->position.words[0];
        z = actor->position.words[1];
        if (Bee_GetDirection(actor) == 0)
            xy = Bee_OffsetPackedWord(xy, 0x80);
        else
            z = Bee_OffsetPackedWord(z, 0x80);
        Bee_SavePosition(&context->savedPosition, xy, z);
        Bee_WriteTerrainCell(actor, Bee_CellAtPosition(&context->savedPosition));
        groundHeight = Bee_GroundHeight(actor->terrainCell, &context->savedPosition);
        actor->groundHeight = groundHeight;
        actor->height = actor->position.v.y - groundHeight;
        context->routeHeight = actor->height;
        actor->position.v.y = actor->groundHeight;
        context->routeGround = actor->groundHeight;
    }

    context->routeAnchor = 0;
    actor->responseSound = Script_GetKeywordValue(0x6E, 0);
    Bee_ApplyPalette(actor, 0xF4, 0x192);

    Bee_InitColliders(actor);
    {
        void **tableField = Bee_InstallCallbacks(
            actor, Bee_OnUpdate, sub_08093094, 0, Bee_UpdateTurnAnimation, Bee_UpdateMovementStop,
            Bee_UpdateDefeat, SceneActorReaction_OnEnemyDefault, SceneActorReaction_ResolveDamage);
        *tableField = (void *)gUnk_08605DB8;
    }
    Bee_SetSpecialHandlers(actor);
    Bee_SetFlags2D0(actor, 0x02100408);
    Bee_SetMotionFlags(actor, 0x60);
    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    flag = 0;
    if (Bee_TestMotionFlags(actor, 4)) {
        Bee_SetFlags2D0(actor, 0x2000);
        flag = 1;
    }
    if (flag != 1) {
        Bee_EnterState(actor, 0, 0, 0);
        Bee_InstallControl(actor, Bee_IdleCallback(actor), 0);
    }

    if (Bee_TestMotionFlags(actor, 2))
        Bee_WriteRegion(actor, *(u32 *)(*(u8 **)0x02000710 + 0x5A0));
    else
        Bee_WriteRegion(actor, (u32)Region_FindContaining(&actor->position.v));

    if (Bee_TestMotionFlags(actor, 0x40))
        Bee_ClearColliderFlags((void *)((u8 *)actor + 0x134), 0x100);

    if (Script_GetKeywordValue(0x53, 0) != 0 || !Bee_InCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);

    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (Bee_DrawableKind(actor) == 0)
        Bee_StepSequence(actor->drawable);
    else {
        register u8 *drawable asm("r1") = actor->drawable;
        Anim_Step(drawable + 0x20);
    }

    Bee_InitializeTables(actor);
    actor->field2E8 = 2;
    actor->drawable[7] = 1;
    Bee_SaveDefaults(actor, &actor->direction);
    Bee_SetScriptCallbacks(actor);
    if (!SceneActorRegistry_LinkActor(actor))
        return -1;
    return 0;
}
