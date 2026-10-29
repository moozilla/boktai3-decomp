#include "global.h"

// confidence=low: updates movement and step cues while constraining the tether target.
struct TetherPosition {
    s16 x, y, z, pad;
};
struct TetherMovementPlayer {
    u8 unknown0[0x20];
    u32 statusFlags;
    u8 unknown24[0xC];
    struct TetherPosition position;
    s16 velocityX;
    u8 unknown3A[0x2];
    s16 velocityZ;
    u8 unknown3E[0x5A];
    u16 actionCueCounter;
    u8 unknown9A[0x6];
    u16 actionCueFlags;
    u8 unknownA2[0x1ED];
    u8 velocityScaleAxis;
    u8 unknown290[0x2];
    u16 normalAction; /* action selector, tentative */
    u8 unknown294[0xB8];
    s16 directionHistory[2];
    u8 unknown350[0x54];
    u8 facing;
    u8 unknown3A5[0x73];
    u8 actionMode;
    u8 unknown419[0x2F];
    u32 actionFlags;
    u8 unknown44C[0x28];
    u16 tetherStatusFlags;
    u8 unknown476[0x16];
    u8 movementVelocityLocked;
    u8 unknown48D[0x2];
    u8 tetherHeading; /* locked-movement heading, tentative */
    u8 unknown490[0x26];
    s16 cameraOffsetActive;
    u8 unknown4B8[0x7C];
    u16 sceneMode;
    u8 unknown536[0x2];
    u16 active;
};
struct TetherMovementGameState {
    u8 unknown0[0x868];
    u32 flags;
};
extern struct TetherMovementGameState *gGameState;
extern const s16 gUnk_086149C4[];
s32 Player_ConsumeStateEntry(void *);
void ActorSequence_Begin(void *, s32, s32);
s32 ActorVariant_GetTableValue(u32, u32);
s32 Player_CalculateMovementSpeed(void *);
u32 Player_GetSmoothedDirection(void *);
void Player_UpdateFacingSide(void *);
u32 RepeatedEffect_RequestNearby(void *);
u32 Player_IsNormalActionAllowed(u32);
void Player_PlayPositionEffect(void *, void *, s32, u32, void *, u32, u32);
void Sound_PlaySong(u32);
s32 Player_SetAnimation(void *, s32, s32, s32);
void Player_ConstrainTetherTarget(void *, s32, s32, s32);
static inline s32 Player_TruncateFixed12(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}
static inline s32 Player_TruncateFixed6(s32 v)
{
    if (v >= 0)
        return v >> 6;
    return -((-v) >> 6);
}
static inline u8 Player_IsModeFive(struct TetherMovementPlayer *p)
{
    u16 active = p->active;
    u8 result = 0;
    if (active && p->sceneMode == 5)
        result = 1;
    return result;
}
static inline u32 Player_TestFlagBits(u32 *p, u32 mask)
{
    return *p & mask;
}
struct PlayerRef {
    struct TetherMovementPlayer *player;
};
static inline struct PlayerRef PlayerRef_FromPlayer(struct TetherMovementPlayer *p)
{
    struct PlayerRef ref;
    ref.player = p;
    return ref;
}
static inline u32 PlayerRef_TestMovementFlag(struct PlayerRef ref)
{
    struct TetherMovementPlayer *p = ref.player;
    if (!p)
        return 0;
    return Player_TestFlagBits(&p->actionFlags, 0x20000);
}
static inline u32 Player_TestSceneFlags(u32 mask)
{
    return gGameState->flags & mask;
}
static inline u8 Player_HasSceneStepEffect(void)
{
    if (Player_TestSceneFlags(1))
        return 1;
    return 0;
}
void Player_UpdateTetherMovement(struct TetherMovementPlayer *p)
{
    s32 animation, rate, moving, cosine, sine, angle, speed;
    if (Player_ConsumeStateEntry(p))
        ActorSequence_Begin(p, 6, 0);
    p->statusFlags &= ~1;
    if (p->directionHistory[0] < 0 || p->cameraOffsetActive != 0) {
        animation = ActorVariant_GetTableValue(p->actionMode, 16);
        if (p->movementVelocityLocked)
            angle = ((p->tetherHeading + 1) & 7) << 5;
        else
            angle = ((p->facing + 1) & 7) << 5;
        cosine = gUnk_086149C4[(angle + 64) & 255];
        sine = gUnk_086149C4[angle & 255];
        moving = 0;
        rate = 64;
    } else {
        animation = ActorVariant_GetTableValue(p->actionMode, 17);
        speed = Player_CalculateMovementSpeed(p);
        moving = 1;
        p->facing = Player_GetSmoothedDirection(p);
        Player_UpdateFacingSide(p);
        if (p->movementVelocityLocked) {
            rate = 32;
            angle = ((p->tetherHeading + 1) & 7) << 5;
            cosine = gUnk_086149C4[(angle + 64) & 255];
            sine = gUnk_086149C4[angle & 255];
        } else {
            if (speed == 8)
                rate = 64;
            else if (speed < 8)
                rate = 64 + ((8 - speed) << 3);
            else
                rate = 64 - ((speed - 8) << 2);
            angle = ((p->facing + 1) & 7) << 5;
            cosine = gUnk_086149C4[(angle + 64) & 255];
            sine = gUnk_086149C4[angle & 255];
            if (p->actionCueFlags & 3) {
                p->velocityX = -Player_TruncateFixed12(cosine * speed);
                p->velocityZ = -Player_TruncateFixed12(sine * speed);
                if (p->velocityScaleAxis == 1) {
                    if (p->velocityZ < 0)
                        p->velocityZ = Player_TruncateFixed6(p->velocityZ * 40);
                    else
                        p->velocityZ = Player_TruncateFixed6(p->velocityZ * 52);
                } else if (p->velocityScaleAxis == 2) {
                    if (p->velocityX < 0)
                        p->velocityX = Player_TruncateFixed6(p->velocityX * 40);
                    else
                        p->velocityX = Player_TruncateFixed6(p->velocityX * 52);
                }
            }
        }
    }
    if (moving && p->directionHistory[1] >= 0 && !(p->actionCueFlags & 3) && !p->actionCueCounter) {
        if (p && ((p->active && p->sceneMode == 0) || Player_TestFlagBits(&p->actionFlags, 4)))
            goto animate;
        if (PlayerRef_TestMovementFlag(PlayerRef_FromPlayer(p))) {
            if (!p->actionCueFlags)
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x5AE);
            else
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x5AD);
        } else if (RepeatedEffect_RequestNearby(&p->position)) {
            if (!p->actionCueFlags)
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x163);
            else
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x162);
        } else if (Player_IsNormalActionAllowed(p->normalAction) && !(p && Player_IsModeFive(p))) {
            if (!p->actionCueFlags)
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x194);
            else
                Player_PlayPositionEffect(p, &p->position, 1, 1, &p->position, 0, 0x193);
        } else {
            if (p->tetherStatusFlags || !p->velocityScaleAxis) {
                if (!p->actionCueFlags)
                    Sound_PlaySong(0xCA);
                else
                    Sound_PlaySong(0xC9);
            } else {
                if (!p->actionCueFlags)
                    Sound_PlaySong(0x28E);
                else
                    Sound_PlaySong(0x28D);
            }
            if (Player_HasSceneStepEffect())
                Player_PlayPositionEffect(p, &p->position, 1, 2, 0, 0, 0);
        }
    }
animate:
    Player_SetAnimation(p, animation, rate, 1);
    if (moving || p->movementVelocityLocked)
        Player_ConstrainTetherTarget(p, cosine, sine, 150);
}
