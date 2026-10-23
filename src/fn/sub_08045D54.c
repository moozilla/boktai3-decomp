#include "contact_sequence_actor.h"
void ContactSequenceActor_SetState(struct ContactSequenceActor *, u32);
void Collision_CalculateDamageResponse(void *, void *);
void PlayerStats_AddContactHundredths(void *, void *, u32);
void ParticleGroup_SpawnRadial(u32, u32, void *, u32, u32, u32, u32, u32, u32, u32, u32);
void DamageNumberDisplay_Show(void *, u32, s32, void *, const struct ContactPackedVector *, u32);
void ContactSequenceActor_ApplyHealthContact(struct ContactCollider *source,
                                             struct ContactCollider *other,
                                             struct ContactSequenceActor *actor)
{
    struct ContactPackedVector size;
    struct ContactSequenceActor *saved;
    struct ContactPosition *position;
    saved = actor;
    Collision_CalculateDamageResponse(source, other);
    if (actor->cooldown == 0) {
        PlayerStats_AddContactHundredths(source, other, actor->reactionValue);
        actor->cooldown = 10;
        actor->health -= other->cost;
        actor->flash = 8;
        if (actor->health <= 0) {
            actor->health = 0;
            ContactSequenceActor_SetState(actor, 3);
        }
        position = &saved->position;
        ParticleGroup_SpawnRadial(2, 14, position, 64, 256, 12, 8, 8, 8, 30, 30);
        size.x = 16;
        size.y = 0;
        size.z = 16;
        DamageNumberDisplay_Show(other, other->cost, 0, position, &size, 1);
        Sound_PlaySongChecked(0x3B9);
    }
}
