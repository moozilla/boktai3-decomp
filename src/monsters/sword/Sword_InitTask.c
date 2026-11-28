#include "monsters/sword/sword_task.h"
#include "player/player.h"
#include "engine/video/display_sequence_inline.h"
#include "engine/video/display_sequence_step.h"

void ScaledShadow_Initialize(void *, void *, s32, s32, s32, s32, s32, s32, s32, s32, s32);
s32 Terrain_GetHeightAt(void *);
void Ivy_InitPaletteBuffers(void *);
void Ivy_SetSegmentProperties(void *, void *, u32);
void ChildGroup_ReadScriptParameters(void *);
void TargetRegistry_RegisterSceneActor(void *, void *, void *);
void Ivy_OnDestroy(void);
void ColorPulse_ApplyContact(void);
void ChildGroup_ProcessEvent(void);
void Armor_UpdateOrbitingColliders(void);
void ChildGroup_WaitForTrailingMembers(void);
void Ivy_InitColorTransition(void);

union SwordVector {
    struct ContactPackedVector packed;
    struct ContactPosition position;
};

static inline s32 Sword_ReadArgument(void)
{
    return Script_GetPc() ? Script_GetValue() : 0;
}

static inline void Sword_SetFrame(struct ContactSwarmSprite *sprite, u16 frame)
{
    sprite->frame = frame;
}
static inline void Sword_SetFrameIndex(struct DisplaySequenceState *state, u16 index)
{
    state->index = index;
}
static inline u16 Sword_ReadCommand(const u16 *command)
{
    return *command;
}
static inline u8 Sword_GetFrameCount(struct DisplaySequenceState *state)
{
    return state->frameCount;
}
/* The four child sprites advance one shared playback state during setup. */
static inline u32 Sword_StepSequence(struct ContactSwarmSprite *owner,
                                     struct DisplaySequenceState *state)
{
    const u16 *command;
    u32 ended;
    {
        u32 offset = DisplaySequence_GetIndex(state) << 1;
        const u16 *table;
        table = state->commands;
        command = (const u16 *)((u32)table + offset);
    }
    Sword_SetFrame(owner, Sword_ReadCommand(command) >> 6);
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 1;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 4;
        else
            owner->flags &= ~4;
    }
    {
        union DisplaySequenceControl control;
        u32 bit, first;
        control.raw = state->flags;
        bit = 2;
        first = (u8)(control.raw & bit);
        if (first != (((*command & 0x30) >> 4) & bit))
            owner->flags |= 8;
        else
            owner->flags &= ~8;
    }
    if (++state->elapsed >= state->duration) {
        state->elapsed = 0;
        if (state->flags & 4) {
            if (state->index == 0) {
                if (state->flags & 8)
                    state->elapsed = state->duration;
                else
                    Sword_SetFrameIndex(state, Sword_GetFrameCount(state) - 1);
                ended = 1;
            } else {
                Sword_SetFrameIndex(state, state->index - 1);
                ended = 0;
            }
        } else {
            if (++state->index >= Sword_GetFrameCount(state)) {
                if (state->flags & 8) {
                    state->elapsed = state->duration;
                    Sword_SetFrameIndex(state, Sword_GetFrameCount(state) - 1);
                } else {
                    Sword_SetFrameIndex(state, 0);
                }
                ended = 1;
            } else {
                ended = 0;
            }
        }
        command = state->commands + state->index;
        state->frameWeight = DisplaySequence_MaskCommand(Sword_ReadCommand(command), 15);
        state->duration = (state->frameWeight * (s32)state->speed) >> 6;
        if (state->duration == 0)
            state->duration = 1;
    } else {
        ended = 0;
    }
    return ended;
}

static inline void Sword_SetByteFlags(u8 *field, u8 bits)
{
    bits |= *field;
    *field = bits;
}

