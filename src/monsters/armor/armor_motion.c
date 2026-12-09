#include "monsters/armor/scene_combat_colliders.h"
#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/collision/contact_actor.h"
#include "engine/math/monster_particle_random.h"

struct ArmorActor {
    u8 pad0[0x94];
    u8 animationData[0x20];
    u8 animation[8];
    u32 renderFlags;
    u8 padC0[4];
    u16 animationSpeed;
    u8 padC6[0xA6C];
    u16 flags;
    u8 padB34[4];
    u8 variant;
};

static const u16 sArmorActorKeyframes[][2][36] = {
    {{0,    1,    2,    3,    4,    5,    6,    7,    8,    9,    0xA,  0xB,
      0xC,  0xD,  0xE,  0xF,  0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
      0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x118},
     {0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E,
      0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A,
      0x3B, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x118}},
    {{0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
      0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x52, 0x53,
      0x54, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x119},
     {0x5F, 0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x68, 0x69, 0x6A,
      0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76,
      0x77, 0x55, 0x56, 0x57, 0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x119}},
    {{0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F, 0x80, 0x81, 0x82, 0x83,
      0x84, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8D, 0x8E, 0x8F,
      0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x11A},
     {0x9B, 0x9C, 0x9D, 0x9E, 0x9F, 0xA0, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0xA6,
      0xA7, 0xA8, 0xA9, 0xAA, 0xAB, 0xAC, 0xAD, 0xAE, 0xAF, 0xB0, 0xB1, 0xB2,
      0xB3, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97, 0x98, 0x99, 0x9A, 0x11A}},
    {{0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
      0xC0, 0xC1, 0xC2, 0xC3, 0xC4, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB,
      0xCC, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0x11B},
     {0xD7, 0xD8, 0xD9, 0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2,
      0xE3, 0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE,
      0xEF, 0xCD, 0xCE, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3, 0xD4, 0xD5, 0xD6, 0x11B}}};

static const u8 sArmorActorKindKeyframeVariant[] = {1, 1, 0, 3, 2, 3, 0, 3, 2, 3,
                                                    1, 0, 0, 3, 2, 3, 2, 3, 0, 3};

void ActorController_SetAnimation(struct ArmorActor *s, const struct ArmorAnimationRequest *request,
                                  u32 flags)
{
    u32 index = request->index;
    u32 side;
    s16 variant;
    s32 kind;
    s8 mode;
    if (s->flags & 1)
        side = 0;
    else
        side = 1;
    kind = s->variant;
    if (s->flags & 0x200)
        kind += 4;
    variant = sArmorActorKindKeyframeVariant[kind];
    switch (request->mode) {
        case 0:
        default:
            mode = 2;
            break;
        case 1:
            mode = 1;
            break;
        case 2:
            mode = 0;
            break;
    }
    if (request->flag)
        s->renderFlags |= 4;
    else
        s->renderFlags &= ~4;
    Anim_SetKeyframes(s->animation, s->animationData, sArmorActorKeyframes[variant][side][index],
                      mode, (u16)flags);
    s->animationSpeed = 0x40;
    s->flags &= ~0x20;
}

struct ArmorControlState {
    u32 unknown0, flags;
};

struct ArmorWalkController {
    u8 pad000[0x48];
    u8 axisX; // 0x48, 0x80-centered
    u8 pad049[0x4C - 0x49];
    u8 axisZ; // 0x4C, 0x80-centered
    u8 pad04D[0x50 - 0x4D];
    s16 motionX; // 0x50
    s16 motionY; // 0x52
    s16 motionZ; // 0x54
    u8 pad056[0xC0 - 0x56];
    u16 stepSoundLock; // 0xC0, nonzero suppresses the surface sound
    u8 pad0C2[0xC4 - 0xC2];
    u16 animationDuration; // 0xC4, turnDuration in Armor_UpdatePositiveTurn
    u8 pad0C6[0xC8 - 0xC6];
    u16 surfaceType; // 0xC8, 1 and 5 quarter the speed, 2 and 5 play a sound
    u8 pad0CA[0xB32 - 0xCA];
    u16 flagsB32; // 0xB32
    u8 padB34[5];
    u8 facing; // 0xB39
    u8 padB3A;
    u8 moveAngle; // 0xB3B
    u8 padB3C[4];
    u8 walkState;    // 0xB40
    u8 walkComplete; // 0xB41
    u8 ticks;        // 0xB42
};

void Armor_SetAnimationFromStart(void *actor, const struct ArmorAnimationRequest *request)
{
    ActorController_SetAnimation(actor, request, 0);
}

