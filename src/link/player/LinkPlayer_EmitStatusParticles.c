#include "global.h"
#include "engine/math/monster_particle_random.h"
#include "player/player.h"
// Spawns a particle for the active movement modifier kind (with a sound for kinds 2 and 3) or fades the group for kind 1

void EffectGroup_FadeFirstActive(void *);
void Player_PlayLocalSong(s32, u32);
s32 EffectGroup_SpawnPart(void *, s32, struct ContactPosition *, struct ContactPosition *,
                          struct ContactPosition *, s32, s32);

// confidence=low: link player effect tick: fades the group or spawns a randomized particle.
void LinkPlayer_EmitStatusParticles(struct Player *p)
{
    struct ContactPosition position;
    struct ContactPosition velocity;
    struct ContactPosition spread;
    u32 kind = p->movementModifierKind;
    const struct ContactPosition *source;

    if (kind == 1) {
        EffectGroup_FadeFirstActive(&p->effectGroup);
        return;
    }
    if (kind == 2)
        Player_PlayLocalSong(p->slot, 0x134);
    else if (kind == 3)
        Player_PlayLocalSong(p->slot, 0x134);
    source = p->visualPosition;
    position.x = source->x;
    position.y = source->y + 0x80;
    position.z = source->z;
    velocity.x = (ParticleRandom_ReadDirectSample(gRandomTable) & 15) - 7;
    velocity.y = (ParticleRandom_ReadDirectSample(gRandomTable) & 31) - 16;
    velocity.z = (ParticleRandom_ReadDirectSample(gRandomTable) & 15) - 7;
    spread.x = 5;
    spread.y = 10;
    spread.z = 5;
    EffectGroup_SpawnPart(&p->effectGroup, 3, &position, &velocity, &spread, 40, 40);
}