static inline void Sword_InitSegmentCollider(struct ContactCollider *collider, u32 flags,
                                             const union SwordVector *halfSize,
                                             const union SwordVector *offset,
                                             const u32 *contactFlags)
{
    Collider_Init(collider, 0, flags, 0, *contactFlags, halfSize, offset);
}
static inline void Sword_ReadArgumentField(s16 *array, s32 index)
{
    s16 *field = (s16 *)((u8 *)array + index);
    *field = Sword_ReadArgument();
}
/* Initialize the main actor and its four child sprites from the script. */
void Sword_InitTask(struct SwordTask *sword)
{
    struct DisplaySequenceState *sequence;
    struct DisplaySequenceSprite *mainSprite;
    struct ContactSwarmGraphics *graphics;
    union SwordVector halfSize;
    union SwordVector offset;
    s32 i;
    s32 argumentOffset;

    sword->target = gPlayers[0];
    graphics = &sword->graphics;
    mainSprite = &sword->sprite;
    sword->field64 = 0;
    sword->field66 = 0;
    sword->field68 = 0;
    sword->field6C = 0;
    sword->field6E = 1;
    sword->field70 = 0;
    sword->flags8D = 0;
    sword->health = 0;
    sword->field8E = 0;
    sword->field9E = 0;
    sword->field9F = 0;
    sword->field9A = 0;
    sword->field9C = 0;
    sword->field92 = 1;
    sword->field93 = 0;
    Sword_SetByteFlags(&sword->flags8D, 1);
    sword->update = ChildGroup_WaitForTrailingMembers;
    sword->colorUpdate = Ivy_InitColorTransition;
    sword->fieldCEC = 0;
    sword->duration = 0x14;

    AnimData_Load(graphics, 0x5291);
    Sprite_Init(mainSprite, graphics, 0);
    {
        void *script = ScriptProc_Start(0x922E, 0x3F72);
        sequence = &sword->sequence;
        Anim_SetSequence(sequence, script, 0, sword->variant, 0);
    }

    DisplaySequence_StepSprite(mainSprite, sequence);
    mainSprite->flags |= 2;

    AnimData_SelectPaletteBank((void *)sword->sprite.resource, sword->paletteBank);

    {
        for (i = 0; i < 16; i++) {
            *(sword->palette + i) = ((const u16 *)graphics->paletteData)[i];
        }
        graphics->paletteData = sword->palette;
    }
    sword->fieldD52 = 5;
    sword->fieldD53 = 0;
    sword->fieldD54 = 0;

    ScaledShadow_Initialize(sword->shadow, &sword->sprite.position, 0x30, 0x30, 0x30, 0x30, 0, 0, 0,
                            0, 0);

    if (Script_SeekToKeyword(0x41)) {
        sword->health = Sword_ReadArgument();
        sword->body80 = Sword_ReadArgument();
        sword->field82 = Sword_ReadArgument();
        sword->field84 = Sword_ReadArgument();
        sword->body8A = Sword_ReadArgument();
        sword->body88 = Sword_ReadArgument();
        sword->initialHealth = sword->health;
    }
    if (Script_SeekToKeyword(0x54)) {
        for (argumentOffset = 0, i = 1; i >= 0; argumentOffset += sizeof(s16), i--) {
            Sword_ReadArgumentField(sword->attackD04, argumentOffset);
            Sword_ReadArgumentField(sword->attackD08, argumentOffset);
            Sword_ReadArgumentField(sword->attackD0C, argumentOffset);
            Sword_ReadArgumentField(sword->attackD10, argumentOffset);
        }
    }
    if (Script_SeekToKeyword(0x70)) {
        mainSprite->position.x = Script_GetValue();
        mainSprite->position.y = Script_GetValue();
        mainSprite->position.z = Script_GetValue();
    } else {
        mainSprite->position.x = 0;
        mainSprite->position.y = 0;
        mainSprite->position.z = 0;
    }
    sword->parameter = Script_GetKeywordValue(0x4B, 2);
    sword->fieldD86 = Script_GetKeywordValue(0x56, -1);
    mainSprite->position.y = Terrain_GetHeightAt(&mainSprite->position) + 0x15E;

    halfSize.packed.x = 50;
    halfSize.packed.y = 50;
    halfSize.packed.z = 50;
    offset.packed.x = 0;
    offset.packed.y = 0;
    offset.packed.z = 0;

    Collider_Init(&sword->attack, 0, 0x2001, 0, 0x10, &halfSize, &offset);
    Collider_SetAttackProperties(&sword->attack, sword->attackD04[0], sword->attackD08[0], 0,
                                 sword->attackD0C[0], sword->attackD10[0]);
    Collider_SetCallback(&sword->attack, Ivy_OnDestroy, sword);
    Collider_Refresh(&sword->attack);
    sword->attack.flags &= ~4;

    halfSize.position.x = 0x40;
    halfSize.position.y = 0x40;
    halfSize.position.z = 0x40;
    Collider_Init(&sword->body, 0, 0x5009, 0, 0x10, &halfSize, &offset);
    Collider_SetBodyProperties(&sword->body, sword->body80, sword->body8A, sword->body88);
    Collider_SetCallback(&sword->body, ColorPulse_ApplyContact, sword);
    Collider_Refresh(&sword->body);
    sword->onContact = Armor_UpdateOrbitingColliders;

    {
        u32 childContactFlags = 0x10;
        for (i = 0; i <= 3; i++) {
            struct ContactSwarmSprite *sprite;
            u32 spriteOffset;
            struct ContactCollider *attack;
            struct ContactCollider *body;
            struct DisplaySequenceState *shared = &sword->sequence;
            struct ContactSwarmGraphics *segmentGraphics = &sword->segmentGraphics[i];
            AnimData_Load(segmentGraphics, 0x5291);
            spriteOffset = i * sizeof(struct ContactSwarmSprite);
            Sprite_Init(&sword->segments[i], segmentGraphics, 0);
            sprite = (struct ContactSwarmSprite *)(spriteOffset + (u32)sword);
            sprite = (struct ContactSwarmSprite *)((u8 *)sprite + 0xA8);
            Sword_StepSequence(sprite, shared);

            sword->segments[i].flags = 0x203;
            sword->segments[i].priority = 3;
            sword->segments[i].position.x = 0;
            sword->segments[i].position.y = 0;
            sword->segments[i].position.z = 0;

            attack = &sword->segmentAttacks[i];
            Sword_InitSegmentCollider(attack, 0x2001, &halfSize, &offset, &childContactFlags);
            Collider_SetCallback(attack, 0, sword);
            Collider_Refresh(attack);
            Collider_SetAttackProperties(attack, sword->attackD04[1], sword->attackD08[1], 0,
                                         sword->attackD0C[1], sword->attackD10[1]);

            sword->segmentAttacks[i].flags |= 4;
            body = &sword->segmentBodies[i];
            Sword_InitSegmentCollider(body, 0x4009, &halfSize, &offset, &childContactFlags);
            Collider_SetBodyProperties(body, sword->body80, sword->body8A, sword->body88);
            Collider_SetCallback(body, 0, sword);
            Collider_Refresh(body);
            sword->segmentBodies[i].flags |= 4;
        }
    }

    Ivy_InitPaletteBuffers(sword);
    Ivy_SetSegmentProperties(sword, sword->unknownB0C, 0x13C);
    ChildGroup_ReadScriptParameters(sword);
    Script_GetKeywordValue(0x4E, 0);
    if (Script_GetKeywordValue(0x4D, 0) & 0x200)
        TargetRegistry_RegisterSceneActor(sword->status.registry, &sword->body,
                                          ChildGroup_ProcessEvent);
}
