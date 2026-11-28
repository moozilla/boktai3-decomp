#include "bosses/vanargand/sprite_trail.h"
#include "bosses/vanargand/scene_departure_display.h"
#include "link/wireless/scene_pool.h"
void Sound_PlaySong(u32);
static inline void GetSourcePosition(s32 index, struct TrailVector *sourcePosition)
{
    if (index > 1) {
        sourcePosition->x = 0;
        sourcePosition->y = 0;
        sourcePosition->z = 0;
        return;
    } else {
        struct ScenePoolPlayer *other = gParticipantActors[index];
        if (other == 0) {
            sourcePosition->x = 0;
            sourcePosition->y = 0;
            sourcePosition->z = 0;
            return;
        } else {
            sourcePosition->x = other->position[0];
            sourcePosition->y = other->position[1];
            sourcePosition->z = other->position[2];
        }
    }
}
u32 ActorEffect_SpawnOffsetEffect(struct DepartureActor *actor)
{
    struct TrailVector position;
    struct TrailVector source;
    position.x = actor->position.x + 0x28000;
    position.y = actor->position.y - 0x40000;
    position.z = 0x1C000;
    GetSourcePosition(actor->playerIndex, &source);
    SpriteTrail_CreateMotionEffect(actor->effectPool, &position, &source, actor->velocity,
                                   actor->parameterC, actor->parameterD);
    Sound_PlaySong(0x58F);
    /* The original epilogue preserves r0; no explicit result is established. */
}
