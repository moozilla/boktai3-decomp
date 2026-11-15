// MATCHING_CONCESSION: register-pinning
#include "global.h"

// confidence=low: initializes the sword's main body and four segments.
#define READ_OPT() (Script_GetPc() ? Script_GetValue() : 0)
struct SwordSize {
    u32 x : 16, y : 16, z : 16;
};
struct SwordSequence {
    const u16 *commands;
    u8 flags, frameCount, frameWeight, duration;
    u16 index, unknownA, speed, elapsed;
};
struct SwordSprite {
    u32 flags;
    u8 unknown4[3];
    u8 attribute;
    u8 unknown8[4];
    void *resource;
    u16 frame;
    u8 unknown12[0xA];
    s16 position[3];
    u8 unknown22[0xA];
};
struct SwordGraphics {
    u8 unknown0[0xC];
    const u16 *palette;
    u8 unknown10[0xC];
};
struct SwordCollider {
    u8 unknown0[6];
    u16 flags;
    u8 unknown8[0x4C];
};
struct SwordTask {
    u8 unknown0[0x60];
    void *scene;
    u16 position[3];
    u16 unknown6A;
    u16 scale[3];
    u8 unknown72[0xC];
    s16 health, defense, unknown82, unknown84;
    u16 unknown86;
    s16 bodyProperty2, bodyProperty1;
    u8 unknown8C;
    u8 flags, unknown8E;
    u8 unknown8F[3];
    u8 active, unknown93;
    u8 unknown94[6];
    u16 unknown9A, unknown9C;
    u8 unknown9E, unknown9F;
    u8 unknownA0[8];
    struct SwordSprite segments[4];
    struct SwordGraphics segmentGraphics[4];
    struct SwordCollider segmentAttacks[4];
    struct SwordCollider segmentBodies[4];
    u8 unknown468[0x6F0];
    struct SwordSequence sequence;
    struct SwordSprite sprite;
    struct SwordGraphics graphics;
    u8 shadow[0x6C];
    struct SwordCollider attack;
    struct SwordCollider body;
    u8 unknownCC4[4];
    void *update;
    u8 unknownCCC[4];
    void *eventCallback;
    u8 unknownCD4[0x18];
    u32 timer;
    void *colorUpdate;
    u8 unknownCF4[4];
    u32 duration;
    u8 unknownCFC[8];
    s16 attackProperty0[2], attackProperty1[2], attackProperty2[2], attackProperty3[2];
    u8 unknownD14[0x1C];
    u16 palette[16];
    u8 unknownD50[2];
    u8 colorMode, colorPhase, colorTimer, animationRow;
    u16 paletteBank;
    u8 unknownD58[4];
    u16 initialHealth;
    u8 option;
    u8 unknownD5F[0x27];
    u16 variant;
    u8 registry[1];
};

extern void *gUnknown_02000580;

void AnimData_Load(void *, u32);
void Sprite_Init(void *, void *, u32);
void *ScriptProc_Start(u32, u32);
void Anim_SetSequence(void *, void *, u32, u32, u32);
void ScaledShadow_Initialize(void *, void *, u32, u32, u32, u32, u32, u32, u32, u32, u32);
s32 Script_SeekToKeyword(u32);
s32 Script_GetPc(void);
s32 Script_GetValue(void);
s32 Script_GetKeywordValue(u32, s32);
s32 Terrain_GetHeightAt(void *);
void Collider_Init(void *, u16, u32, u32, u32, void *, void *);
void Collider_SetAttackProperties(void *, s32, s32, s32, s32, s32);
void Collider_SetBodyProperties(void *, s32, s32, s32);
void Collider_SetCallback(void *, void *, void *);
void Collider_Refresh(void *);
void Ivy_InitPaletteBuffers(void *);
void Ivy_SetSegmentProperties(void *, void *, u32);
void ChildGroup_ReadScriptParameters(void *);
void TargetRegistry_RegisterSceneActor(void *, void *, void *);
void AnimData_SelectPaletteBank(void *, u32);
extern void Ivy_OnDestroy(void);
extern void ColorPulse_ApplyContact(void);
extern void ChildGroup_ProcessEvent(void);
extern void sub_080F20AC(void);
extern void sub_080F3B30(void);
extern void Ivy_InitColorTransition(void);

