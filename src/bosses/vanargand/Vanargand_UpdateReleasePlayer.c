#include "bosses/vanargand/capture_appearance.h"

/* Copy the selected player palette and complete the capture position request. */
void Vanargand_SetPendingCue(void *, u16);
s32 Player_ApplyPositionRequest(struct Player *, struct ContactPosition *, s32, u32, s32, s32, s32,
                                u32);
static inline void Vanargand_SetCapturePosition(struct ContactPosition *out, s32 x, s32 y, s32 z)
{
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void AddPosition(struct ContactPosition *out, const struct ContactPosition *a,
                               struct ContactPosition *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline bool32 Vanargand_TakeCaptureRequest(struct VanargandPairAttack *actor)
{
    if (actor->base.actionChanged) {
        actor->base.actionChanged = FALSE;
        return TRUE;
    }
    return FALSE;
}

void Vanargand_UpdateReleasePlayer(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    struct ContactPosition position;
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_INVULNERABLE);
    Vanargand_SetPendingCue(p, 0);
    if (Vanargand_TakeCaptureRequest(p)) {
        Vanargand_SetCapturePosition(&position, 128, 0, 128);
        AddPosition(&position, &p->base.body.position, &position);
        Vanargand_ApplyCaptureAppearance(p, &p->head.animation, p->head.resource, 2);
    }
    if (p->base.animationFinished) {
        SceneActors_StartUnmirroredAnimation(
            (struct StateActor *)p, (struct AnimSprite *)&q->head.animation, (s32)q->head.resource, 3, 0, 2);
        Player_ApplyPositionRequest(gPlayers[0], &q->head.animation.position, 128, 32, 120, 0, 0, 0);
        p->base.actionFinished = 1;
    }
}
