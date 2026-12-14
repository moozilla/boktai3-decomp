#include "bosses/vanargand/capture_appearance.h"
#include "bosses/vanargand/capture_position.h"

/* The drain: once per finished animation loop (at most five)
 * the held player takes drainDamage and the body gains what the player lost. Measured (recipe
 * bank0070-vanargand-drain): player life 336 -> 56, body health 6431 -> 6711. */

void Vanargand_SetPendingCue(void *, u16);
void DamageNumberDisplay_ShowWithDefaultScale(void *, s32, s32, void *, s32);
void PositionedEffect_EmitParticles(void *);
void Sound_PlaySongChecked(u32);

static inline void OffsetPosition(struct ContactPosition *out, const struct ContactPosition *in)
{
    out->x = in->x + 128;
    out->y = in->y;
    out->z = in->z + 128;
}
static inline void SetPosition(struct ContactPosition *out, s32 x, s32 y, s32 z)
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

void Vanargand_UpdateDrain(struct VanargandPairAttack *p)
{
    struct VanargandPairAttack *self = p;
    struct ContactPosition initial;
    struct ContactPosition position;
    struct Player *player;
    s32 start;
    s32 current;
    u32 mask;
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_INVULNERABLE | VANARGAND_FLAG_COLLIDERS_PARKED);
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        SetPosition(&initial, 128, 0, 128);
        AddPosition(&initial, &p->base.body.position, &initial);
        if (Vanargand_TryCapturePlayer(gPlayers[0], &initial, 0, TRUE, 2)) {
            Vanargand_ApplyCaptureAppearance(p, &p->head.animation, p->head.resource, 1);
            self->drainStartFrame = p->base.players[0]->facingChangeEffects;
        } else {
            p->base.actionFinished = 1;
            return;
        }
    }
    player = p->base.players[0];
    start = self->drainStartFrame;
    current = player->facingChangeEffects;
    start += -256;
    if (((current - start) & 255) <= 19) {
        if (p->base.animationFinished) {
            s32 amount;
            s32 health;
            OffsetPosition(&position, &p->base.body.position);
            if (!Player_ReadStatusBits(&p->base.players[0]->statusFlags, 0x40000)) {
                amount = Player_BeginPositionRequest(p->base.players[0], &position, 0, 0, 0, 0, 1,
                                                     self->drainDamage, 2);
                health = self->base.health;
                SceneActors_SetHealth((struct StateActor *)self, health + amount);
                if (health != self->base.health)
                    DamageNumberDisplay_ShowWithDefaultScale(&self->damageSource, amount, 1,
                                                             &self->base.body.position, 1);
                PositionedEffect_EmitParticles(self);
                Sound_PlaySongChecked(0x225);
                mask = 4;
                if (!PlayerSlot_ReadStatus(0, mask) && p->base.animationCompletions <= 4)
                    return;
            }
            p->base.actionFinished = 1;
        }
    } else {
        p->base.actionFinished = 1;
    }
}
