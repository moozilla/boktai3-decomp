#include "global.h"
#include "scene/collision/contact_actor.h"
#include "engine/video/display_sprite_playback.h"
// confidence=low: advances falling motion entries and releases them at ground or expiry.
struct MotionEntry {
    struct ContactSwarmSprite sprite;
    struct DisplaySequenceState sequence;
    struct ContactPosition savedPosition, velocity;
    void *origin;
    u16 lifetime, tick, radius, height;
    u8 type, mode;
    u16 angularStep;
};
void Hresvelgr_ReleaseEffect(void *);
static inline void HresvelgrMotion_AddVelocity(struct ContactPosition *out,
                                               struct ContactPosition *v)
{
    out->x = out->x + v->x;
    out->y = out->y + v->y;
    out->z = out->z + v->z;
}
void HresvelgrMotion_UpdateTimedFallingSprite(struct MotionEntry *entry)
{
    HresvelgrMotion_AddVelocity(&entry->sprite.position, &entry->velocity);
    if (entry->velocity.y > (-4))
        entry->velocity.y--;
    if (entry->sprite.position.y <= 0) {
        Hresvelgr_ReleaseEffect(entry);
    } else {
        if (entry->type != 3)
            PlayerCue_StepSequenceEnded(&entry->sprite, &entry->sequence);
        if ((--entry->lifetime) == 0)
            Hresvelgr_ReleaseEffect(entry);
    }
}
