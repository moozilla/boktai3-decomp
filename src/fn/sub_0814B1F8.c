// MATCHING_CONCESSION: register-pinning
#include "global.h"
#include "engine_globals.h"
#include "ram.h"

extern u8 *gUnk_02000538;
extern u32 gUnk_0200051C;
extern u32 gUnk_02000524;
extern const s16 gUnk_086149C4[];

/* Tentative common position header for the two motion-target body kinds. */
struct MotionPosition {
    s16 x, y, z, pad;
} __attribute__((aligned(4)));
struct MotionBodyA {
    u8 unknown0[12];
    struct MotionPosition position;
};
struct MotionBodyB {
    u8 unknown0[12];
    struct MotionPosition position;
};
struct MotionTarget {
    union {
        struct MotionBodyA *actor;
        struct MotionBodyB *object;
    } body;
    u32 flags;
};
static inline struct MotionPosition *MotionTarget_GetPosition(struct MotionTarget *target)
{
    if (target->flags & 0x10)
        return &target->body.actor->position;
    return &target->body.object->position;
}
static inline s32 MotionTarget_ReadX(struct MotionTarget *target)
{
    struct MotionPosition *position;
    if (target->flags & 0x10)
        position = &target->body.actor->position;
    else
        position = &target->body.object->position;
    return position->x;
}
static inline s32 MotionTarget_ReadZ(struct MotionTarget *target)
{
    struct MotionPosition *position;
    if (target->flags & 0x10)
        position = &target->body.actor->position;
    else
        position = &target->body.object->position;
    return position->z;
}

struct MotionAnimation {
    u8 unknown0[8];
    u32 flags;
    u8 unknownC[0x14];
    struct MotionPosition position;
    u8 unknown28[0x12];
    u16 frame;
    u8 unknown3C[0xC];
    u32 parameters;
    u8 unknown4C[0x14];
};
struct MotionCollision {
    u16 unknown0, flags;
};
struct MotionPlayer {
    u8 unknown0[0x20];
    u32 flags;
    u8 unknown24[9];
    u8 direction;
    u8 unknown2E[2];
    struct MotionPosition position;
    u8 unknown38[0x34];
    u8 animationData[0x20];
    struct MotionAnimation primary, secondary;
    u8 unknown14C[0x1FC];
    struct MotionCollision *collision;
    u8 unknown34C[0x56];
    u8 heading, side, facing;
    u8 unknown3A5[0x8B];
    u16 resource;
    u8 unknown432[0x26];
    u8 phase, unknown459;
    u16 frame;
    u8 unknown45C[3], mode;
    u8 unknown460[0x30];
    struct MotionPosition velocity;
    u8 unknown498[0x5F0];
    void *particles;
    struct MotionPosition origin;
    u8 unknownA94[8];
    u16 travelDuration, speed;
    u8 orbitAngle;
    u8 unknownAA1[15];
    u16 trailParameter;
};
s32 Player_ConsumeStateEntry(void *);
void *ParticlePool_Create(void);
void *sub_0814B078(void *, s32, s32);
void Player_OnTargetMotionExit(void);
void Player_SetPendingCallback(void *, void *);
void WirelessGame_ResetCyclingItemLatch(void);
void Player_EmitQueuedEffects(void *);
void Player_NotifyActionCategories(void *);
void Player_AddControlFlags(void *, u32);
void Sound_PlaySong(u32);
void Player_SetActionPhase(void *, u32);
void Player_SetFacingFromAngle(void *, s32);
s32 Math_Atan2(s32, s32);
void Anim_SetKeyframes(void *, void *, u32, u32, u32);
void Anim_Step(void *, void *);
void ParticlePool_EmitTriple(void *, void *, s32, s32);
void SceneMovingParticle_Create(void *, void *, s32, s32);
void PlayerCue_InitAttackCollider(void *, void *, s32, s32);
s32 Div(s32, s32);
void TemporaryAnimationPool_CreateEntry(void *, s32, s32, s32, s32);
void Player_UpdateFacingSide(void *);
void ActorSequence_Begin(void *, s32, s32);

