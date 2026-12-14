#include "global.h"
#include "monsters/centipede/centipede_body.h"

void Centipede_UpdateSegmentColliders(struct RoomActor *);
void Tentacle_FireSecondaryAttack(struct ChaseActor *);
void Centipede_UpdateRecoveryPace(struct ChaseActor *);
void Centipede_HideRemovedSegments(struct TentacleBody *);
void Centipede_ShiftSegmentTrail(struct ChaseActor *);
void Centipede_UpdateSegmentImpulses(struct ChaseActor *);
void Centipede_AlignSegmentsToTerrain(struct ChaseActor *);
void Centipede_ResolveBlockedMovement(struct ChaseActor *);

s32 Centipede_UpdateComponents(struct TentacleBody *body)
{
    Centipede_UpdateSegmentColliders((void *)body);
    Tentacle_FireSecondaryAttack((void *)body);
    Centipede_UpdateRecoveryPace((void *)body);
    Centipede_HideRemovedSegments(body);
    Centipede_ShiftSegmentTrail((void *)body);
    Centipede_UpdateSegmentImpulses((void *)body);
    Centipede_AlignSegmentsToTerrain((void *)body);
    Centipede_ResolveBlockedMovement((void *)body);
    if (body->hitReactionTimer > 0)
        body->hitReactionTimer--;
    return 1;
}
