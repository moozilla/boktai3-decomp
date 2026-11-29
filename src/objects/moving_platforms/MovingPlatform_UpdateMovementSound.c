#include "global.h"
#include "objects/moving_platforms/named_object.h"
#include "player/player.h"

u32 Player_TestAttachmentFlags(struct Player *, u32);

static inline u8 Active(u32 mask, u32 bit)
{
    if (mask & bit)
        return 1;
    return 0;
}
static inline void Stop(void)
{
    Sound_StopSong(0x288);
    Sound_StopSong(0x28A);
    Sound_StopSong(0x289);
}
static inline void Play(struct NamedObject *object)
{
    u32 song;
    switch (object->kind) {
        case 0:
            song = 0x28A;
            break;
        case 3:
            song = 0x288;
            break;
        default:
            song = 0x289;
            break;
    }
    Sound_PlaySong(song);
}
void MovingPlatform_UpdateMovementSound(struct NamedObjectManager *manager)
{
    u32 attached = 0;
    struct NamedObject *object = manager->slots;
    s32 i;

    for (i = 0; i < 12; i++) {
        u32 *used = &manager->used;

        if (Active(*used, 1 << i)) {
            if (object[i].state != 6 && (object[i].field_E0 & 0x10)) {
                if (object[i].state != 1) {
                    if (manager->movementSoundActive == 1) {
                        Stop();
                        manager->movementSoundActive = 0;
                    }
                } else {
                    if (!manager->movementSoundActive) {
                        Play(&object[i]);
                        manager->movementSoundActive = 1;
                    }
                }
                return;
            }
        }
    }
    if (Player_TestAttachmentFlags(gPlayers[0], 1))
        attached = 1;
    object = MovingPlatform_FindByName(gPlayers[0]->tetherStatusTag);
    if (!object)
        return;
    if (object->field_E0 & 4)
        return;
    if (attached) {
        if (object->state != 1) {
            if (manager->movementSoundActive == 1) {
                Stop();
                manager->movementSoundActive = 0;
            }
        } else {
            if (!manager->movementSoundActive) {
                Play(object);
                manager->movementSoundActive = 1;
            }
        }
    } else {
        if (manager->movementSoundActive == 1) {
            Stop();
            manager->movementSoundActive = 0;
        }
    }
}
