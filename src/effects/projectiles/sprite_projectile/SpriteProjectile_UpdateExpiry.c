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
    struct Projectile *sprite = input;
    u32 ended;
    if (input->enter) {
        input->sprite.flags &= ~1;
        input->enter = 0;
    }
    input->cell = Terrain_GetCellIndex(&input->sprite.position);
    ended = PlayerCue_StepSequenceEnded((struct ContactSwarmSprite *)sprite, &input->sequence);
    if (input->colliderFlags & 1) {
        Collider_SetPosition(input->collider, &input->sprite.position, 0);
        Collider_Refresh(input->collider);
    }
    if (!input->lifetime || ended) {
        Release(input);
        input->enter = 1;
    } else
        input->lifetime--;
}