static inline s16 *Sword_PropertyAt(s16 *pair, u32 offset)
{
    return (s16 *)((u8 *)pair + offset);
}
static inline s32 Sword_ScaleDuration(s32 weight, s32 speed)
{
    return (speed * weight) >> 6;
}
// Playback is inlined at both sites; the register hints preserve their distinct scratch lifetimes.
static inline u32 Sword_StepMain(struct SwordSprite *sprite, struct SwordSequence *state)
{
    const volatile u16 *command;
    u32 duration;
    u32 flags;
    u32 ended;
    {
        u32 offset = state->index << 1;
        const volatile u16 *table = state->commands;
        command = (void *)((u32)table + offset);
    }
    sprite->frame = *command >> 6;
    {
        u32 first = state->flags & 1;
        u32 bit = 1;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 4;
        else
            sprite->flags &= ~4;
    }
    {
        u32 input = state->flags;
        register u32 bit asm("r3");
        register u32 first asm("r1");
        bit = 2;
        first = bit;
        first &= input;
        first = (u8)first;
        if (first != (((*command & 0x30) >> 4) & bit)) {
            register u32 value asm("r0") = sprite->flags | 8;
            register struct SwordSprite *output asm("r2") = sprite;
            asm("" : "+r"(output));
            output->flags = value;
        } else {
            register struct SwordSprite *output asm("r3") = sprite;
            output->flags &= ~8;
        }
    }
    {
        u32 elapsed = state->elapsed + 1;
        register u32 temporary asm("r1");
        register u32 mask asm("r4");
        register u32 limit asm("r3");
        state->elapsed = elapsed;
        temporary = 0xFFFF;
        asm("" : "+r"(temporary));
        mask = temporary;
        duration = state->duration;
        elapsed = (u16)elapsed;
        limit = duration;
        if (elapsed >= duration) {
            state->elapsed = 0;
            flags = state->flags;
            {
                u32 reverse;
                reverse = flags & 4;
                if (reverse) {
                    u32 index = state->index;
                    if (index == 0) {
                        u32 hold;
                        hold = 8;
                        hold &= flags;
                        if (hold)
                            state->elapsed = limit;
                        else {
                            index = state->frameCount;
                            goto decrement;
                        }
                        ended = 1;
                    } else {
                    decrement:
                        state->index = index - 1;
                        ended = 0;
                    }
                } else {
                    u32 index = state->index + 1;
                    state->index = index;
                    limit = state->frameCount;
                    if ((index & mask) >= limit) {
                        register u32 hold asm("r0");
                        hold = 8;
                        hold &= flags;
                        hold = (u8)hold;
                        asm("" : "+r"(hold));
                        if (hold) {
                            state->elapsed = duration;
                            hold = limit - 1;
                        }
                        state->index = hold;
                        ended = 1;
                    } else
                        ended = 0;
                }
            }
            command = state->commands + state->index;
            state->frameWeight = *command & 15;
            {
                s32 duration = Sword_ScaleDuration(state->frameWeight, state->speed);
                state->duration = duration;
                if (!(u8)duration)
                    state->duration = 1;
            }
        } else
            ended = 0;
    }
    return ended;
}

