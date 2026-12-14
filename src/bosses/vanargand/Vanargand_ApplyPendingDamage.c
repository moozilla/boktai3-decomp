#include "global.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
#include "bosses/vanargand/vanargand_stage_colors.h"
void Sound_PlaySong(u32);
void CpuSet(const void *, void *, u32);

static inline void setPosition(struct MotionTrackVector *dst, s32 x, s32 y, s32 z)
{
    s16 *first = &dst->x;
    *first = x;
    dst->y = y;
    dst->z = z;
}
static inline u32 partFlags(struct VanargandPairAttack *p)
{
    return p->part.contactFlags;
}
// confidence=low: distinguishes accumulated body damage from paired-part contact damage.
void DamageNumberDisplay_ShowWithDefaultScale(void *, s32, s32, void *, s32);
void Vanargand_UpdateHitLeap(void *, s32);
static inline s16 ReadAccumulatedDamage(struct VanargandPairAttack *actor, s16 **field)
{
    *field = &actor->accumulatedDamage;
    return **field;
}

s32 Vanargand_ApplyPendingDamage(struct VanargandPairAttack *p)
{
    u32 mask;
    s16 *hitTotal;
    struct VanargandPairAttack *self = p;
    void *display = &p->damageSource;
    s32 damage = p->damage;
    u32 special = (p->hitFlags >> 6) & 1;
    s32 partDamage;
    u32 partSpecial;
    s32 accumulated;
    s32 transition;
    p->damage = 0;
    p->hitFlags = 0;
    if ((u8)p->part.flags & 6) {
        partDamage = p->part.damage;
        partSpecial = (partFlags(p) >> 6) & 1;
    } else {
        partDamage = 0;
        partSpecial = 0;
    }
    if (damage > 0 || special) {
        p->base.health -= damage;
        self->accumulatedDamage += damage;
        DamageNumberDisplay_ShowWithDefaultScale(display, damage, 0, &self->head.animation.position, 1);
        self->flashTimer = 15;
        CpuSet(gPaletteBankData + 0x3240, self->palettes, 0x04000008);
        Vanargand_ResetPaletteTransition(self);
        Sound_PlaySong(special ? 0x211 : 0x13E);
        if (p->base.health <= 0) {
            p->base.health = 0;
            VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_DEFEATED);
            return 1;
        }
        accumulated = ReadAccumulatedDamage(self, &hitTotal);
        transition = self->stage;
        if (transition > 2)
            transition = 2;
        if (accumulated >= self->phaseThresholds[transition]) {
            s32 count = ScenePair_CountPositiveCounters(self->pair);
            if (count == 0) {
                mask = 1;
                p->base.actionFlags |= mask;
                *hitTotal = count;
                return 1;
            } else {
                s32 transition = self->stage;
                if (transition > 2)
                    transition = 2;
                *hitTotal = self->phaseThresholds[transition] - 1;
            }
        } else {
            self->delay += 6;
        }
    }
    if (partDamage > 0 || partSpecial) {
        struct MotionTrackVector pos;
        p->base.health -= partDamage;
        setPosition(&pos, self->part.sprite.position.x + 64, self->part.sprite.position.y,
                    self->part.sprite.position.z + 64);
        DamageNumberDisplay_ShowWithDefaultScale(&self->part.collider, partDamage, 0, &pos, 1);
        if (p->base.health <= 0) {
            VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_DEFEATED);
        } else if (self->part.flags & 4) {
            Vanargand_EnterState(p, VANARGAND_STATE_HIT_LEAP, Vanargand_UpdateHitLeap);
            mask = 0x10000;
            p->base.actionFlags |= mask;
            return 1;
        }
    }
    return 0;
}
