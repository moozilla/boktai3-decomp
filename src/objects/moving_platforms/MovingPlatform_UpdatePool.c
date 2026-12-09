#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
#include "objects/moving_platforms/named_object.h"
#include "player/player.h"
#include "player/player_slot_status.h"
void MovingPlatformActor_InitMovementHooks(void);
void MovingPlatform_UpdateTravelToTarget(struct NamedObject *);
void MovingPlatform_UpdateVerticalTravel(struct NamedObject *);
void MovingPlatform_UpdateRouteFollower(struct NamedObject *);
void MovingPlatform_UpdateContactTrigger(struct NamedObject *);
void MovingPlatform_InitLookupHooks(void);
void MovingPlatform_InitFollowHooks(void);
static void *const sMovingPlatformStateHandlers[] = {
    MovingPlatformActor_InitMovementHooks, MovingPlatform_UpdateTravelToTarget,
    MovingPlatform_UpdateVerticalTravel,   MovingPlatform_UpdateRouteFollower,
    MovingPlatform_UpdateContactTrigger,   MovingPlatform_InitLookupHooks,
    MovingPlatform_InitFollowHooks,
};
void MovingPlatform_RegisterFollowCells(struct NamedObject *);
void MovingPlatform_UpdateFollowers(struct NamedObject *);
void MovingPlatform_UpdatePlayerFollowTarget(struct NamedObject *);
void MovingPlatform_ApplyVerticalImpulseAndJitter(struct NamedObject *);
void MovingPlatform_UpdateMovementSound(struct NamedObjectManager *);
static inline u8 isActive(u32 mask, u32 bit)
{
    if (mask & bit)
        return 1;
    return 0;
}
u32 MovingPlatform_UpdatePool(struct NamedObjectManager *manager)
{
    struct NamedObject *objects = manager->slots;
    s32 i;
    if (!manager->used)
        return 0;
    if (Engine_PauseBits(0x400) || PlayerSlot_ReadStatus(0, 4)) {
        Sound_StopSong(0x158);
        Sound_StopSong(0x261);
        Sound_StopSong(0x289);
        Sound_StopSong(0x28A);
        Sound_StopSong(0x288);
        return 0;
    }
    if (!(gEnginePauseFlags & 8)) {
        for (i = 0; i < 12; i++) {
            u32 *active = &manager->used;
            if (isActive(*active, 1 << i)) {
                if (objects[i].state != 6) {
                    Callback_InvokeActor(&objects[i], objects[i].handlers[0]);
                    Callback_InvokeActor(&objects[i],
                                         sMovingPlatformStateHandlers[objects[i].state]);
                    Callback_InvokeActor(&objects[i], objects[i].handlers[1]);
                    Callback_InvokeActor(&objects[i], objects[i].handlers[2]);
                    MovingPlatform_RegisterFollowCells(&objects[i]);
                    MovingPlatform_UpdateFollowers(&objects[i]);
                    MovingPlatform_UpdatePlayerFollowTarget(&objects[i]);
                    objects[i].sprite.position = objects[i].body.position;
                    objects[i].sprite.position.x -= 0x100;
                    MovingPlatform_ApplyVerticalImpulseAndJitter(&objects[i]);
                }
            }
        }
        MovingPlatform_UpdateMovementSound(manager);
    }
    return 0;
}
