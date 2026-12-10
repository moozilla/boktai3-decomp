#include "bosses/vanargand/capture_appearance.h"

// confidence=low: requests player contact damage and adds the returned amount to boss health.

extern u32 gPlayerSlotStatus[4];
void Vanargand_SetPendingCue(void *, u16);
s32 Player_BeginPositionRequest(struct Player *, struct SceneVec *, struct SceneVec *, s32, s32,
                                s32, s32, s32, u32);
void DamageNumberDisplay_ShowWithDefaultScale(void *, s32, s32, void *, s32);
void PositionedEffect_EmitParticles(void *);
void Sound_PlaySongChecked(u32);

static inline u32 TestFlags(u32 *flags, u32 mask)
{
    return *flags & mask;
}
static inline void OffsetPosition(struct SceneVec *out, struct SceneVec *in)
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
static inline void AddPosition(struct SceneVec *out, struct SceneVec *a, struct SceneVec *b)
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
    VanargandPairAttack_SetFlags(p, 12);
    Vanargand_SetPendingCue(p, 1);
    if (p->pending) {
        u32 one;
        struct Player *target;
        p->pending = 0;
        SetPosition(&initial, 128, 0, 128);
        AddPosition(&initial, &p->position, &initial);
        target = gPlayers[0];
        one = 1;
        if (!TestFlags(&target->statusFlags, 0x40000)) {
            Player_BeginPositionRequest(gPlayers[0], &initial, 0, 0, 0, 0, 1, 0, 2);
            Vanargand_ApplyCaptureAppearance(p, &p->animation, p->drawable, 1);

            self->drainStartFrame = p->player->facingChangeEffects;
        } else {
            p->finished = one;
            return;
        }
    }
    player = p->player;
    start = self->drainStartFrame;
    current = player->facingChangeEffects;
    start += -256;
    if (((current - start) & 255) <= 19) {
        if (p->animationEvent) {
            s32 amount;
            s32 health;
            OffsetPosition(&position, &p->position);
            if (!TestFlags(&p->player->statusFlags, 0x40000)) {
                amount = Player_BeginPositionRequest(p->player, &position, 0, 0, 0, 0, 1,
                                                     self->drainDamage, 2);
                health = self->health;
                SceneActors_SetHealth((struct StateActor *)self, health + amount);
                if (health != self->health)
                    DamageNumberDisplay_ShowWithDefaultScale(&self->damageSource, amount, 1,
                                                             &self->position, 1);
                PositionedEffect_EmitParticles(self);
                Sound_PlaySongChecked(0x225);
                mask = 4;
                if ((!TestFlags(gPlayerSlotStatus, mask)) && (p->action <= 4))
                    return;
            }
            p->finished = 1;
        }
    } else {
        p->finished = 1;
    }
}