static inline u32 Sword_StepSegment(struct SwordSprite *sprite, struct SwordSequence *state)
{
    const volatile u16 *command;
    register u32 duration asm("r3");
    register u32 flags asm("r1");
    u32 ended;
    u32 one = 1;
    {
        u32 offset = state->index << 1;
        const volatile u16 *table = state->commands;
        command = (void *)((u32)table + offset);
    }
    sprite->frame = *command >> 6;
    {
        u32 input = state->flags;
        u32 first = 1;
        u32 bit = one;
        asm volatile("" : "+r"(first) : "r"(input));
        first &= input;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 4;
        else
            sprite->flags &= ~4;
    }
    {
        u32 input = state->flags;
        register u32 bit asm("r3");
        register u32 first asm("r1");
        bit = 2;
        first = bit;
        first &= input;
        asm("" : "+r"(first));
        first = (u8)first;
        if (first != (((*command & 0x30) >> 4) & bit))
            sprite->flags |= 8;
        else
            sprite->flags &= ~8;
    }
    {
        u32 elapsed = state->elapsed + 1;
        register u32 temporary asm("r2");
        u32 mask;
        register u32 limit asm("r2");
        state->elapsed = elapsed;
        temporary = 0xFFFF;
        asm("" : "+r"(temporary));
        mask = temporary;
        duration = state->duration;
        asm("" : "+r"(duration));
        elapsed = (u16)elapsed;
        limit = duration;
        asm("" : "+r"(limit));
        if (elapsed >= duration) {
            state->elapsed = 0;
            flags = state->flags;
            asm("" : "+r"(flags));
            {
                u32 reverse;
                reverse = flags & 4;
                asm("" : "+r"(reverse));
                if (reverse) {
                    u32 index = state->index;
                    if (index == 0) {
                        register u32 hold asm("r0");
                        hold = 8;
                        hold &= flags;
                        asm("" : "+r"(hold));
                        if (hold)
                            state->elapsed = limit;
                        else {
                            index = state->frameCount;
                            goto decrement;
                        }
                        ended = 1;
                    } else {
                    decrement:
                        state->index = index - 1;
                        ended = 0;
                    }
                } else {
                    u32 index = state->index + 1;
                    state->index = index;
                    limit = state->frameCount;
                    if ((index & mask) >= limit) {
                        register u32 hold asm("r0");
                        hold = 8;
                        hold &= flags;
                        asm("" : "+r"(hold));
                        hold = (u8)hold;
                        asm("" : "+r"(hold));
                        if (hold) {
                            state->elapsed = duration;
                            hold = limit - 1;
                        }
                        state->index = hold;
                        ended = 1;
                    } else
                        ended = 0;
                }
            }
            command = state->commands + state->index;
            state->frameWeight = *command & 15;
            {
                s32 duration = Sword_ScaleDuration(state->frameWeight, state->speed);
                state->duration = duration;
                if (!(u8)duration) {
                    u32 minimum = one;
                    register u32 output asm("r3") = minimum;
                    asm("" : "+r"(output) : "r"(minimum));
                    state->duration = output;
                }
            }
        } else
            ended = 0;
    }
    return ended;
}

