#include "global.h"
#include "engine/engine.h"
#include "engine/video/anim_sprite.h"
#include "scene/terrain/terrain_sampling.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
s32 Player_IsSlotInActionTwelveOrThirtyEight(s32);
void Hresvelgr_SetAnimation(void *, void *, void *, u32, u32, u32);
void SceneActors_RunFirstEventScript(void *, void *);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, u32, u32, u32);
void SceneActors_RunSecondEventScript(void *, void *);
void Anim_SetFrameDurationScale(void *, u16);
void Anim_SetKeyframes(void *, void *, u32, u32, u32);
void Bestiary_UnlockEntry(u32);
void ImpactBurst_EmitBurst(void *, u32, u32, u32, u32, u32, u32, u32);
void HresvelgrMotion_CreateWithDelta(void *, void *, s32, u32);
s32 sub_08249420(u32, u32);
s32 sub_08249498(u32, u32);
s32 ScalarApproach_StepQuarter(s32, s32);
void Sound_PlaySong(u32);

static inline void AddVector(struct SceneVec *out, struct SceneVec *a, struct SceneVec *b)
{
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}
static inline void SetMotion(struct HresvelgrTravelActor *actor, s16 x, s16 y, s16 z, s16 w)
{
    actor->motionX = x;
    actor->motionY = y;
    actor->motionZ = z;
    actor->motionW = w;
}
static inline s32 RandomValue(const u16 *table)
{
    gRandomIndex = (gRandomIndex + 1) & 1023;
    return table[gRandomIndex];
}
static inline void SetVector(struct SceneVec *p, s32 x, s32 y, s32 z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}
void sub_081A14FC(struct HresvelgrTravelActor *saved, u32 tick)
{
    s32 height;
    s32 i;
    struct HresvelgrTravelActor *actor = saved;
    struct BossActionState *action = &actor->action;
    if (actor->changed) {
        actor->changed = 0;
        ActionState_Reset(action);
    }
    switch (action->state) {
        case 0:
            if (!action->frame) {
                Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 15, 1, 0);
                action->frame++;
                Sound_PlaySong(0x4cf);
            } else if (saved->animationCompletions > 8) {
                if (!Player_IsSlotInActionTwelveOrThirtyEight(0)) {
                    SceneActors_RunFirstEventScript(saved, &actor->animation.position);
                    Hresvelgr_SetAnimation(actor, &actor->animation, &actor->animationData, 20, 1,
                                           0);
                    Sound_PlaySong(0x3e2);
                    ActionState_AdvanceState(action);
                }
            }
            break;
        case 1: {
            u32 frame = action->frame;
            s32 step = sub_08249420(frame, 30);
            if (step == 8) {
                ActionState_AdvanceState(action);
                Anim_SetFrameDurationScale(&actor->animation, 64);
            } else {
                s32 remainder = sub_08249498(frame, 30);
                if (!remainder) {
                    s32 x = ScalarApproach_StepQuarter(saved->position.x, 0xb54);
                    s32 z = ScalarApproach_StepQuarter(saved->position.z, 0xb54);
                    s32 dx, dy, dz;
                    SetVector(&actor->target, x, remainder, z);
                    dx = (actor->target.x - saved->position.x) / 30;
                    dy = 60 / (step + 1);
                    dz = (actor->target.z - saved->position.z) / 30;
                    SetVector(&actor->delta, dx, dy, dz);
                    Anim_SetFrameDurationScale(&actor->animation, (step + 1) * 24 + 64);
                    if (step == 7)
                        Anim_SetKeyframes(&actor->animation, &actor->animationData, 20, 3,
                                          remainder);
                } else {
                    saved->velocity = actor->delta;
                    if (actor->delta.y > 0)
                        actor->delta.y--;
                    if (step == 7)
                        Hresvelgr_SetFlags(saved, 0x800000);
                }
                {
                    s32 period = (step + 1) * 4;
                    if (!sub_08249498(action->frame, period)) {
                        struct SceneVec delta, position;
                        const u16 *table = gRandomTable;
                        s32 ox, px, oy, py, oz, pz;
                        s32 sampleX, sampleZ;
                        s32 sampleY;
                        s32 rawY;
                        SetVector(&delta, (RandomValue(table) >> 3) % 32 - 16, actor->delta.y,
                                  (RandomValue(table) >> 3) % 32 - 16);
                        sampleX = RandomValue(table) >> 3;
                        ox = sampleX - (sampleX / 256) * 256;
                        px = actor->animation.position.x;
                        rawY = RandomValue(table);
                        sampleY = rawY >> 3;
                        /* Allocation-only: preserve the table and raw-sample lifetimes. */
                        if (rawY < 0)
                            table++;
                        {
                            u32 side = actor->side;
                            /* Allocation-only: this bounded fallback retains the argument copy. */
                            if ((s32)side < 0) {
                                HresvelgrMotion_CreateWithDelta(&saved->position, &delta, 0,
                                                                sampleY);
                                goto sprayDone;
                            }
                        }
                        oy = sampleY - (sampleY / 128) * 128;
                        py = actor->animation.position.y;
                        sampleZ = RandomValue(table) >> 3;
                        oz = sampleZ - (sampleZ / 256) * 256;
                        pz = actor->animation.position.z;
                        SetVector(&position, px + ox - 128, py + oy, pz + oz - 128);
                        HresvelgrMotion_CreateWithDelta(&position, &delta,
                                                        (RandomValue(table) >> 3) % 4, 64);
                    }
                }
            sprayDone:
                if (saved->pulse)
                    Sound_PlaySong(0x3d9);
                action->frame++;
            }
            break;
        }
        case 2: {
            if (!action->frame) {
                SceneActors_StartUnmirroredAnimation(saved, &actor->animation,
                                                     &actor->animationData, 21, 1, 0);
                action->frame++;
                Sound_PlaySong(0x3dd);
            }
            height = Terrain_SampleHeight(&saved->position);
            if (saved->position.y < height) {
                Sound_PlaySong(0x3df);
                for (i = 0; i < 2; i++) {
                    struct SceneVec position;
                    union RandomTableView table = {gRandomTable};
                    SetVector(&position, (RandomValue(table.samples) >> 3) % 1024 - 512, 0,
                              -((RandomValue(table.samples) >> 3) % 256));
                    AddVector(&position, &position, &saved->position);
                    ImpactBurst_EmitBurst(&position, 7, 0, 64, 4, 4, 4, 4);
                }
                if (action->frame == 1)
                    SceneActors_StartUnmirroredAnimation(saved, &actor->animation,
                                                         &actor->animationData, 22, 2, 0);
                saved->position.y = height;
                if (action->frame > 3) {
                    saved->position.y = height;
                    ActionState_AdvanceState(action);
                    break;
                }
                action->frame++;
                actor->delta.y = sub_08249420(32, action->frame);
            }
            saved->velocity = actor->delta;
            actor->delta.y--;
            if (!(tick & 7) && action->frame == 1)
                ImpactBurst_EmitBurst(&saved->position, 2, 0, 64, 8, 8, 4, 4);
            break;
        }
        case 3:
            action->frame++;
            if (action->frame > 8) {
                ActionState_AdvanceState(action);
                Bestiary_UnlockEntry(0);
                Bestiary_UnlockEntry(3);
                Bestiary_UnlockEntry(78);
                SceneActors_RunSecondEventScript(saved, &saved->animation.position);
            }
            break;
        case 4:
            saved->finished = 1;
            break;
    }
    SetMotion(actor, 0, 0, 0, 0);
    Hresvelgr_SetFlags(saved, 14);
}
