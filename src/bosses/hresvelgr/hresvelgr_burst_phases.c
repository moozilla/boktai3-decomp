#include "bosses/hresvelgr/hresvelgr_motion.h"
#include "engine/math/scene_vec_polar.h"
#include "engine/ram.h"

/* tentative: burst phase that also pushes the body back along its facing while firing */

void DirectionBurst_Emit(const void *, u32, u32, u32);

static inline struct ContactPosition *
AddReactionVector(struct ContactPosition *out, struct ContactPosition *b, struct ContactPosition *a)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
    return out;
}

void Hresvelgr_UpdateRecoilBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair sequences;
    struct ContactPosition offset;
    sequences = gHresvelgrBurstSequences;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.value[actor->side], 2, 4);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600040);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 20) {
        u32 angle;
        struct ContactPosition *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[actor->side + 1],
                                   &actor->base.body.position);
        origin->y = actor->base.playerPositions[0]->y + 0x80;
        angle = ((actor->side << 6) - 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 32 + angle) & 255, 12, 128);
        ContactPosition_SetPolarOffset(&actor->base.body.motion, actor->side * 64 + 0x80,
                                       28 - frame);
    }
    if (frame > 50)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

void Hresvelgr_UpdateBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair sequences;
    struct ContactPosition offset;
    sequences = gHresvelgrBurstSequences;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.value[actor->side], 2, 0x46);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 19) {
        u32 angle;
        struct ContactPosition *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[actor->side + 1],
                                   &actor->base.body.position);
        origin->y = actor->base.playerPositions[0]->y + 0x80;
        angle = ((actor->side << 6) - 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 24 + angle) & 255, 12, 128);
    }
    if (frame > 49)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

/* tentative: adjacent-side variant of the recoil burst phase */

void Hresvelgr_UpdateAdjacentRecoilBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair sequences;
    struct ContactPosition offset;
    sequences = gHresvelgrAdjacentBurstSequences;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.value[actor->side], 2, 0x44);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 20) {
        u32 angle;
        struct ContactPosition *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[(actor->side - 1) & 3],
                                   &actor->base.body.position);
        origin->y = actor->base.playerPositions[0]->y + 0x80;
        angle = ((actor->side << 6) + 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 32 + angle) & 255, 12, 128);
        ContactPosition_SetPolarOffset(&actor->base.body.motion, actor->side * 64 + 0x80,
                                       28 - frame);
    }
    if (frame > 50)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

void Hresvelgr_UpdateAdjacentBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair sequences;
    struct ContactPosition offset;
    sequences = gHresvelgrAdjacentBurstSequences;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.value[actor->side], 2, 0x46);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 19) {
        u32 angle;
        struct ContactPosition *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[(actor->side - 1) & 3],
                                   &actor->base.body.position);
        origin->y = actor->base.playerPositions[0]->y + 0x80;
        angle = ((actor->side << 6) + 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 24 + angle) & 255, 12, 128);
    }
    if (frame > 49)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

/* The two burst animations by side; the adjacent bursts use them the other way round. */
const struct HresvelgrBurstPair gHresvelgrBurstSequences = {{0x11, 0x12}};
const struct HresvelgrBurstPair gHresvelgrAdjacentBurstSequences = {{0x12, 0x11}};

/* tentative: fires a burst of a random 3-9 shots along its facing, spreading the directions */

static const struct HresvelgrBurstPair sRandomBurstAngles = {{0x40, 0x80}};

static inline void AddVectors(struct ContactPosition *dst, struct ContactPosition *a,
                              struct ContactPosition *b)
{
    dst->x = b->x + a->x;
    dst->y = b->y + a->y;
    dst->z = b->z + a->z;
}

void Hresvelgr_UpdateRandomBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair ids;
    struct HresvelgrBurstPair angles;
    struct ContactPosition pos;
    struct HresvelgrTravelActor *self;
    u8 side;
    ids = gHresvelgrBurstSequences;
    angles = sRandomBurstAngles;
    self = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               ids.value[actor->side], 2, 0x46);
        actor->burstCount = (Random_NextSample() >> 3) % 7 + 3;
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame > 15 && frame < actor->burstCount + 16) {
        u32 angle;
        s32 elapsed;
        s32 count;
        SceneVec_SetPolarXZ(&pos, angles.value[actor->side], 256);
        AddVectors(&pos, &actor->base.body.position, &pos);
        pos.y = actor->base.playerPositions[0]->y + 0x80;
        side = self->side;
        count = self->burstCount;
        angle = (side << 6) - 16;
        elapsed = frame - 16;
        if (count > 1)
            DirectionBurst_Emit(&pos, (angle + (elapsed << 7) / (count - 1)) & 255, 12, 128);
        else
            DirectionBurst_Emit(&pos, angle & 255, 12, 128);
    }
    if (frame >= self->burstCount + 0x2E)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}

/* tentative: adjacent-side variant of the random burst phase; the spread turns the other way */

static const struct HresvelgrBurstPair sHresvelgrAdjacentRandomBurstAngles = {{0xC0, 0}};

/* A fifth pair no code reads (0824F74C). Not padding: its second word is 2. */
const struct HresvelgrBurstPair gHresvelgrUnreadBurstPair = {{0, 2}};

void Hresvelgr_UpdateAdjacentRandomBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct HresvelgrBurstPair ids;
    struct HresvelgrBurstPair angles;
    struct ContactPosition pos;
    struct HresvelgrTravelActor *self;
    u8 side;
    ids = gHresvelgrAdjacentBurstSequences;
    angles = sHresvelgrAdjacentRandomBurstAngles;
    self = actor;
    if (actor->base.actionChanged) {
        actor->base.actionChanged = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               ids.value[actor->side], 2, 6);
        actor->burstCount = (Random_NextSample() >> 3) % 7 + 3;
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600040);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame > 15 && frame < actor->burstCount + 16) {
        u32 angle;
        s32 elapsed;
        s32 count;
        s32 step = -128;
        SceneVec_SetPolarXZ(&pos, angles.value[actor->side], 256);
        AddVectors(&pos, &actor->base.body.position, &pos);
        pos.y = actor->base.playerPositions[0]->y + 0x80;
        side = self->side;
        count = self->burstCount;
        angle = (side << 6) + 16;
        elapsed = frame - 16;
        if (count > 1)
            DirectionBurst_Emit(&pos, (angle + elapsed * step / (count - 1)) & 255, 12, 128);
        else
            DirectionBurst_Emit(&pos, angle & 255, 12, 128);
    }
    if (frame >= self->burstCount + 0x2E)
        actor->base.actionFinished = 1;
    Callback_InvokeActor(actor, actor->base.actionTryUpdate);
}
