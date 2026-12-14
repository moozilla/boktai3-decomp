#include "bosses/vanargand/capture_appearance.h"
#include "bosses/vanargand/capture_position.h"

// confidence=low: requests player contact damage and adds the returned amount to boss health.

void Vanargand_SetPendingCue(void *, u16);
void DamageNumberDisplay_ShowWithDefaultScale(void *, s32, s32, void *, s32);
void PositionedEffect_EmitParticles(void *);
void Sound_PlaySongChecked(u32);

static inline void OffsetPosition(struct SceneVec *out, const struct ContactPosition *in)
{
    out->x = in->x + 128;
    out->y = in->y;
    out->z = in->z + 128;
}
static inline void SetPosition(struct SceneVec *out, s32 x, s32 y, s32 z)
{
    out->x = x;
    out->y = y;
    out->z = z;
}
static inline void AddPosition(struct SceneVec *out, const struct ContactPosition *a, struct SceneVec *b)
{
    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

void Vanargand_UpdatePlayerDrain(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    struct SceneVec initial;
    struct SceneVec position;
    struct Player *player;
    s32 start;
    s32 current;
    u32 mask;
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_INVULNERABLE | VANARGAND_FLAG_COLLIDERS_PARKED);
    Vanargand_SetPendingCue(p, 1);
    if (p->stateEntered) {
        p->stateEntered = 0;
        SetPosition(&initial, 128, 0, 128);
        AddPosition(&initial, &p->body.position, &initial);
        if (Vanargand_TryCapturePlayer(gPlayers[0], &initial, 0, TRUE, 2)) {
            Vanargand_ApplyCaptureAppearance(p, &p->head.animation, p->head.resource, 1);
            self->drainStartFrame = p->players[0]->facingChangeEffects;
        } else {
            p->finished = 1;
            return;
        }
    }
    player = p->players[0];
    start = self->drainStartFrame;
    current = player->facingChangeEffects;
    start += -256;
    if (((current - start) & 255) <= 19) {
        if (p->animationFinished) {
            s32 amount;
            s32 health;
            OffsetPosition(&position, &p->body.position);
            if (!Player_ReadStatusBits(&p->players[0]->statusFlags, 0x40000)) {
                amount = Player_BeginPositionRequest(p->players[0], &position, 0, 0, 0, 0, 1,
                                                     self->drainDamage, 2);
                health = self->health;
                SceneActors_SetHealth((struct StateActor *)self, health + amount);
                if (health != self->health)
                    DamageNumberDisplay_ShowWithDefaultScale(&self->damageSource, amount, 1,
                                                             &self->body.position, 1);
                PositionedEffect_EmitParticles(self);
                Sound_PlaySongChecked(0x225);
                mask = 4;
                if (!PlayerSlot_ReadStatus(0, mask) && p->animationCompletions <= 4)
                    return;
            }
            p->finished = 1;
        }
    } else {
        p->finished = 1;
    }
}
