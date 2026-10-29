// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "render.h"

extern const u8 gUnk_08605C74[];

struct BatResourceHeader {
    u32 words[8];
};
struct BatCoordinates {
    s16 x, y, z, padding;
};
union BatPosition {
    struct BatCoordinates position;
    u32 words[2];
};
struct BatRange {
    u32 target;
    u8 unknown4[10];
    u8 behavior, flags;
    u16 range, rangeCopy;
    u32 unknown14, thresholdSquared, rangeSquared, rangeSquaredCopy;
};
struct BatSavedState {
    u32 flags, flags2;
    u8 facing, state, phase, behavior;
    void *control;
    u8 latch, unknown11[3];
    u16 height, properties;
};
struct BatEnemy {
    u8 actor[0x3D4];
    u32 flightFlags;
    u16 heightOffset;
    u8 flapPeriod, unknown3DB, flapCount, unknown3DD;
    u16 groundHeight;
    u8 unknown3E0[10];
    u16 savedGroundHeight;
    u8 unknown3EC[0x48];
    union BatPosition center;
};
struct BatActor {
    u8 unknown0[0x4];
    u8 *drawable;
    u8 drawableKind;
    u8 unknown9[0x50];
    u8 facing;
    u8 unknown5A[0x2];
    union BatPosition position;
    u8 unknown64[0x34];
    u8 category;
    u8 unknown99[0x1];
    u16 field9A;
    u16 health;
    u8 field9E;
    u8 field9F;
    u8 fieldA0;
    u8 fieldA1;
    u16 fieldA2;
    u16 fieldA4;
    u16 fieldA6;
    u16 fieldA8;
    u16 fieldAA;
    u32 fieldAC;
    u16 defaultHealth;
    u16 fieldB2;
    u16 parametersB4[4];
    u16 parametersBC[4];
    u16 parametersC4[4];
    u32 parametersCC[4];
    struct BatRange range;
    u8 unknown100[0x4];
    u32 field104;
    u32 field108;
    u32 field10C;
    u32 field110;
    u32 field114;
    struct BatSavedState saved;
    u8 unknown130[0xA];
    u16 field13A;
    u8 unknown13C[0xA4];
    u16 field1E0;
    u16 field1E2;
    u16 field1E4;
    u16 field1E6;
    u8 unknown1E8[0x4];
    u32 field1EC;
    u32 field1F0;
    u8 unknown1F4[0x28];
    void *field21C;
    u32 field220;
    u32 field224;
    void *field228;
    void *field22C;
    void *field230;
    void *field234;
    void *field238;
    void *field23C;
    u32 field240;
    u8 unknown244[0x4];
    void *field248;
    void *field24C;
    const u8 *field250;
    u8 unknown254[0x4];
    void *field258;
    void *field25C;
    void *field260;
    void *field264;
    void *field268;
    u32 field26C;
    void *field270;
    void *field274;
    void *field278;
    u8 unknown27C[0x2C];
    u8 field2A8;
    u8 field2A9;
    u8 field2AA;
    u8 unknown2AB[0x1];
    u32 field2AC;
    u8 field2B0;
    u8 field2B1;
    u8 field2B2;
    u8 unknown2B3[0x1];
    u8 field2B4;
    u8 field2B5;
    u8 unknown2B6[0x1];
    u8 field2B7;
    u8 unknown2B8[0x6];
    u16 field2BE;
    u16 properties;
    u8 unknown2C2[0x6];
    u16 field2C8;
    u8 unknown2CA[0x2];
    u32 flags;
    u32 motionFlags;
    u16 field2D4;
    u8 unknown2D6[0x12];
    u16 field2E8;
    u16 field2EA;
    u8 unknown2EC[0x8];
    u16 field2F4;
    u8 unknown2F6[0x4];
    u16 region;
    u8 unknown2FC[0x8];
    u32 field304;
    u8 unknown308[0xCC];
    u32 field3D4;
    u16 field3D8;
    u8 field3DA;
    u8 unknown3DB[0x1];
    u8 field3DC;
    u8 unknown3DD[0x1];
    u16 field3DE;
    u8 unknown3E0[0xA];
    u16 field3EA;
    u8 unknown3EC[0x48];
    union BatPosition center;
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
void SceneActorRegistry_SetObjectContext(void *, void *, s32, void *);
void SceneActorControl_SetDefaultProfile(void *);
void SceneActorControl_OnIdle(void);
void Bat_OnUpdate(void);
void SceneActorControl_GetTravelProfile(void);
void SceneActorControl_UpdateFacingAnimation(void);
void SceneActorControl_ResetDirectionalAnimation(void);
void SceneActorControl_ConvergeSavedMotion(void);
void SceneActorControl_CompleteScriptedResponse(void);
void SceneActorReaction_OnEnemyDefault(void);
void SceneActorReaction_ResolveDamage(void);
void SceneActorPlacement_PlayResponseAndResetState(void);
void SceneActorReaction_SinkAndRemove(void);
void SceneActorControl_RestoreMotion(void);
void SceneActorControl_SetCollisionResponse(void);
void SceneActorControl_TryActivateProximityResponse(void);
void SceneActorScript_OnCommand(void);
void SceneActorControl_BindPrimaryPlayer(void);
void Bat_Destroy(void);
void *TerrainModifiers_FindCellOverride(s32, s32);
s32 Div(s32, s32);
void SceneBody_Init(void *, s32, void *, s32, s32, void *);
void SceneBody_SetSprite(void *, void *);
void SceneBody_SetMovementProbe(void *, void *, s32, s32);
void AnimData_SelectPaletteBank(void *, s32);
s32 SceneActorScript_GetManagerField62(void);
void SceneActorControl_InitContactColliders(void *);
void SceneActorPlacement_HideActor(void *, s32);
void SceneActorAnimation_SelectDirectionalEntry(void *, s32);
void Anim_Step(void *, void *);
void SceneActorRegistry_RegisterCategoryReceiver(void *);
void SceneActorBehavior_InstallCallbackTables(void *);
void SceneActorControl_SetDefaultPreset(void *);
void SceneActorControl_SetApproachCallbacks(void *);
void SceneActorControl_SetStoredMotionCallbacks(void *);
void SceneActorControl_RestartPositionCurve(void *);
void ActorShadow_Disable(void *);
void SceneActorBehavior_InitializeShadow(void *);
void SceneActorTerrain_ReadScriptParameters(void *);
u8 SceneActorRegistry_LinkActor(void *);
s32 Region_FindContaining(void *);

static inline s32 Bat_08084F44_Arg(s32 dflt)
{
    if (Script_GetPc())
        return Script_GetValue();
    return dflt;
}

static inline u8 Bat_ReadByteArgument(u8 defaultValue)
{
    if (Script_GetPc())
        return Script_GetValue();
    return defaultValue;
}
static inline u16 Bat_ReadHalfArgument(u16 defaultValue)
{
    if (Script_GetPc())
        return Script_GetValue();
    return defaultValue;
}
static inline s16 Bat_ReadSignedHalfArgument(s16 defaultValue)
{
    if (Script_GetPc())
        return Script_GetValue();
    return defaultValue;
}

static inline void Bat_AddMotionFlags(struct BatActor *actor, u32 mask)
{
    actor->motionFlags |= mask;
}
static inline void Bat_AddProperties(struct BatActor *actor, u16 mask)
{
    actor->properties |= mask;
}
static inline void Bat_ClearSavedFlags(struct BatActor *actor, u32 mask)
{
    actor->field114 &= ~mask;
}

static inline void Bat_SelectState(struct BatActor *actor, u8 state, u8 phase, u8 behavior)
{
    actor->field2A8 = state;
    actor->field2A9 = phase;
    actor->field2AA = behavior;
}
static inline void Bat_ResetStateEntry(struct BatActor *actor)
{
    actor->field2AC = 0;
    actor->field2B1 = 1;
}
static inline void *Bat_GetEntryControl(struct BatActor *actor)
{
    return actor->field22C;
}
static inline void Bat_BindControl(struct BatActor *actor, void *control)
{
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    actor->field2B5 = 0;
    actor->field21C = control;
}
static inline void Bat_ResetMotion(struct BatActor *actor)
{
    actor->field2C8 = 0;
    Bat_ClearSavedFlags(actor, 1);
    actor->field104 = 0;
}

static inline u16 Bat_ReadHalfKeyword(u16 keyword, s32 fallback)
{
    return Script_GetKeywordValue(keyword, fallback);
}
static inline s16 Bat_ReadSignedHalfKeyword(u16 keyword, s32 fallback)
{
    return Script_GetKeywordValue(keyword, fallback);
}

static inline s32 Bat_ReadParameterArrays(struct BatActor *actor)
{
    s32 i;
    if (Script_SeekToKeyword(0x61)) {
        for (i = 0; i <= 3; i++) {
            actor->parametersB4[i] = Bat_ReadHalfArgument(0x18);
            actor->parametersBC[i] = Bat_ReadHalfArgument(0x18);
            actor->parametersCC[i] = Bat_08084F44_Arg(0);
            actor->parametersC4[i] = Bat_ReadHalfArgument(0);
        }
    } else {
        i = 0;
    }
    return i;
}

static inline u8 Bat_HasProperties(struct BatActor *actor, u16 mask)
{
    if (actor->properties & mask)
        return 1;
    return 0;
}
static inline u8 Bat_RangeHasFlags(struct BatRange *range, u8 mask)
{
    if (range->flags & mask)
        return 1;
    return 0;
}

static inline void Bat_InitRange(struct BatRange *range, s32 radius, s32 radiusCopy, u8 behavior)
{
    u32 threshold;
    range->target = 0;
    range->range = radius;
    range->rangeCopy = radiusCopy;
    range->rangeSquared = radius * radius;
    range->rangeSquaredCopy = radiusCopy * radiusCopy;
    range->behavior = behavior;
    if (Bat_RangeHasFlags(range, 4))
        threshold = range->rangeSquared;
    else
        threshold = Div(range->rangeSquared * 8 - range->rangeSquared, 10);
    range->thresholdSquared = threshold;
}
static inline void Bat_ReadRange(struct BatRange *range)
{
    s32 radius, radiusCopy;
    u8 behavior;
    if (Script_SeekToKeyword(0x65)) {
        radius = Bat_08084F44_Arg(0x30);
        if (Script_GetPc())
            behavior = (u8)Script_GetValue();
        else
            behavior = 0x40;
        radiusCopy = radius;
    } else {
        radius = 0x30;
        radiusCopy = 0x30;
        behavior = 0x40;
    }
    Bat_InitRange(range, radius, radiusCopy, behavior);
}

static inline void Bat_InitHealth(struct BatActor *actor, s16 health)
{
    if (health <= 0)
        health = 0;
    actor->health = health;
}
static inline void Bat_ReadActorParameters(struct BatActor *actor)
{
    u32 bodyParameters[2];
    s32 mode, secondLimit, firstLimit, limit, statLimit;
    u32 defaultHealth;
    void *body = (u8 *)actor + 0x50;
    actor->flags = 0;
    actor->motionFlags = 0;
    actor->field2B4 = 0;
    actor->field2E8 = 8;
    actor->properties = Bat_ReadHalfKeyword(0x4D, 0);
    ZeroFill8(bodyParameters);
    mode = Script_GetKeywordValue(0x4E, 0);

    Bat_ReadParameterArrays(actor);

    Bat_ReadRange(&actor->range);

    if (Script_SeekToKeyword(0x6C)) {
        firstLimit = Bat_08084F44_Arg(0x12C);
        secondLimit = Bat_08084F44_Arg(0x12C);
    } else {
        firstLimit = 0;
        secondLimit = 0;
    }

    if (Script_GetKeywordValue(0x62, 0))
        Bat_AddMotionFlags(actor, 0x200);
    actor->field1F0 = (u16)Script_GetKeywordValue(0x46, 0);
    actor->field1EC = (u16)Script_GetKeywordValue(0x52, 0);

    if (Script_SeekToKeyword(0x41)) {
        actor->defaultHealth = Bat_ReadSignedHalfArgument(0);
        actor->field9E = Bat_ReadByteArgument(0);
        actor->field9F = Bat_ReadByteArgument(0);
        actor->fieldA0 = Bat_ReadByteArgument(0);
        actor->fieldA2 = Bat_ReadHalfArgument(0);
        actor->fieldA4 = Bat_ReadHalfArgument(0);
    }

    defaultHealth = actor->defaultHealth;
    limit = secondLimit;
    actor->field2D4 = 0;
    actor->field21C = SceneActorControl_OnIdle;
    actor->field2B2 = 1;
    actor->field2B0 = 0;
    Bat_InitHealth(actor, defaultHealth);
    actor->fieldAA = 0;
    if (limit <= 0)
        limit = firstLimit;
    actor->fieldA6 = firstLimit;
    actor->fieldA8 = limit;
    actor->region = 0;

    if (Script_SeekToKeyword(0x58)) {
        actor->fieldAC = Bat_08084F44_Arg(0);
        actor->fieldA1 = Bat_ReadByteArgument(0);
    }
    actor->fieldB2 = Bat_ReadHalfKeyword(0x4B, 2);
    statLimit = Bat_ReadSignedHalfKeyword(0x56, -1);
    if ((s16)statLimit < 0)
        statLimit = 0xFFFF;
    actor->field9A = statLimit;
    if (Script_GetKeywordValue(0x48, 0))
        Bat_AddMotionFlags(actor, 0x800);

    SceneBody_Init(body, mode, bodyParameters, 0, 4, actor);
    SceneBody_SetSprite(body, actor->drawableKind ? 0 : actor->drawable);
    SceneBody_SetMovementProbe(body, (u8 *)actor + 0x40, 0x40, 0x40);
}
struct BatWidget {
    u8 unknown0[0x3A];
    u16 layer;
};
static inline void Bat_SetWidgetLayer(struct BatWidget *widget, s32 layer)
{
    widget->layer = layer;
}
static inline void Bat_InitPalette(struct BatActor *actor, u16 normal, u16 inactive, u16 active)
{
    s32 bank;
    actor->field1E6 = Bat_ReadHalfKeyword(0x43, 0);
    actor->field1E0 = normal;
    actor->field1E2 = inactive;
    actor->field1E4 = actor->field1E6 + active;
    bank = actor->field1E0 + actor->field1E6;
    if (actor->drawableKind == 0)
        AnimData_SelectPaletteBank(actor->drawable + 0x2C, bank);
    else
        *(u8 **)(actor->drawable + 0x68) = gPaletteBankData + (bank << 5);
    if (actor->drawableKind == 1) {
        Bat_SetWidgetLayer((struct BatWidget *)(actor->drawable + 0x20),
                           SceneActorScript_GetManagerField62() - 0x5FFF);
    }
}
static inline void Bat_AddActorFlags(struct BatActor *actor, u32 mask)
{
    actor->flags |= mask;
}
static inline void Bat_InitCallbacks(struct BatActor *actor, void *update, void *travel,
                                     u32 initial, void *facing, void *motionInput,
                                     void *responseInput, void *reactionInput, void *damageInput)
{
    register void *motion asm("r8") = motionInput;
    register void *response asm("r9") = responseInput;
    register void *reaction asm("r10") = reactionInput;
    register void *damage asm("r12") = damageInput;
    const u8 **sequenceTable;
    Bat_AddActorFlags(actor, 0x2000);
    actor->field274 = update;
    actor->field260 = travel;
    actor->field224 = initial;
    actor->field228 = facing;
    {
        void *reset = SceneActorControl_ResetDirectionalAnimation;
        asm("" : "+r"(reset));
        actor->field22C = reset;
    }
    actor->field230 = motion;
    actor->field234 = response;
    actor->field220 = initial;
    actor->field278 = reaction;
    actor->field270 = initial;
    sequenceTable = &actor->field250;
    actor->field248 = initial;
    actor->field26C = initial;
    actor->field238 = SceneActorReaction_SinkAndRemove;
    actor->field264 = damage;
    {
        void *placement = SceneActorPlacement_PlayResponseAndResetState;
        asm("" : "+r"(placement));
        actor->field268 = placement;
    }
    actor->field240 = initial;
    actor->field104 = initial;
    actor->field108 = initial;
    actor->field10C = initial;
    actor->field110 = initial;
    actor->field114 = initial;
    *sequenceTable = gUnk_08605C74;
    actor->field248 = SceneActorControl_RestoreMotion;
    actor->field23C = SceneActorControl_SetCollisionResponse;
    actor->field270 = SceneActorControl_TryActivateProximityResponse;
    Bat_AddMotionFlags(actor, 0x02100408);
    Bat_AddProperties(actor, 0x60);
}
static inline u16 Bat_GetProperties(struct BatActor *actor)
{
    return actor->properties;
}
static inline u16 Bat_GetHeightOffset(struct BatActor *actor)
{
    return actor->field2EA;
}
static inline u32 Bat_GetFlags(struct BatActor *actor)
{
    return actor->flags;
}
static inline u32 Bat_GetMotionFlags(struct BatActor *actor)
{
    return actor->motionFlags;
}
static inline u8 Bat_GetFacing(struct BatActor *actor)
{
    return actor->facing;
}
static inline u8 Bat_GetState(struct BatActor *actor)
{
    return actor->field2A8;
}
static inline u8 Bat_GetPhase(struct BatActor *actor)
{
    return actor->field2A9;
}
static inline u8 Bat_GetBehavior(struct BatActor *actor)
{
    return actor->field2AA;
}
static inline void *Bat_GetControl(struct BatActor *actor)
{
    return actor->field21C;
}
static inline u8 Bat_GetEntryLatch(struct BatActor *actor)
{
    return actor->field2B5;
}

static inline void Bat_SaveInitialState(struct BatActor *actor, struct BatSavedState *saved)
{
    saved->properties = Bat_GetProperties(actor);
    saved->height = Bat_GetHeightOffset(actor);
    saved->flags = Bat_GetFlags(actor);
    saved->flags2 = Bat_GetMotionFlags(actor);
    saved->facing = Bat_GetFacing(actor);
    saved->state = Bat_GetState(actor);
    saved->phase = Bat_GetPhase(actor);
    saved->behavior = Bat_GetBehavior(actor);
    saved->control = Bat_GetControl(actor);
    saved->latch = Bat_GetEntryLatch(actor);
    actor->field24C = SceneActorScript_OnCommand;
    actor->field258 = SceneActorControl_BindPrimaryPlayer;
    actor->field25C = Bat_Destroy;
}

static inline void Bat_SetCategory(struct BatActor *actor, u8 category)
{
    actor->category = category;
}
static inline u8 *Bat_InitSprite(u8 *heap, u16 resource, u16 sequence, struct BatActor *actor)
{
    u8 *sprite = heap;
    AnimData_Load(sprite + 0x2C, resource);
    Sprite_Init(sprite, sprite + 0x2C, 0);
    SceneActorAnimation_InitEnemySequence(sprite, sequence);
    if (actor->category == 0x11 || actor->category == 0x17)
        sprite[7] = 1;
    return sprite;
}
static inline void Bat_InitDrawable(struct BatActor *actor, u16 resource, u16 sequence)
{
    u32 tmp[2];
    void *res;
    if (actor->drawableKind == 0) {
        actor->drawable = Heap_Alloc(0x5C);
        Memory_Clear(actor->drawable, 0x5C);
        Bat_InitSprite(actor->drawable, resource, sequence, actor);
        actor->facing = 0;
    } else {
        u8 *widget;
        actor->drawable = Heap_Alloc(0x80);
        Memory_Clear(actor->drawable, 0x80);
        widget = actor->drawable;
        ZeroFill8(tmp);
        res = ScriptProc_Start(0xCB05, resource);
        *(struct BatResourceHeader *)widget = *(struct BatResourceHeader *)res;
        ResourceHeader_Relocate(widget, res);
        Widget_InitLinked(widget + 0x20, widget, 0, 0, 2, 2, 0x3C, tmp);
        actor->field2B7 = 0xFF;
    }
}

struct DisplaySequenceState {
    const u16 *commands;
    u8 flags, frameCount, frameWeight, duration;
    u16 index, unknownA, speed, elapsed;
};
struct BatSequenceDrawable {
    u32 flags;
    u8 unknown4[0xC];
    u16 frame;
    u8 unknown12[0x36];
    struct DisplaySequenceState sequence;
};

static inline void StepSequence(void *obj)
{
    struct BatSequenceDrawable *owner = obj;
    struct DisplaySequenceState *state;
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
        register u32 temp asm("r6");
        u8 savedDuration;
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

struct BatTerrainCell {
    u8 attributes, tile;
    u16 flags;
};
struct BatTerrainGrid {
    u32 unknown0;
    s16 width, height, originX, originZ;
    struct BatTerrainCell cells[1];
};
struct BatTerrainOverride {
    u16 flags, index;
    struct BatTerrainCell properties;
};
struct BatTerrainMap {
    u8 unknown0[4];
    struct BatTerrainGrid *cells;
    u8 unknown8[0x1C];
    u16 rows[256];
};
#define BAT_TERRAIN_MAP    (*(struct BatTerrainMap **)0x030052F4) /* gTerrainMap */
#define BAT_TERRAIN_WIDTH  (*(u32 *)0x030052F8)                   /* gTerrainWidth */
#define BAT_TERRAIN_HEIGHT (*(u32 *)0x030052FC)                   /* gTerrainHeight */
static inline u32 Bat_OffsetPackedCoordinate(u32 packed, s32 offset)
{
    u16 coordinate = packed + offset;
    return (packed & 0xFFFF0000) | coordinate;
}
static inline union BatPosition *Bat_SetCenter(union BatPosition *center, u32 first, u32 second)
{
    center->words[0] = first;
    center->words[1] = second;
    return center;
}
static inline u16 Bat_MapRowStart(struct BatTerrainMap *map, s32 row)
{
    return map->rows[row];
}
static inline u16 Bat_FindCell(s32 x, s32 z)
{
    if (x < 0 || z < 0 || (u32)x >= BAT_TERRAIN_WIDTH || (u32)z >= BAT_TERRAIN_HEIGHT)
        return 0;
    return Bat_MapRowStart(BAT_TERRAIN_MAP, z) + x;
}
static inline u16 Bat_CellAt(union BatPosition *position)
{
    return Bat_FindCell(position->position.x >> 8, position->position.z >> 8);
}
static inline struct BatTerrainCell *Bat_CellData(struct BatTerrainMap *map, u32 cell)
{
    return &map->cells->cells[cell];
}
static inline u8 Bat_CoordinateFraction(s16 coordinate)
{
    return coordinate;
}
static inline u32 Bat_CellKind(struct BatTerrainCell *cell)
{
    return cell->attributes >> 4;
}
static inline u32 Bat_CellBaseHeight(struct BatTerrainCell *cell)
{
    return (cell->attributes & 15) << 8;
}
static inline u32 Bat_CellHeight(u32 cell, union BatPosition *position)
{
    struct BatTerrainOverride *override = TerrainModifiers_FindCellOverride(cell, 1);
    struct BatTerrainCell *data;
    u32 kind;
    s32 height;
    u32 slope;
    if (override)
        data = &override->properties;
    else
        data = Bat_CellData(BAT_TERRAIN_MAP, cell);
    kind = Bat_CellKind(data);
    height = Bat_CellBaseHeight(data);
    if (kind == 1)
        goto alongZ;
    if (kind == 2)
        goto alongX;
    goto finished;
alongZ:
    slope = Bat_CoordinateFraction(position->position.z);
    goto subtract;
alongX:
    slope = Bat_CoordinateFraction(position->position.x);
subtract:
    height -= slope;
finished:
    return height;
}

static inline void Bat_SetRegion(struct BatActor *actor, u32 region)
{
    actor->region = region;
}
static inline u16 Bat_GetRegion(struct BatActor *actor)
{
    return actor->region;
}
static inline u32 Bat_GetCurrentRegion(void)
{
    return *(u32 *)(*(u8 **)0x02000710 + 0x5A0);
}

static inline u8 Bat_IsInCurrentRegion(struct BatActor *actor)
{
    if (Bat_GetCurrentRegion() == Bat_GetRegion(actor))
        return 1;
    return 0;
}

struct BatCollider {
    u8 unknown0[6];
    u16 flags;
};
static inline void Bat_ClearColliderFlags(struct BatCollider *collider, u16 mask)
{
    collider->flags &= ~mask;
}

static inline struct BatSavedState *Bat_GetSavedState(struct BatActor *actor)
{
    return &actor->saved;
}
static inline void Bat_RegisterReceiver(struct BatActor *actor)
{
    u32 initial = 0;
    asm("" : : "l"(&actor->field304), "r"(initial) : "r4", "r5", "r6");
    actor->field304 = initial;
    SceneActorRegistry_RegisterCategoryReceiver(actor);
}

s32 Bat_Init(struct BatEnemy *enemy)
{
    struct BatActor *actor = (void *)enemy;
    u32 flag;
    register u32 w0 asm("r2");
    register u32 w1 asm("r3");

    enemy->flightFlags = 0;
    SceneActorRegistry_SetObjectContext(actor, actor, 0, 0);
    Bat_SetCategory(actor, 0x12);
    SceneActorControl_SetDefaultProfile(actor);

    Bat_InitDrawable(actor, 0xDA6D, 0x5BB7);

    Bat_ReadActorParameters(actor);

    if (Script_SeekToKeyword(0x67)) {
        enemy->flapPeriod = Bat_ReadByteArgument(0);
        enemy->flapCount = Bat_ReadByteArgument(0);
    } else {
        enemy->flapPeriod = 0x3C;
        enemy->flapCount = 3;
    }

    if (Script_GetKeywordValue(0x45, 0) == 0)
        actor->facing = 0;
    else
        actor->facing = 0x40;

    if (Script_SeekToKeyword(0x70)) {
        actor->position.position.x = Bat_ReadSignedHalfArgument(0);
        actor->position.position.y = Bat_ReadSignedHalfArgument(0);
        actor->position.position.z = Bat_ReadSignedHalfArgument(0);
        w0 = actor->position.words[0];
        w1 = actor->position.words[1];
        if (actor->facing == 0)
            w0 = Bat_OffsetPackedCoordinate(w0, 0x80);
        else
            w1 = Bat_OffsetPackedCoordinate(w1, 0x80);
        Bat_SetCenter(&enemy->center, w0, w1);
        actor->field2F4 = Bat_CellAt(&enemy->center);
        {
            s32 height = Bat_CellHeight(actor->field2F4, &enemy->center);
            actor->field2BE = height;
            actor->field2EA = actor->position.position.y - height;
        }
        enemy->heightOffset = actor->field2EA;
        actor->position.position.y = actor->field2BE;
        enemy->groundHeight = actor->field2BE;
        enemy->savedGroundHeight = actor->field2BE;
    }

    Bat_InitPalette(actor, 0x2D2, 0x192, 0x2D4);

    SceneActorControl_InitContactColliders(actor);
    Bat_InitCallbacks(actor, Bat_OnUpdate, SceneActorControl_GetTravelProfile, 0,
                      SceneActorControl_UpdateFacingAnimation,
                      SceneActorControl_ConvergeSavedMotion,
                      SceneActorControl_CompleteScriptedResponse, SceneActorReaction_OnEnemyDefault,
                      SceneActorReaction_ResolveDamage);

    SceneActorBehavior_InitializeShadow(actor);
    SceneActorTerrain_ReadScriptParameters(actor);
    flag = 0;
    if (Bat_HasProperties(actor, 4)) {
        Bat_AddMotionFlags(actor, 0x2000);
        flag = 1;
    }

    if (flag != 1) {
        Bat_SelectState(actor, 0, 0, 0);
        Bat_ResetStateEntry(actor);
        Bat_BindControl(actor, Bat_GetEntryControl(actor));
        Bat_ResetMotion(actor);
    }

    if (Bat_HasProperties(actor, 2))
        Bat_SetRegion(actor, Bat_GetCurrentRegion());
    else
        Bat_SetRegion(actor, Region_FindContaining((u8 *)actor + 0x5C));

    if (Bat_HasProperties(actor, 0x40))
        Bat_ClearColliderFlags((struct BatCollider *)((u8 *)actor + 0x134), 0x100);

    if (Script_GetKeywordValue(0x53, 0) != 0 || !Bat_IsInCurrentRegion(actor))
        SceneActorPlacement_HideActor(actor, 0);

    SceneActorAnimation_SelectDirectionalEntry(actor, 0);
    if (actor->drawableKind == 0)
        StepSequence(actor->drawable);
    else
        Anim_Step(actor->drawable + 0x20, actor->drawable);

    Bat_RegisterReceiver(actor);
    SceneActorBehavior_InstallCallbackTables(actor);
    SceneActorControl_SetDefaultPreset(actor);
    SceneActorControl_SetApproachCallbacks(actor);
    SceneActorControl_SetStoredMotionCallbacks(actor);
    actor->field2E8 = 2;
    actor->drawable[7] = 1;
    if (Script_GetKeywordValue(0x54, 0) == 0) {
        SceneActorControl_RestartPositionCurve(actor);
    } else {
        enemy->flightFlags |= 2;
        ActorShadow_Disable((u8 *)actor + 0x320);
    }

    Bat_SaveInitialState(actor, Bat_GetSavedState(actor));

    if (!SceneActorRegistry_LinkActor(actor)) {
        return -1;
    } else {
        return 0;
    }
}
