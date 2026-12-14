#include "global.h"
#include "engine/video/render.h"
#include "bosses/vanargand/vanargand_pair_attack.h"
// confidence=low: palette transition accompanies the leap motion track.
void SceneActors_StartUnmirroredAnimation(void *, void *, void *, int, int, int);
void Vanargand_SetPendingCue(void *, u16);
void MotionTrack_Update(void *);
void Anim_SetFrameDurationScale(void *, u32);

static inline u8 MotionComplete(struct VanargandPairAttack *p)
{
    u8 result = 0;
    if (p->track.active == 2)
        result = 1;
    return result;
}

static inline void StartTrack(void *track, void *data, s16 x, s16 y, s16 z,
                              struct MotionTrackVector *target, u32 mode,
                              struct MotionTrackVector *origin)
{
    s16 *q = &origin->x;
    *q = x;
    origin->y = y;
    origin->z = z;
    MotionTrack_Initialize(track, data, origin, target, mode);
}

void Sound_PlaySong(u32);
void VanargandAfterimagePool_Spawn(void *, void *);

void Vanargand_UpdateHitLeap(struct VanargandPairAttack *p, s32 frame)
{
    struct VanargandPairAttack *self = p;
    u8 *animation;
    struct MotionTrackVector first;
    struct VanargandAttackPair *pair;
    u8 alpha;
    animation = (u8 *)&p->head.animation;
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_INVULNERABLE);
    Vanargand_SetPendingCue(p, 1);
    if (p->base.actionChanged) {
        p->base.actionChanged = 0;
        Vanargand_LoadStagePalette(p, self);
        SceneActors_StartUnmirroredAnimation(p, animation, animation + 0x60, 4, 3, 4);
        StartTrack(&self->track, &p->base.body.position, 0x280, 0x300, 0x280, 0, 4, &first);
        Sound_PlaySong(0x13E);
        self->delay = 8;
        pair = self->pair;
        alpha = 0xA0;
        pair->halves[0].hitBearing = 0xA0;
        self->pair->halves[1].hitBearing = alpha;
        PairedSceneActor_ApplyToSelectedHalves(self->pair, 3, 0x16);
    }
    MotionTrack_Update(&self->track);
    if (MotionComplete(self) && frame > 0x3C) {
        struct VanargandDamagePart *part = &self->part;
        part->sprite.frame = 7;
        self->part.animation = 0;
        p->base.actionFinished = 1;
        return;
    }
    VanargandAfterimagePool_Spawn(self->afterimages, &p->base.body.position);
    VanargandPairAttack_SetFlags(p, VANARGAND_FLAG_STAGGER | VANARGAND_FLAG_INVULNERABLE);
}
