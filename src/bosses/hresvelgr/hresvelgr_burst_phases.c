#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "engine/math/scene_vec_polar.h"
#include "scene/motion/contact_position_motion.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "effects/bat_flock.h"

/* tentative: burst phase that also pushes the body back along its facing while firing */

struct ReactionIds {
    u32 ids[2];
};

extern const struct ReactionIds gHresvelgrBurstSequences;

void Hresvelgr_SetAnimation(struct HresvelgrTravelActor *, void *, void *, u32, u32, u32);

void Sound_PlaySong(u32);

void DirectionBurst_Emit(const void *, u32, u32, u32);

s32 Callback_InvokeActor(void *, void *);

static inline struct SceneVec *AddReactionVector(struct SceneVec *out, struct SceneVec *b,
                                                 struct SceneVec *a)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
    return out;
}

void Hresvelgr_UpdateRecoilBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds sequences;
    struct SceneVec offset;
    sequences = gHresvelgrBurstSequences;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.ids[actor->side], 2, 4);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600040);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 20) {
        u32 angle;
        struct SceneVec *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[actor->side + 1], &actor->position);
        origin->y = actor->origin->y + 0x80;
        angle = ((actor->side << 6) - 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 32 + angle) & 255, 12, 128);
        ContactPosition_SetPolarOffset(&actor->velocity, actor->side * 64 + 0x80, 28 - frame);
    }
    if (frame > 50)
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}

void Hresvelgr_UpdateBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds sequences;
    struct SceneVec offset;
    sequences = gHresvelgrBurstSequences;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.ids[actor->side], 2, 0x46);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 19) {
        u32 angle;
        struct SceneVec *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[actor->side + 1], &actor->position);
        origin->y = actor->origin->y + 0x80;
        angle = ((actor->side << 6) - 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 24 + angle) & 255, 12, 128);
    }
    if (frame > 49)
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}

/* tentative: adjacent-side variant of the recoil burst phase */

extern const struct ReactionIds gHresvelgrAdjacentBurstSequences;

void Hresvelgr_UpdateAdjacentRecoilBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds sequences;
    struct SceneVec offset;
    sequences = gHresvelgrAdjacentBurstSequences;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.ids[actor->side], 2, 0x44);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 20) {
        u32 angle;
        struct SceneVec *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[(actor->side - 1) & 3],
                                   &actor->position);
        origin->y = actor->origin->y + 0x80;
        angle = ((actor->side << 6) + 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 32 + angle) & 255, 12, 128);
        ContactPosition_SetPolarOffset(&actor->velocity, actor->side * 64 + 0x80, 28 - frame);
    }
    if (frame > 50)
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}

void Hresvelgr_UpdateAdjacentBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds sequences;
    struct SceneVec offset;
    sequences = gHresvelgrAdjacentBurstSequences;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.ids[actor->side], 2, 0x46);
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame >= 16 && frame <= 19) {
        u32 angle;
        struct SceneVec *origin;
        origin = AddReactionVector(&offset, &actor->shotOffsets[(actor->side - 1) & 3],
                                   &actor->position);
        origin->y = actor->origin->y + 0x80;
        angle = ((actor->side << 6) + 16) & 255;
        DirectionBurst_Emit(origin, ((frame - 16) * 16 - 24 + angle) & 255, 12, 128);
    }
    if (frame > 49)
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}

/* The two burst animations by side; the adjacent bursts use them the other way round. */
const struct ReactionIds gHresvelgrBurstSequences = {{0x11, 0x12}};
const struct ReactionIds gHresvelgrAdjacentBurstSequences = {{0x12, 0x11}};

/* tentative: fires a burst of a random 3-9 shots along its facing, spreading the directions */

static const struct ReactionIds sRandomBurstAngles = {{0x40, 0x80}};

static inline void AddVectors(struct SceneVec *dst, struct SceneVec *a, struct SceneVec *b)
{
    dst->x = b->x + a->x;
    dst->y = b->y + a->y;
    dst->z = b->z + a->z;
}

void Hresvelgr_UpdateRandomBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds ids;
    struct ReactionIds angles;
    struct SceneVec pos;
    struct HresvelgrTravelActor *self;
    u8 side;
    ids = gHresvelgrBurstSequences;
    angles = sRandomBurstAngles;
    self = actor;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               ids.ids[actor->side], 2, 0x46);
        actor->burstCount = (randomValue() >> 3) % 7 + 3;
        Sound_PlaySong(0x4D2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (frame == 16)
        Sound_PlaySong(0x3E2);
    if (frame > 15 && frame < actor->burstCount + 16) {
        u32 angle;
        s32 elapsed;
        s32 count;
        SceneVec_SetPolarXZ(&pos, angles.ids[actor->side], 256);
        AddVectors(&pos, &actor->position, &pos);
        pos.y = actor->origin->y + 0x80;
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
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}

/* tentative: adjacent-side variant of the random burst phase; the spread turns the other way */

static const struct ReactionIds sHresvelgrAdjacentRandomBurstAngles = {{0xC0, 0}};

/* A fifth pair no code reads (0824F74C). Not padding: its second word is 2. */
const struct ReactionIds gHresvelgrUnreadBurstPair = {{0, 2}};

void Hresvelgr_UpdateAdjacentRandomBurstPhase(struct HresvelgrTravelActor *actor, s32 frame)
{
    struct ReactionIds ids;
    struct ReactionIds angles;
    struct SceneVec pos;
    struct HresvelgrTravelActor *self;
    u8 side;
    ids = gHresvelgrAdjacentBurstSequences;
    angles = sHresvelgrAdjacentRandomBurstAngles;
    self = actor;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               ids.ids[actor->side], 2, 6);
        actor->burstCount = (randomValue() >> 3) % 7 + 3;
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
        SceneVec_SetPolarXZ(&pos, angles.ids[actor->side], 256);
        AddVectors(&pos, &actor->position, &pos);
        pos.y = actor->origin->y + 0x80;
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
        actor->finished = 1;
    Callback_InvokeActor(actor, actor->callback);
}