/* fixed-point multiply result, truncating toward zero */
static inline s32 Motion_ScaleFixed12(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}

static inline void MotionPosition_FromPolar(struct MotionPosition *out, s32 angle, s32 magnitude)
{
    out->x = Motion_ScaleFixed12(magnitude * gUnk_086149C4[(angle + 0x40) & 0xFF]);
    out->y = 0;
    out->z = Motion_ScaleFixed12(magnitude * gUnk_086149C4[angle]);
}
static inline void MotionPosition_Add(struct MotionPosition *out,
                                      const struct MotionPosition *offset)
{
    out->x += offset->x;
    out->y += offset->y;
    out->z += offset->z;
}
static inline void MotionPosition_Copy(struct MotionPosition *out, const struct MotionPosition *in)
{
    *out = *in;
}
static inline void MotionPosition_AddHeight(struct MotionPosition *position, s32 height)
{
    position->y += height;
}
static inline void MotionAnimation_ClearFlags(struct MotionAnimation *animation, u32 mask)
{
    u32 flags = animation->flags;
    flags &= ~mask;
    animation->flags = flags;
}
static inline void MotionAnimation_SetFlags(struct MotionAnimation *animation, u32 mask)
{
    u32 flags = animation->flags;
    flags |= mask;
    animation->flags = flags;
}
static inline void MotionAnimation_SetFlip(struct MotionAnimation *animation, u8 flip)
{
    if (flip)
        animation->flags |= 4;
    else
        animation->flags &= ~4;
}
static inline void MotionPlayer_ClearFlags(struct MotionPlayer *player, u32 mask)
{
    player->flags &= ~mask;
}
static inline s32 MotionDirection_AlignQuarter(s32 direction)
{
    return ((direction - 0x20) & ~0x3F) + 0x40;
}
static inline void MotionPlayer_SetFlags(struct MotionPlayer *player, u32 mask)
{
    player->flags |= mask;
}
static inline u16 MotionFrame_Read(const u16 *frame)
{
    return *frame;
}
static inline u16 MotionPlayer_GetFrame(struct MotionPlayer *player)
{
    return player->frame;
}
static inline void Motion_SetTarget(void *target)
{
    gUnk_02000538 = target;
}
/* two-keyframe-set pick by facing side (0x3A2), then flip flag from 0x3A3 */
#define PLAYER_START_ANIM(A0, A1, N, F)                                                            \
    {                                                                                              \
        if (p->heading == 0)                                                                       \
            Anim_SetKeyframes(&p->secondary, p->animationData, A0, N, F);                          \
        else                                                                                       \
            Anim_SetKeyframes(&p->secondary, p->animationData, A1, N, F);                          \
        MotionAnimation_SetFlip(&p->secondary, p->side);                                           \
    }

static inline s32 Motion_RandomWithTable(const u16 *table)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + (u32)table);
}