struct ArmorEffectActor {
    u8 pad0[0x48];
    u8 position[12];
};

static const struct ContactPosition sArmorScatterEffectOffset = {0};

void Armor_SpawnScatterEffect(struct ArmorEffectActor *s)
{
    u32 lifetime;
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    lifetime = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    lifetime &= 0x3f;
    lifetime += 0x14;
    SpriteEffectController_Create(s->position, &sArmorScatterEffectOffset, 0x1c1a, 0xd1b8, 3, 0,
                                  0x31, 0, 1, 0, 0, lifetime, 4, 1, 0x200004, 30, 8, 8);
}

struct SceneEffectActor {
    u8 unknown0[0x48];
    struct ContactPosition position;
};

struct SpriteEffectController;

static const struct ContactPosition sSceneActorSpriteEffectOffset = {0};

void SceneActor_SpawnSpriteEffect(struct SceneEffectActor *p)
{
    SpriteEffectController_Create(&p->position, &sSceneActorSpriteEffectOffset, 0x1c1a, 0xd1b8,
                                  0x12, 0, 0x11, 0, 1, 0, 0, 0, 4, 1, 0x400008, 30, 8, 8);
}

/* Observed component offsets; collision interpretations are tentative. */

static const struct ArmorAnimationRequest sArmorFacingAnimations[] = {
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}};

void Armor_SetAnimationFromStart(void *, const struct ArmorAnimationRequest *);

void Armor_EnterFacingAnimation(struct SceneCombatActor *p)
{
    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &sArmorFacingAnimations[((p->heading + 0x60) >> 6) & 3]);
        p->actionPhase = 0xff;
        p->actionReady = 1;
        SceneCombatActor_SelectFirstCollider(p);
        p->flags &= ~0x20;
    }
}

#define gSineTable gSineTable

// Tentative Armor family: on the first frame start the walk animation for the

// current facing quadrant, then every frame drive the motion vector from the

// facing angle and the given speed. Field names past 0x50 are provisional.

struct ArmorSpriteState {
    u16 unknown0, unknown2, unknown4, flags;
};

static const struct ArmorAnimationRequest sArmorWalkAnimations[] = {
    {2, 0, 1}, {3, 0, 1}, {3, 1, 1}, {2, 1, 1}};

void Sound_PlaySongChecked(u32);

static inline s32 RoundMotion(s32 x)
{
    if (x >= 0)
        return x >> 12;
    return -((-x) >> 12);
}

static inline void SetMotion(struct ActorControllerVelocity *v, s32 angle, s32 speed)
{
    v->x = RoundMotion(gSineTable[(angle + 64) & 255] * speed);
    v->y = 0;
    v->z = RoundMotion(gSineTable[angle] * speed);
}

void Armor_UpdateWalk(struct SceneCombatActor *p, s32 speed, s32 duration)
{
    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &sArmorWalkAnimations[((p->heading + 0x60) >> 6) & 3]);
        p->actionPhase++;
        p->actionReady = 1;
        p->animationDuration = duration;
        SceneCombatActor_SelectFirstCollider(p);
        p->flags &= ~0x20;
    }
    SetMotion(&p->velocity, p->heading, speed);
    if (p->velocity.x == 0) {
        if ((0x80 - (u8)p->navigation.referencePosition.x) > 0x10)
            p->velocity.x = 3;
        else if ((0x80 - (u8)p->navigation.referencePosition.x) < -0x10)
            p->velocity.x = -3;
    } else if (p->velocity.z == 0) {
        if ((0x80 - (u8)p->navigation.referencePosition.z) > 0x10)
            p->velocity.z = 3;
        else if ((0x80 - (u8)p->navigation.referencePosition.z) < -0x10)
            p->velocity.z = -3;
    }
    if ((p->animationEvent & 3) == 1) {
        p->velocity.x >>= 2;
        p->velocity.z >>= 2;
    }
    switch (p->animationEvent) {
        case 2:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC2);
            break;
        case 5:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC3);
            break;
    }
}

void Armor_UpdateWalkNormal(u32 a)
{
    Armor_UpdateWalk(a, 0xA, 0x40);
}

void Camera_RequestShake(s32);

void Armor_UpdateWalkHeavy(u32 p)
{
    Armor_UpdateWalk((void *)p, 7, 0x5b);
    Camera_RequestShake(3);
}

void Armor_UpdateWalkFast(u32 a)
{
    Armor_UpdateWalk(a, 0xF, 0x2A);
}

void Armor_UpdateWalkFaster(u32 a)
{
    Armor_UpdateWalk(a, 0x12, 0x23);
}

