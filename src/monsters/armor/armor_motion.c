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

static const u8 sArmorActorKindKeyframeVariant[] = {1, 1, 0, 3, 2, 3, 0, 3, 2, 3,
                                                    1, 0, 0, 3, 2, 3, 2, 3, 0, 3};

extern const u16 gArmorActorKeyframes[][2][36];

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
    Anim_SetKeyframes(s->animation, s->animationData, gArmorActorKeyframes[variant][side][index],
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

extern const struct ContactPosition gArmorScatterEffectOffset;

void Armor_SpawnScatterEffect(struct ArmorEffectActor *s)
{
    u32 lifetime;
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    lifetime = ((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];
    lifetime &= 0x3f;
    lifetime += 0x14;
    SpriteEffectController_Create(s->position, &gArmorScatterEffectOffset, 0x1c1a, 0xd1b8, 3, 0,
                                  0x31, 0, 1, 0, 0, lifetime, 4, 1, 0x200004, 30, 8, 8);
}

struct SceneEffectActor {
    u8 unknown0[0x48];
    struct ContactPosition position;
};

struct SpriteEffectController;

extern const struct ContactPosition gSceneActorSpriteEffectOffset;

void SceneActor_SpawnSpriteEffect(struct SceneEffectActor *p)
{
    SpriteEffectController_Create(&p->position, &gSceneActorSpriteEffectOffset, 0x1c1a, 0xd1b8,
                                  0x12, 0, 0x11, 0, 1, 0, 0, 0, 4, 1, 0x400008, 30, 8, 8);
}

/* Observed component offsets; collision interpretations are tentative. */

extern const struct ArmorAnimationRequest gArmorFacingAnimations[];

void Armor_SetAnimationFromStart(void *, const struct ArmorAnimationRequest *);

void Armor_EnterFacingAnimation(struct SceneCombatActor *p)
{
    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &gArmorFacingAnimations[((p->heading + 0x60) >> 6) & 3]);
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

extern const struct ArmorAnimationRequest gArmorWalkAnimations[];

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
        Armor_SetAnimationFromStart(p, &gArmorWalkAnimations[((p->heading + 0x60) >> 6) & 3]);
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

extern const struct ArmorAnimationRequest gArmorRunAnimations[];

void Armor_UpdateRunMotion(struct SceneCombatActor *p, s32 speed, u32 duration)
{
    if (p->actionPhase == 0) {
        Armor_SetAnimationFromStart(p, &gArmorRunAnimations[((p->heading + 0x60) >> 6) & 3]);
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

extern const struct ArmorAnimationRequest gArmorStrafeAnimations[];

void Armor_UpdateStrafeMotion(struct SceneCombatActor *p, s32 speed, u32 duration)
{
    if (p->actionPhase == 0) {
        u32 direction = ((p->heading + 0x60) >> 6) & 3;
        s32 turn = p->motionHeading - p->heading;
        struct ArmorActor *animationActor = (void *)p;
        u32 mode = 0;
        if ((turn & 0xFF) > 0x40 && (turn & 0xFF) < 0xC0)
            mode = 2;
        ActorController_SetAnimation(animationActor, &gArmorStrafeAnimations[direction], mode);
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

extern const struct ArmorAnimationRequest gArmorPositiveTurnAnimations[];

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
                p, &gArmorPositiveTurnAnimations[((p->facing + 0x60) >> 6) & 3]);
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

extern const struct ArmorAnimationRequest gArmorNegativeTurnAnimations[];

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
                p, &gArmorNegativeTurnAnimations[((p->facing + 0x60) >> 6) & 3]);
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
