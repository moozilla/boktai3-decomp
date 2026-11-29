#include "link/wireless/scene_pool.h"
void ScenePool_UpdateSpeedPulse(struct ScenePoolActor *, struct ScenePoolEntry *,
                                const struct ScenePoolSpeedBounds *);
extern const struct ScenePoolSpeedBounds gUnk_086058B4[];
s32 Player_GetHorizontalVelocity(s32);
void ProjectileEffect_CreateFromProfile(struct ScenePoolVec32 *, s32, struct ScenePoolVec32 *,
                                        void *, s32, s32, s32, s32);
s32 ScenePool_StateEmitBursts(void *manager, struct ScenePoolActor *actor,
                              struct ScenePoolEntry *entry)
{
    s32 level;
    struct ScenePoolVec32 velocity;
    u32 fire;
    u32 steer;
    if (entry->stateEntered)
        entry->stateEntered = 0;
    ScenePool_UpdateSpeedPulse(actor, entry, gUnk_086058B4);
    fire = 0;
    steer = 0;
    switch (entry->kind) {
        case 2:
            if (entry->stateFrame == 45 || entry->stateFrame == 90 || entry->stateFrame == 135)
                fire = 1;
            if (entry->stateFrame <= 114)
                steer = 1;
            break;
        case 3:
            if (entry->stateFrame == 60)
                fire = 1;
            if (entry->stateFrame <= 39)
                steer = 1;
            break;
    }
    if (steer) {
        s32 magnitude = entry->unknown5c;
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude > 0xa000) {
            if (entry->unknown5c > 0)
                actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_POSITIVE;
            else
                actor->controlFlags |= SCENE_POOL_CONTROL_LATERAL_NEGATIVE;
        }
        ScenePoolActor_SetStateFlags(actor, 0x10);
    }
    if (fire) {
        switch (entry->kind) {
            case 2: {
                velocity.x = Player_GetHorizontalVelocity(entry->motionPhase) + 1;
                velocity.y = 0;
                velocity.z = 0;
                level = actor->restrictionMetric - 0x16000;
                ProjectileEffect_CreateFromProfile(&actor->position, level, &velocity,
                                                   actor->emissionProfile, 5, 0, 3, 0);
                break;
            }
            case 3: {
                velocity.x = Player_GetHorizontalVelocity(entry->motionPhase) + 1;
                velocity.y = 0;
                velocity.z = 0;
                level = actor->restrictionMetric - 0x8000;
                ProjectileEffect_CreateFromProfile(&actor->position, level, &velocity,
                                                   actor->emissionProfile, 5, 1, 4, 0);
                velocity.x = Player_GetHorizontalVelocity(entry->motionPhase) + 1;
                velocity.y = 0;
                velocity.z = 0;
                ProjectileEffect_CreateFromProfile(&actor->position, level, &velocity,
                                                   actor->emissionProfile, 5, 0, 4, 1);
                Anim_SetKeyframes(actor->model + 0x60, actor->model + 0x1e0, 30, 2, 0);
                actor->unknown308 = 60;
                break;
            }
        }
    }
    if (entry->stateFrame > 149) {
        s32 random;
        gRandomIndex = (gRandomIndex + 1) & 0x3ff;
        random = *(const u8 *)(RANDOM_TABLE_ADDR + (gRandomIndex << 1));
        switch (entry->kind) {
            case 0:
                ScenePool_EnterStateAndClearHistory(entry, 0);
                break;
            case 1:
                ScenePool_EnterStateAndClearHistory(entry, 0);
                break;
            case 2:
                if (random <= 63) {
                    ScenePool_EnterStateAndClearHistory(entry, 2);
                } else {
                    ScenePool_EnterStateAndClearHistory(entry, 1);
                }
                break;
            case 3:
                if (random <= 63) {
                    ScenePool_EnterStateAndClearHistory(entry, 2);
                } else {
                    ScenePool_EnterStateAndClearHistory(entry, 1);
                }
                break;
        }
        return 0;
    }
    entry->stateFrame++;
    return 0;
}