void Armor_UpdateWalkNormalWithScatterEffect(struct ArmorWalkController *p)
{
    Armor_UpdateWalk((void *)p, 10, 0x40);
    if ((p->ticks & 0x1f) == 0)
        Armor_SpawnScatterEffect(p);
}

void Armor_UpdateWalkFastWithTrailEffect(struct ArmorWalkController *p)
{
    Armor_UpdateWalk((void *)p, 15, 0x2A);
    if ((p->ticks & 0xF) == 0)
        SceneActor_SpawnSpriteEffect(p);
}

/* tentative: directional run motion along facing with edge nudge */

/* tentative: picks a directional animation and moves along the facing with a nudge near the cell edge */

static const struct ArmorAnimationRequest sArmorRunAnimations[] = {
    {2, 0, 1}, {3, 0, 1}, {3, 1, 1}, {2, 1, 1}};

void Armor_UpdateRunMotion(struct SceneCombatActor *p, s32 speed, u32 duration)
{
    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &sArmorRunAnimations[((p->heading + 0x60) >> 6) & 3]);
        p->actionPhase++;
        p->actionReady = 1;
        p->animationDuration = duration;
        SceneCombatActor_SelectFirstCollider(p);
        p->flags |= 0x20;
    }
    SetMotion(&p->velocity, p->heading, speed);
    if (p->velocity.x == 0) {
        if ((0x80 - (u8)p->navigation.referencePosition.x) > 16)
            p->velocity.x = 3;
        else if ((0x80 - (u8)p->navigation.referencePosition.x) < -16)
            p->velocity.x = -3;
    } else if (p->velocity.z == 0) {
        if ((0x80 - (u8)p->navigation.referencePosition.z) > 16)
            p->velocity.z = 3;
        else if ((0x80 - (u8)p->navigation.referencePosition.z) < -16)
            p->velocity.z = -3;
    }
    switch (p->animationEvent) {
        case 2:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC2);
            break;
        case 5:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC3);
            break;
    }
}

void Armor_UpdateRun(struct ArmorWalkController *p)
{
    Armor_UpdateRunMotion((void *)p, 0x14, 0x20);
}

void Armor_UpdateRunWithScatterEffect(struct ArmorWalkController *p)
{
    Armor_UpdateRunMotion((void *)p, 20, 0x20);
    if ((p->ticks & 0x7) == 0)
        Armor_SpawnScatterEffect(p);
}

void Armor_UpdateRunWithTrailEffect(struct ArmorWalkController *p)
{
    Armor_UpdateRunMotion((void *)p, 20, 0x20);
    if ((p->ticks & 0x7) == 0)
        SceneActor_SpawnSpriteEffect(p);
}

/* tentative: strafe motion along 0xB3B with backward animation mode */

/* tentative: picks a directional animation and moves along the facing with a nudge near the cell edge */

static const struct ArmorAnimationRequest sArmorStrafeAnimations[] = {
    {2, 0, 1}, {3, 0, 1}, {3, 1, 1}, {2, 1, 1}};

void Armor_UpdateStrafeMotion(struct SceneCombatActor *p, s32 speed, u32 duration)
{
    if (p->actionPhase == 0) {
        u32 direction = ((p->heading + 0x60) >> 6) & 3;
        s32 turn = p->motionHeading - p->heading;
        struct ArmorActor *animationActor = (void *)p;
        u32 mode = 0;
        if ((turn & 0xFF) > 0x40 && (turn & 0xFF) < 0xC0)
            mode = 2;
        ActorController_SetAnimation(animationActor, &sArmorStrafeAnimations[direction], mode);
        p->actionPhase++;
        p->actionReady = 1;
        p->animationDuration = duration;
        SceneCombatActor_SelectFirstCollider(p);
        p->flags |= 0x20;
    }
    SetMotion(&p->velocity, p->motionHeading, speed);
    if ((p->animationEvent & 3) == 1) {
        p->velocity.x >>= 2;
        p->velocity.z >>= 2;
    }
    switch (p->animationEvent) {
        case 2:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC2);
            break;
        case 5:
            if (p->animationFrame == 0)
                Sound_PlaySongChecked(0xC3);
            break;
    }
}

void Armor_UpdateStrafeNormal(struct ArmorWalkController *p)
{
    Armor_UpdateStrafeMotion((void *)p, 0x7, 0x40);
}

void Armor_UpdateStrafeFast(struct ArmorWalkController *p)
{
    Armor_UpdateStrafeMotion((void *)p, 0xA, 0x2A);
}

void Armor_UpdateStrafeFaster(struct ArmorWalkController *p)
{
    Armor_UpdateStrafeMotion((void *)p, 0xD, 0x23);
}