static inline s32 Motion_RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 0x3FF;
    offset = gRandomIndex * 2;
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}
/* Tentative target-motion phases: approach, strike, orbit, return and recovery. */
void sub_0814B1F8(struct MotionPlayer *p)
{

    if (Player_ConsumeStateEntry(p)) {
        if (p->particles == 0)
            p->particles = ParticlePool_Create();
        p->speed = 0x32;
        Motion_SetTarget(sub_0814B078(p, 1000000, 0));
        gUnk_0200051C = 0;
        gUnk_02000524 = 0;
        p->origin = p->position;
        p->secondary.position = p->primary.position;
        MotionAnimation_ClearFlags(&p->secondary, 1);
        Player_SetPendingCallback(p, Player_OnTargetMotionExit);
        if (gEngineFlags & 0x1000)
            WirelessGame_ResetCyclingItemLatch();
        Player_EmitQueuedEffects(p);
        Player_NotifyActionCategories(p);
    }

    p->secondary.frame = p->primary.frame;
    p->secondary.parameters = p->primary.parameters;
    Player_AddControlFlags(p, 9);
    MotionPlayer_ClearFlags(p, 0x4000);
    p->flags |= 0x60000;

    switch (p->phase) {
        case 0: {
            s32 dx, dy;

            if (gUnk_02000538 == 0) {
                Sound_PlaySong(0x124);
                Player_SetActionPhase(p, 5);
                break;
            }
            if (p->frame == 0) {
                dx = MotionTarget_ReadX((struct MotionTarget *)gUnk_02000538) -
                     p->secondary.position.x;
                dy = MotionTarget_ReadZ((struct MotionTarget *)gUnk_02000538) -
                     p->secondary.position.z;
                Player_SetFacingFromAngle(p, Math_Atan2(dx, dy));
                PLAYER_START_ANIM(0x1A1, 0x1A6, 1, 0);
            }
            Anim_Step(&p->secondary, p->animationData);
            p->frame++;
            if (p->frame <= 10)
                break;
            Player_SetActionPhase(p, 1);
            break;
        }
        case 1: {
            struct MotionPosition vel;
            s32 particleAngle;
            s32 dx, dy, q;
            register s32 ang asm("r8");
            s32 cnt;
            dx = MotionTarget_ReadX((struct MotionTarget *)gUnk_02000538) - p->secondary.position.x;
            dy = MotionTarget_ReadZ((struct MotionTarget *)gUnk_02000538) - p->secondary.position.z;
            ang = Math_Atan2(dx, dy);
            ParticlePool_EmitTriple(p->particles, &p->secondary.position, (ang + 0x80) & 0xFF, 0);
            cnt = MotionPlayer_GetFrame(p);
            if (cnt == 0) {
                Player_SetFacingFromAngle(p, ang);
                Sound_PlaySong(0x4F5);
                PLAYER_START_ANIM(0x1A2, 0x1A7, 1, 0);
            }
            Anim_Step(&p->secondary, p->animationData);
            if (dx * dx + dy * dy < p->speed * p->speed) {
                p->facing = (((ang + 0x20) & 0xFF) >> 6) * 2 + 3 & 7;
                p->secondary.position.y =
                    MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->y;
                Player_SetFacingFromAngle(p, ang);
                Player_SetActionPhase(p, 2);
                particleAngle = Motion_RandomWithTable(gRandomTable) & 0xFF;
                MotionPosition_FromPolar(&vel, particleAngle,
                                         (Motion_RandomWithTable(gRandomTable) & 0x1F) - 0x10);
                vel.y = (Motion_RandomValue() & 0x3F) * 2 - 0x30;
                {
                    struct MotionPosition pp;
                    MotionPosition_Copy(
                        &pp, MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538));
                    MotionPosition_AddHeight(&pp, 0x1E);
                    SceneMovingParticle_Create(&pp, &vel, 0x3C, 1);
                }
            } else {
                p->secondary.position.x +=
                    Motion_ScaleFixed12(p->speed * gUnk_086149C4[(ang + 0x40) & 0xFF]);
                p->secondary.position.z +=
                    Motion_ScaleFixed12(p->speed * gUnk_086149C4[ang & 0xFF]);
                p->facing = (((ang + 0x20) & 0xFF) >> 6) * 2 + 3 & 7;
                if (Div(p->travelDuration, 2) < p->frame) {
                    p->secondary.position.y -= 0x50;
                    if ((s16)p->secondary.position.y <
                        MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->y)
                        p->secondary.position.y =
                            MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->y;
                } else {
                    p->secondary.position.y += 0x50;
                    if ((s16)p->secondary.position.y >
                        MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->y + 1000)
                        p->secondary.position.y =
                            MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->y +
                            1000;
                }
                q = ((ang + 0x60) & 0xFF) >> 6;
                if (q > 1) {
                    p->heading = 3 - q;
                    p->side = 1;
                } else {
                    p->heading = q;
                    p->side = 0;
                }
                p->frame++;
                if (p->frame > 0x59)
                    Player_SetActionPhase(p, 6);
            }
            if (p->collision->flags & 2)
                gUnk_02000524 = 1;
            if (p->mode == 1 && (p->collision->flags & 1))
                gUnk_02000524 = 1;
            PlayerCue_InitAttackCollider(p, &p->secondary.position, 1, 0x60);
            break;
        }
        case 2: {
            struct MotionPosition vel2;
            s32 particleAngle;
            s32 dx, dy, ang;

            if (p->frame == 0) {
                Sound_PlaySong(0x4FB);
                dx = MotionTarget_ReadX((struct MotionTarget *)gUnk_02000538) -
                     p->secondary.position.x;
                dy = MotionTarget_ReadZ((struct MotionTarget *)gUnk_02000538) -
                     p->secondary.position.z;
                if (dx * dx + dy * dy > 0x9C4) {
                    ang = Math_Atan2(dx, dy);
                    Player_SetFacingFromAngle(p, ang);
                    p->secondary.position.x =
                        MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->x +
                        Motion_ScaleFixed12(0x32 * gUnk_086149C4[(ang + 0x40) & 0xFF]);
                    p->secondary.position.z =
                        MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538)->z +
                        Motion_ScaleFixed12(0x32 * gUnk_086149C4[ang & 0xFF]);
                }
                gUnk_0200051C = 0;
            }
            if (p->frame == 5)
                PLAYER_START_ANIM(0x1A3, 0x1A8, 2, 0);
            if ((p->frame & 1) == 0) {
                /* The original carries this otherwise dead value through the RNG path. */
                register u32 rngAuxiliary asm("r6") = 0x0403B714;
                particleAngle = Motion_RandomWithTable(gRandomTable) & 0xFF;
                MotionPosition_FromPolar(&vel2, particleAngle,
                                         (Motion_RandomWithTable(gRandomTable) & 0x1F) - 0x10);
                vel2.y = (Motion_RandomValue() & 0x3F) * 2 - 0x30;
                {
                    struct MotionPosition pp;
                    MotionPosition_Copy(
                        &pp, MotionTarget_GetPosition((struct MotionTarget *)gUnk_02000538));
                    MotionPosition_AddHeight(&pp, 0x1E);
                    SceneMovingParticle_Create(&pp, &vel2, 0x3C, 1);
                    asm("" : : "r"(rngAuxiliary));
                }
            }
            p->frame++;
            if (p->frame > 0x19) {
                if (gUnk_0200051C != 0 && gUnk_02000524 == 0 && p->resource != 0) {
                    Motion_SetTarget(sub_0814B078(p, 1000000, 0));
                    if (gUnk_02000538 != 0) {
                        p->speed += 0x32;
                        if (p->speed > 0xC8)
                            p->speed = 0xC8;
                        Player_SetActionPhase(p, 1);
                        break;
                    }
                }
                Player_SetActionPhase(p, 6);
                break;
            }
            if (p->collision->flags & 2)
                gUnk_0200051C = 1;
            if (p->mode == 1 && (p->collision->flags & 1))
                gUnk_0200051C = 1;
            break;
        }
        case 3: {
            struct MotionPosition pos;

            u32 cnt;
            {
                u16 *frame = &p->frame;
                if (*frame == 0) {
                    p->orbitAngle = MotionDirection_AlignQuarter(p->direction);
                    Sound_PlaySong(0x4FC);
                    Sound_PlaySong(0x4FA);
                }
                cnt = MotionFrame_Read(frame);
                if ((u16)cnt > 5) {
                    p->orbitAngle += 0x12 + (((u16)cnt) >> 1);
                    MotionPosition_FromPolar(&pos, p->orbitAngle, (*frame + 0x4B) << 1);
                } else if ((u16)cnt == 5) {
                    p->orbitAngle += 0x40;
                    MotionPosition_FromPolar(&pos, p->orbitAngle, (*frame >> 1) + 0x14);
                } else {
                    MotionPosition_FromPolar(&pos, p->orbitAngle, (((u16)cnt) >> 1) + 0x28);
                }
            }
            p->secondary.position.x += pos.x;
            p->secondary.position.z += pos.z;
            p->secondary.position.x += p->velocity.x;
            p->secondary.position.z += p->velocity.z;
            ParticlePool_EmitTriple(p->particles, &p->secondary.position,
                                    (p->orbitAngle + 0xA0) & 0xFF, 0);
            Player_SetFacingFromAngle(p, p->orbitAngle);
            PLAYER_START_ANIM(0x1A2, 0x1A7, 1, 1);
            Anim_Step(&p->secondary, p->animationData);
            if ((p->frame & 3) == 0)
                TemporaryAnimationPool_CreateEntry(&p->secondary, 0x10, 0x200, p->trailParameter,
                                                   0);
            PlayerCue_InitAttackCollider(p, &p->secondary.position, 1, 0x20);
            p->frame++;
            if (p->frame > 0x1D)
                Player_SetActionPhase(p, 4);
            break;
        }
        case 4: {
            s32 dx, dy, ang;

            if (p->frame == 0) {
                p->orbitAngle = MotionDirection_AlignQuarter(p->direction);
                MotionPosition_FromPolar(&p->secondary.position, (p->orbitAngle - 0x80) & 0xFF,
                                         0x100);
                MotionPosition_Add(&p->secondary.position, &p->position);
            }
            dx = (s16)p->position.x - (s16)p->secondary.position.x;
            dy = (s16)p->position.z - (s16)p->secondary.position.z;
            ang = Math_Atan2(dx, dy);
            if (dx * dx + dy * dy <= 0xE0F) {
                p->secondary.position = p->position;
                Player_SetActionPhase(p, 7);
            } else {
                p->secondary.position.x +=
                    Motion_ScaleFixed12(20 * gUnk_086149C4[(ang + 0x40) & 0xFF]);
                p->secondary.position.z += Motion_ScaleFixed12(20 * gUnk_086149C4[ang & 0xFF]);
                p->frame++;
                if (p->frame > 0x59)
                    Player_SetActionPhase(p, 7);
            }
            if (p->frame == 0)
                PLAYER_START_ANIM(0x1A4, 0x1A9, 2, 0);
            Anim_Step(&p->secondary, p->animationData);
            p->frame++;
            break;
        }
        case 5: {

            PLAYER_START_ANIM(0x1A1, 0x1A6, 1, 0);
            Anim_Step(&p->secondary, p->animationData);
            Player_UpdateFacingSide(p);
            p->frame++;
            if (p->frame > 0x1F)
                ActorSequence_Begin(p, 0, 0);
            p->secondary.position = p->position;
            MotionPlayer_SetFlags(p, 0x4000);
            break;
        }
        case 6: {
            s32 dx, dy, ang;

            dx = (s16)p->position.x - (s16)p->secondary.position.x;
            dy = (s16)p->position.z - (s16)p->secondary.position.z;
            ang = Math_Atan2(dx, dy);
            if (dx * dx + dy * dy <= 0xE0F) {
                p->secondary.position = p->position;
                Player_SetActionPhase(p, 7);
            } else {
                p->secondary.position.x +=
                    Motion_ScaleFixed12(0x32 * gUnk_086149C4[(ang + 0x40) & 0xFF]);
                p->secondary.position.z += Motion_ScaleFixed12(0x32 * gUnk_086149C4[ang & 0xFF]);
                p->frame++;
                if (p->frame > 0x59)
                    Player_SetActionPhase(p, 7);
            }
            if (p->frame == 0)
                PLAYER_START_ANIM(0x1A4, 0x1A9, 2, 0);
            Anim_Step(&p->secondary, p->animationData);
            p->frame++;
            break;
        }
        case 7: {

            if (p->frame == 0)
                PLAYER_START_ANIM(0x1A4, 0x1A9, 1, 0);
            Anim_Step(&p->secondary, p->animationData);
            if (p->frame > 10)
                ActorSequence_Begin(p, 0, 0);
            p->frame++;
            break;
        }
    }
}
