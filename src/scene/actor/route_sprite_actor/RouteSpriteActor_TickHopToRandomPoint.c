#include "engine/math/monster_particle_random.h"
#include "bosses/vanargand/vanargand_parts.h"
#include "scene/motion/route_sprite_playback.h"
#include "engine/engine.h"
s32 Div(s32, s32);
/* Picks a random heading and distance, glides toward that point over 20 frames
 * while the animation plays, then records the position and enters state 2. */
void RouteSpriteActor_TickHopToRandomPoint(struct RouteSpritePool *pool,
                                           struct RouteSpriteActor *actor)
{
    if (actor->entered) {
        const u16 *table;
        actor->sprite.flags &= ~1;
        actor->moveTimer = 20;
        actor->animationEnded = 0;
        table = gRandomTable;
        actor->heading = ParticleRandom_ReadDirectSample(table);
        Vanargand_MakeRadialVector(&actor->target, actor->heading,
                                   (ParticleRandom_ReadDirectSample(table) & 0xFF) + 0x40);
        {
            struct ContactPosition *t = &actor->target;
            struct ContactPosition *p = &actor->sprite.position;
            t->x = p->x + t->x;
            t->y = p->y + t->y;
            t->z = p->z + t->z;
        }
        actor->frames = 0;
        actor->entered = 0;
    }
    if (actor->moveTimer > 0) {
        actor->sprite.position.x +=
            Div(actor->target.x - actor->sprite.position.x, actor->moveTimer);
        actor->sprite.position.y +=
            Div(actor->elevatedPosition.y - actor->sprite.position.y, actor->moveTimer);
        actor->sprite.position.z +=
            Div(actor->target.z - actor->sprite.position.z, actor->moveTimer);
        actor->moveTimer--;
    }
    if (!actor->animationEnded) {
        u32 ended = RouteSpriteActor_StepPlayback(actor);
        actor->animationEnded = ended;
        if (!ended)
            return;
    }
    if (actor->moveTimer <= 0) {
        actor->savedPosition = actor->sprite.position;
        actor->state = 2;
        actor->positionChanged = 1;
        actor->prepared = 1;
        actor->entered = 1;
    }
}