void Armor_UpdateStrafeNormalWithScatterEffect(struct ArmorWalkController *p)
{
    Armor_UpdateStrafeMotion((void *)p, 7, 0x40);
    if ((p->ticks & 0x1f) == 0)
        Armor_SpawnScatterEffect(p);
}

// Tentative Armor family: turn by positive quarter turns until facing matches target.

// Explicit subobject views retain the original base-plus-field addressing.

struct ArmorTurnController {
    u8 pad000[0xC4];
    u16 turnDuration;
    u8 pad0C6[0x180 - 0xC6];
    struct ArmorControlState control;
    u8 pad188[8];
    struct ArmorSpriteState sprite190;
    u8 pad198[0x1E4 - 0x198];
    struct ArmorSpriteState sprite1E4;
    u8 pad1EC[0x238 - 0x1EC];
    struct ArmorSpriteState sprite238;
    u8 pad240[0x28C - 0x240];
    struct ArmorSpriteState sprite28C;
    u8 pad294[0xB32 - 0x294];
    u16 flagsB32;
    u8 padB34[5];
    u8 facing;
    u8 targetFacing;
    u8 padB3B[5];
    u8 turnState;
    u8 turnComplete;
    u8 padB42;
    u8 animationComplete;
};

static const struct ArmorAnimationRequest sArmorPositiveTurnAnimations[] = {{4}, {5}, {6}, {7}};

void Armor_UpdatePositiveTurn(struct ArmorTurnController *p, s32 duration)
{
    u8 state = p->turnState;
    switch (state) {
        case 0:
            if (p->facing == p->targetFacing) {
                p->turnState = 0xFF;
                p->turnComplete = 1;
                break;
            }
            Armor_SetAnimationFromStart(
                p, &sArmorPositiveTurnAnimations[((p->facing + 0x60) >> 6) & 3]);
            p->turnState++;
            p->turnComplete = state;
            p->turnDuration = duration;
            SceneCombatActor_SelectFirstCollider((struct SceneCombatActor *)p);
            p->flagsB32 &= ~0x20;
            break;
        case 1:
            if (p->animationComplete != 0) {
                p->facing += 0x40;
                if (p->facing != p->targetFacing) {
                    p->turnState = 0;
                } else {
                    p->turnState = 0xFF;
                    p->turnComplete = state;
                }
            }
            break;
    }
}

// Tentative Armor family: turn by negative quarter turns until facing matches target.

// Explicit subobject views retain the original base-plus-field addressing.

static const struct ArmorAnimationRequest sArmorNegativeTurnAnimations[] = {
    {8}, {6, 1}, {9}, {4, 1}};

void Armor_UpdateNegativeTurn(struct ArmorTurnController *p, s32 duration)
{
    u8 state = p->turnState;
    switch (state) {
        case 0:
            if (p->facing == p->targetFacing) {
                p->turnState = 0xFF;
                p->turnComplete = 1;
                break;
            }
            Armor_SetAnimationFromStart(
                p, &sArmorNegativeTurnAnimations[((p->facing + 0x60) >> 6) & 3]);
            p->turnState++;
            p->turnComplete = state;
            p->turnDuration = duration;
            SceneCombatActor_SelectFirstCollider((struct SceneCombatActor *)p);
            p->flagsB32 &= ~0x20;
            break;
        case 1:
            if (p->animationComplete != 0) {
                p->facing -= 0x40;
                if (p->facing != p->targetFacing) {
                    p->turnState = 0;
                } else {
                    p->turnState = 0xFF;
                    p->turnComplete = state;
                }
            }
            break;
    }
}

void Armor_UpdatePositiveTurnNormal(u8 *p)
{
    Armor_UpdatePositiveTurn(p, 64);
}

void Armor_UpdateNegativeTurnNormal(u8 *p)
{
    Armor_UpdateNegativeTurn(p, 64);
}

void Armor_UpdatePositiveTurnFast(s32 a)
{
    Armor_UpdatePositiveTurn(a, 0x2a);
}

void Armor_UpdateNegativeTurnFast(s32 a)
{
    Armor_UpdateNegativeTurn(a, 0x2a);
}

void Armor_UpdatePositiveTurnFaster(s32 a)
{
    Armor_UpdatePositiveTurn(a, 0x23);
}

void Armor_UpdateNegativeTurnFaster(s32 a)
{
    Armor_UpdateNegativeTurn(a, 0x23);
}

void Armor_UpdatePositiveTurnSlow(s32 a)
{
    Armor_UpdatePositiveTurn(a, 0x5b);
}
