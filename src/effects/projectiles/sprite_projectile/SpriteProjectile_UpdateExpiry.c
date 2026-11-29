#include "effects/projectiles/sprite_projectile.h"
#include "engine/ram.h"
#include "player/cutscene/player_cue_sequence.h"
#include "scene/terrain/terrain_sampling.h"

static inline void Release(struct Projectile *p)
{
    struct ProjectilePool *pool = gPooledSpriteManager;
    s32 slot = p->slot;
    pool->allocated &= ~(1 << slot);
    p->active = 0;
    Sprite_Remove(p);
    p->slot = -1;
    p->state = 0;
    p->lifetime = 0;
}
// confidence=low: stationary projectile state expires on animation completion or lifetime.
void SpriteProjectile_UpdateExpiry(void *unused, struct Projectile *input)
{
    struct Projectile *p = input;
    struct Projectile *sprite = input;
    u32 ended;
    if (p->enter) {
        p->sprite.flags &= ~1;
        p->enter = 0;
    }
    p->cell = Terrain_GetCellIndex(&p->sprite.position);
    ended = PlayerCue_StepSequenceEnded((struct ContactSwarmSprite *)sprite, &p->sequence);
    if (p->colliderFlags & 1) {
        Collider_SetPosition(p->collider, &p->sprite.position, 0);
        Collider_Refresh(p->collider);
    }
    if (!p->lifetime || ended) {
        Release(p);
        p->enter = 1;
    } else
        p->lifetime--;
}