void sub_080F67AC(struct SwordTask *p)
{
    register struct SwordSequence *anim asm("r5");
    struct SwordSprite *spriteMain;
    struct SwordGraphics *animMain;
    struct SwordSize hit;
    struct SwordSize box;
    s32 i;
    s32 sb;

    p->scene = gUnknown_02000580;
    animMain = &p->graphics;
    spriteMain = &p->sprite;
    p->position[0] = 0;
    p->position[1] = 0;
    p->position[2] = 0;
    p->scale[0] = 0;
    p->scale[1] = 1;
    p->scale[2] = 0;
    p->flags = 0;
    p->health = 0;
    p->unknown8E = 0;
    p->unknown9E = 0;
    p->unknown9F = 0;
    p->unknown9A = 0;
    p->unknown9C = 0;
    p->active = 1;
    p->unknown93 = 0;
    {
        u8 flags = 1;
        flags |= p->flags;
        p->flags = flags;
    }
    p->update = sub_080F3B30;
    p->colorUpdate = Ivy_InitColorTransition;

    p->timer = 0;
    p->duration = 0x14;
    AnimData_Load(animMain, 0x5291);
    Sprite_Init(spriteMain, animMain, 0);
    asm("" : : "r"(animMain));
    {
        void *script = ScriptProc_Start(0x922E, 0x3F72);
        anim = &p->sequence;
        Anim_SetSequence(anim, script, 0, p->animationRow, 0);
    }

    Sword_StepMain(spriteMain, anim);
    spriteMain->flags |= 2;

    AnimData_SelectPaletteBank(p->sprite.resource, p->paletteBank);

    {
        const u16 *src = animMain->palette;
        for (sb = 0; sb < 16; sb++)
            p->palette[sb] = src[sb];
        animMain->palette = p->palette;
    }
    p->colorMode = 5;
    p->colorPhase = 0;
    p->colorTimer = 0;

    ScaledShadow_Initialize(p->shadow, &p->sprite.position[0], 0x30, 0x30, 0x30, 0x30, 0, 0, 0, 0,
                            0);

    if (Script_SeekToKeyword(0x41)) {
        p->health = READ_OPT();
        p->defense = READ_OPT();
        p->unknown82 = READ_OPT();
        p->unknown84 = READ_OPT();
        p->bodyProperty1 = READ_OPT();
        p->bodyProperty2 = READ_OPT();
        p->initialHealth = p->health;
    }
    if (Script_SeekToKeyword(0x54)) {
        i = 0;
        for (sb = 1; sb >= 0; sb--) {
            *Sword_PropertyAt(p->attackProperty0, i) = READ_OPT();
            *Sword_PropertyAt(p->attackProperty1, i) = READ_OPT();
            *Sword_PropertyAt(p->attackProperty2, i) = READ_OPT();
            *Sword_PropertyAt(p->attackProperty3, i) = READ_OPT();
            i += 2;
        }
    }
    if (Script_SeekToKeyword(0x70)) {
        spriteMain->position[0] = Script_GetValue();
        spriteMain->position[1] = Script_GetValue();
        spriteMain->position[2] = Script_GetValue();
    } else {
        spriteMain->position[0] = 0;
        spriteMain->position[1] = 0;
        spriteMain->position[2] = 0;
    }
    p->option = Script_GetKeywordValue(0x4B, 2);
    p->variant = Script_GetKeywordValue(0x56, -1);
    spriteMain->position[1] = Terrain_GetHeightAt(spriteMain->position) + 0x15E;

    hit.x = 50;
    hit.y = 50;
    hit.z = 50;
    box.x = 0;
    box.y = 0;
    box.z = 0;

    Collider_Init(&p->attack, 0, 0x2001, 0, 0x10, &hit, &box);
    Collider_SetAttackProperties(&p->attack, p->attackProperty0[0], p->attackProperty1[0], 0,
                                 p->attackProperty2[0], p->attackProperty3[0]);
    Collider_SetCallback(&p->attack, Ivy_OnDestroy, p);
    Collider_Refresh(&p->attack);
    p->attack.flags &= 0xFFFB;

    ((s16 *)&hit)[0] = 0x40;
    ((s16 *)&hit)[1] = 0x40;
    ((s16 *)&hit)[2] = 0x40;
    Collider_Init(&p->body, 0, 0x5009, 0, 0x10, &hit, &box);
    Collider_SetBodyProperties(&p->body, p->defense, p->bodyProperty1, p->bodyProperty2);
    Collider_SetCallback(&p->body, ColorPulse_ApplyContact, p);
    Collider_Refresh(&p->body);
    p->eventCallback = sub_080F20AC;

    for (sb = 0; sb <= 3; sb++) {
        struct SwordSprite *sprite;
        struct SwordCollider *attack;
        struct SwordCollider *body;
        struct SwordSequence *anim2 = &p->sequence;
        struct SwordGraphics *animSeg = &p->segmentGraphics[sb];
        struct SwordSize *size;
        struct SwordSize *offset;
        u32 collisionMode;
        u32 sharedFlip = 4;
        asm("" : : "r"(sharedFlip));
        AnimData_Load(animSeg, 0x5291);
        Sprite_Init(&p->segments[sb], animSeg, 0);
        {
            u32 record = sb * sizeof(struct SwordSprite);
            record += (u32)p;
            sprite = (void *)(record + (u32) & ((struct SwordTask *)0)->segments);
        }
        Sword_StepSegment(sprite, anim2);
        collisionMode = 0x10;

        {
            u32 offset = sb * sizeof(struct SwordSprite);
            register struct SwordSprite *base asm("r5");
            base = p->segments;
            ((struct SwordSprite *)((u8 *)base + offset))->flags = 0x203;
            asm("" : : "r"(base));
        }
        p->segments[sb].attribute = 3;
        p->segments[sb].position[0] = 0;
        p->segments[sb].position[1] = 0;
        p->segments[sb].position[2] = 0;

        size = &hit;
        offset = &box;
        attack = &p->segmentAttacks[sb];
        Collider_Init(attack, 0, 0x2001, 0, collisionMode, size, offset);
        Collider_SetCallback(attack, 0, p);
        Collider_Refresh(attack);
        Collider_SetAttackProperties(attack, p->attackProperty0[1], p->attackProperty1[1], 0,
                                     p->attackProperty2[1], p->attackProperty3[1]);

        p->segmentAttacks[sb].flags |= 4;
        body = &p->segmentBodies[sb];
        Collider_Init(body, 0, 0x4009, 0, collisionMode, size, offset);
        Collider_SetBodyProperties(body, p->defense, p->bodyProperty1, p->bodyProperty2);
        Collider_SetCallback(body, 0, p);
        Collider_Refresh(body);
        p->segmentBodies[sb].flags |= 4;
    }

    Ivy_InitPaletteBuffers(p);
    Ivy_SetSegmentProperties(p, (u8 *)p + 0xB0C, 0x13C);
    ChildGroup_ReadScriptParameters(p);
    Script_GetKeywordValue(0x4E, 0);
    if (Script_GetKeywordValue(0x4D, 0) & 0x200)
        TargetRegistry_RegisterSceneActor(p->registry, &p->body, ChildGroup_ProcessEvent);
}
