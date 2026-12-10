#include "bosses/vanargand/vanargand_pair_attack.h"
#include "player/player.h"

/* Copy the selected player palette and complete the capture position request. */
void Vanargand_SetPendingCue(void *, u16);
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, s32, s32, s32);
const void *Player_GetCollisionData(void);
void CpuSet(const void *, void *, u32);
s32 Player_ApplyPositionRequest(struct Player *, struct SceneVec *, s32, u32, s32, s32, s32, u32);
static inline void Vanargand_SetCapturePosition(struct SceneVec *out, s32 x, s32 y, s32 z)
{
    out->x = x;
    out->y = y;
    out->z = z;
}

static inline void AddPosition(struct SceneVec *out, struct SceneVec *a, struct SceneVec *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

static inline bool32 Vanargand_TakeCaptureRequest(struct VanargandPairAttack *actor)
{
    if (actor->pending) {
        actor->pending = FALSE;
        return TRUE;
    }
    return FALSE;
}

void Vanargand_UpdateCaptureSetup(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *q = p;
    struct SceneVec position;
    VanargandPairAttack_SetFlags(p, 4);
    Vanargand_SetPendingCue(p, 0);
    if (Vanargand_TakeCaptureRequest(p)) {
        void *animation;
        void *drawable;
        u32 two;
        Vanargand_SetCapturePosition(&position, 128, 0, 128);
        AddPosition(&position, &p->position, &position);
        animation = &p->animation;
        drawable = p->drawable;
        two = 2;
        switch (p->player->actionMode) {
            case 0:
                SceneActors_StartUnmirroredAnimation(p, animation, drawable, 12, 2, 0);
                CpuSet(Player_GetCollisionData(), p->palettes[5], 0x4000008);
                break;

            case 1:
                SceneActors_StartUnmirroredAnimation(p, animation, drawable, 13, 2, 0);
                CpuSet(Player_GetCollisionData(), p->palettes[6], 0x4000008);
                break;

            case 2:
                SceneActors_StartUnmirroredAnimation(p, animation, drawable, 14, two, 0);
                CpuSet(Player_GetCollisionData(), p->palettes[7], 0x4000008);
                break;
        }
    }
    if (p->animationEvent) {
        SceneActors_StartUnmirroredAnimation(p, &q->animation, q->drawable, 3, 0, 2);
        Player_ApplyPositionRequest(gPlayers[0], &q->animation.position, 128, 32, 120, 0, 0, 0);
        p->finished = 1;
    }
}
