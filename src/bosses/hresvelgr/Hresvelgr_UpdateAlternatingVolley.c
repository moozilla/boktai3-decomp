#include "global.h"
#include "engine/engine.h"
#include "engine/math/monster_particle_random.h"
#include "engine/ram.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
// confidence=low: alternates side-specific sequences and emits four directional shots per pulse.
struct Sequences {
    u32 ids[2];
};
extern const struct Sequences gHresvelgrBurstSequences;
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
void Anim_SetFrameDurationScale(void *, u32);
void Sound_PlaySong(u32);
void DirectionBurst_Emit(const void *, u32, u32, u32);
s32 Callback_InvokeActor(void *, void *);
static inline s32 Hresvelgr_DrawLastVolleySample(const u16 **sample)
{
    const u16 *selected;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    selected = ParticleRandom_SampleAddress(*sample, gRandomIndex);
    *sample = selected;
    return *selected;
}
static inline void AddOffset(struct SceneVec *out, struct HresvelgrTravelActor *actor, u32 side,
                             struct SceneVec *origin)
{
    const struct SceneVec *offset;
    u32 offsetAddress = side * sizeof(*offset) + (u32)actor;
    offset = (const struct SceneVec *)(offsetAddress + (u32) &
                                       ((struct HresvelgrTravelActor *)0)->shotOffsets);
    out->x = origin->x + offset->x;
    out->y = origin->y + offset->y;
    out->z = origin->z + offset->z;
}
void Hresvelgr_UpdateAlternatingVolley(struct HresvelgrTravelActor *actor)
{
    struct Sequences sequences = gHresvelgrBurstSequences;
    struct HresvelgrTravelActor *saved = actor;
    if (actor->changed) {
        actor->changed = 0;
        Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData,
                               sequences.ids[actor->side], 2, 68);
        Anim_SetFrameDurationScale(&actor->animation, 8);
        gHresvelgrVolleyCount = 0;
        Sound_PlaySong(0x4d2);
    }
    Hresvelgr_SetFlags(actor, 0x600000);
    if (actor->pulse) {
        struct SceneVec pos;
        s32 i;
        AddOffset(&pos, actor, actor->side, &actor->position);
        Sound_PlaySong(0x3e2);
        for (i = 0; i < 4; i++) {
            const u16 *table = gRandomTable;
            s32 random = (s32)ParticleRandom_ReadDirectSample(table);
            s32 base = saved->side << 6;
            s32 variation = (((random >> 3) % 9) << 4) - 64;
            u32 angle = (base + variation) & 255;
            u32 kind = ((s32)ParticleRandom_ReadDirectSample(table) >> 3) % 16 + 8;
            u32 parameter = (Hresvelgr_DrawLastVolleySample(&table) >> 3) % 64 + 96;
            DirectionBurst_Emit(&pos, angle, kind, parameter);
        }
        if (gHresvelgrVolleyCount > 15) {
            actor->finished = 1;
            Anim_SetFrameDurationScale(&saved->animation, 64);
        } else {
            Hresvelgr_SetAnimation(saved, &saved->animation, &saved->animationData,
                                   sequences.ids[(saved->side + gHresvelgrVolleyCount) & 1], 2, 4);
            gHresvelgrVolleyCount++;
        }
    }
    Callback_InvokeActor(actor, actor->callback);
}
