#include "bosses/nidhoggr/nidhoggr_animation.h"
#include "player/slots.h"
#include "objects/scene_object_slot.h"
#include "global.h"
#include "engine/video/render.h"
#include "gba/io_reg.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
#include "engine/message_queue.h"

const struct ContactPosition gNidhoggrBodyRowOffsets[] = {
    {2677, 256, 757},  {2677, 256, 501},   {2677, 256, 245},   {2677, 256, -10},
    {2677, 256, -778}, {2677, 256, -1034}, {2677, 256, -1290}, {2677, 256, -1546}};

const struct ContactPosition gNidhoggrTailRowOffsets[] = {{2368, 256, 373}, {2368, 256, -1162}};

const struct ContactPosition gNidhoggrRow21Offset[] = {{-992, 256, 288}};

const struct ContactPosition gNidhoggrRow20Offset[] = {{-992, 256, 288}};

const struct ContactPosition gNidhoggrRootRowOffset[] = {{-992, 256, 288}};

static const struct Pair sFiveEffectOffset = {0x00800180, 0x40};

void Nidhoggr_CreateAttachedAttackEffect(void *, void *, void *, void *);

void SceneAnimation_UpdateSlotSequenceFiveEffect(struct Nidhoggr *boss, int i)
{
    struct Pair v;

    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 5, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        v = sFiveEffectOffset;
        Nidhoggr_CreateAttachedAttackEffect(&boss->effectPool, &boss->rows[i].position, &v, boss);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotSequenceSixReveal(struct Nidhoggr *boss, int i)
{
    struct ContactCollider *collider;
    u32 mask;
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 6, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        collider =
            (struct ContactCollider *)(i * sizeof(struct ContactCollider) + (u32)boss + 0x66d8);
        mask = ~4;

        collider->flags &= mask;
        Sound_PlaySongChecked(0x3fe);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotSequenceSixHide(struct Nidhoggr *boss, int i)
{
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 6, 2, 6);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        Sound_PlaySongChecked(0x3ff);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
        Nidhoggr_DisablePartCollider(&boss->colliders[i]);
        (boss->partExtra + i)->flags |= 1;
    }
}

void AnimSprite_SelectGlyph(void *, void *, int);

void SceneAnimation_SetSlotFrameTwenty(struct Nidhoggr *boss, int i)
{
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        AnimSprite_SelectGlyph(&boss->rows[i], &boss->animHdr, 20);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
}

static const struct Pair sSevenEffectOffset = {0x01000140, 0xFFC0};

void Nidhoggr_CreateSeekingAttackEffect(void *, void *, void *, void *);

void SceneAnimation_UpdateSlotSequenceSevenEffect(struct Nidhoggr *boss, int i)
{
    switch (boss->rowInitFlag[i]) {
        case 0:
            boss->rows[i].flags &= ~1;
            Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 7, 2, 4);
            boss->rowInitFlag[i]++;
            boss->rowDoneFlag[i] = 0;
            break;
        case 1:
            if (boss->rowCounter[i] > 23) {
                struct Pair v;

                boss->rowInitFlag[i] = 2;
                v = sSevenEffectOffset;
                Nidhoggr_CreateSeekingAttackEffect(&boss->effectPool, &boss->rows[i].position, &v,
                                                   boss);
            }
            break;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotSequenceEightReveal(struct Nidhoggr *boss, int i)
{
    struct ContactCollider *collider;
    u32 mask;
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 8, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        collider =
            (struct ContactCollider *)(i * sizeof(struct ContactCollider) + (u32)boss + 0x66d8);
        mask = ~4;

        collider->flags &= mask;
        Sound_PlaySongChecked(0x3fe);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotSequenceEightHide(struct Nidhoggr *boss, int i)
{
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 8, 2, 6);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        Sound_PlaySongChecked(0x3ff);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
        Nidhoggr_DisablePartCollider(&boss->colliders[i]);
        (boss->partExtra + i)->flags |= 1;
    }
}

void SceneAnimation_SetSlotFrameThirtyOne(struct Nidhoggr *boss, int i)
{
    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        AnimSprite_SelectGlyph(&boss->rows[i], &boss->animHdr, 31);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
}

static const struct Pair sNineEffectOffset = {0x01000100, 0x40};

void Nidhoggr_CreateFallingAttackEffect(void *, void *, void *, void *);

void SceneAnimation_UpdateSlotSequenceNineEffect(struct Nidhoggr *boss, int i)
{
    struct Pair v;

    if (!boss->rowInitFlag[i]) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 9, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
        v = sNineEffectOffset;
        Nidhoggr_CreateFallingAttackEffect(&boss->effectPool, &boss->rows[i].position, &v, boss);
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr)) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

// Tentative interpretation: bit 0 hides the part visual; collider bit 2 disables it.

void ExplosionEffect_Create(void *, u32, u32, u32, u32);

static inline void AddPosition(const struct ContactPosition *offset,
                               struct ContactPosition *position)
{
    position->x = position->x + offset->x;
    position->y = position->y + offset->y;
    position->z = position->z + offset->z;
}

void Nidhoggr_HidePartWithExplosion(struct Nidhoggr *boss, s32 index)
{
    struct ContactPosition effect;
    if (boss->rowInitFlag[index] == 0) {
        boss->rows[index].flags |= 1;
        Nidhoggr_DisablePartCollider(&boss->colliders[index]);
        Nidhoggr_SetPartExtraFlags(&boss->partExtra[index], 1);
        effect.x = 0x100;
        effect.y = 0x80;
        effect.z = 0;
        AddPosition(&boss->rows[index].position, &effect);
        ExplosionEffect_Create(&effect, 0x10, 0, 0, 0);
        boss->rowDoneFlag[index] = 1;
        Nidhoggr_ChangeCompletedPartState(boss, index, 0);
    }
}

void SceneAnimation_UpdateSlotAnimation10(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0xa, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation11(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0xb, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation0(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation2(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 2, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation1(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 1, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation3(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 3, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation12(struct Nidhoggr *p, s32 i)
{
    if (p->rowInitFlag[i] == 0) {
        p->rows[i].flags &= ~1;
        Anim_SetKeyframes(&p->rows[i], &p->animHdr, 0xc, 2, 4);
        p->rowInitFlag[i]++;
        p->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&p->rows[i], &p->animHdr) != 0) {
        p->rowInitFlag[i] = 0xff;
        p->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation13(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0xd, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation14(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0xe, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation15(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0xf, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation16(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x10, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation17(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x11, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation18(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x12, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation19(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x13, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation20(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x14, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation21(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x15, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation22(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x16, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation23(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x17, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void SceneAnimation_UpdateSlotAnimation45(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2d, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void SceneAnimation_UpdateSlotAnimation46(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2e, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void Nidhoggr_UpdateLoopAnimation29(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x29, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void Nidhoggr_UpdateLoopAnimation2B(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2b, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void Nidhoggr_UpdateLoopAnimation2A(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2a, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void Nidhoggr_UpdateLoopAnimation2C(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2c, 1, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 1;
    }
    Anim_Step(&boss->rows[i], &boss->animHdr);
}

void Nidhoggr_UpdateOneShotAnimation2F(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x2f, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation30(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x30, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation31(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x31, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation32(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x32, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation33(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x33, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation34(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x34, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation35(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x35, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation36(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x36, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation37(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x37, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation15(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x15, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation39(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x39, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation3A(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x3a, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation18(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x18, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation19(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x19, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation1A(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1a, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdateOneShotAnimation1B(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1b, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation1C(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1c, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation1D(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1d, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation1E(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1e, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation1F(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x1f, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation20(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x20, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation21(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x21, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation22(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x22, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation23(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x23, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation24(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x24, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation25(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x25, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation26(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x26, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation28(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x28, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

void Nidhoggr_UpdatePartAnimation27(struct Nidhoggr *boss, s32 i)
{
    if (boss->rowInitFlag[i] == 0) {
        boss->rows[i].flags &= ~1;
        Anim_SetKeyframes(&boss->rows[i], &boss->animHdr, 0x27, 2, 4);
        boss->rowInitFlag[i]++;
        boss->rowDoneFlag[i] = 0;
    }
    if (Anim_Step(&boss->rows[i], &boss->animHdr) != 0) {
        boss->rowInitFlag[i] = 0xff;
        boss->rowDoneFlag[i] = 1;
    }
}

/* Tentative: called once per frame from Nidhoggr_Update. For each of the 26 parts it looks up
 * a callback in gNidhoggrPartStateCallbacks keyed by t->partState[i] and runs it
 * (or resets the row latches when there is none), blinks the row via rowBlink, then
 * repositions each row's offset (rows[i].position) and collider from t->pos plus constant offset
 * tables. confidence=low. */

extern void (*const gNidhoggrPartStateCallbacks[])(struct Nidhoggr *, s32);

void Nidhoggr_UpdatePartMotion(struct Nidhoggr *t)
{
    void **callback;
    s32 i;
    s32 j;
    struct ContactPosition *row21, *row20;
    struct ContactPosition *root, *origin, *anchor;
    for (i = 0; i <= 25; i++) {
        if (gNidhoggrPartStateCallbacks[t->partState[i]] == 0) {
            t->rows[i].flags |= 1;
            t->rowInitFlag[i] = 0;
            t->rowCounter[i] = 0;
            t->rowDoneFlag[i] = 1;
        } else {
            if (t->rowBlink[i] != 0) {
                t->rowBlink[i]--;
                if (i & 1)
                    t->rows[i].flags |= 0x200;
                else
                    t->rows[i].flags |= 0x400;
            } else {
                t->rows[i].flags &= ~0x600;
            }
            gNidhoggrPartStateCallbacks[t->partState[i]](t, i);
            t->rowCounter[i]++;
        }
    }
    for (i = 0, row21 = &t->rows[21].position, row20 = &t->rows[20].position, root = &t->pos;
         i <= 1; i++) {
        t->rows[i].position.x = root->x + gNidhoggrRootRowOffset->x;
        t->rows[i].position.y = root->y + gNidhoggrRootRowOffset->y;
        t->rows[i].position.z = root->z + gNidhoggrRootRowOffset->z;
        Collider_SetPosition(&t->colliders[i], root, 0);
        Collider_SetPosition(&t->attackColliders[i], root, 0);
    }
    for (i = 2, j = 0, origin = &t->pos; i <= 9; i++, j++) {
        t->rows[i].position.x = origin->x + j[gNidhoggrBodyRowOffsets].x;
        t->rows[i].position.y = origin->y + j[gNidhoggrBodyRowOffsets].y;
        t->rows[i].position.z = origin->z + j[gNidhoggrBodyRowOffsets].z;
        Collider_SetPosition(&t->colliders[i], &t->rows[i].position, 0);
    }
    for (i = 10, j = 0, origin = &t->pos; i <= 17; i++, j++) {
        t->rows[i].position.x = origin->x + j[gNidhoggrBodyRowOffsets].x;
        t->rows[i].position.y = origin->y + j[gNidhoggrBodyRowOffsets].y;
        t->rows[i].position.z = origin->z + j[gNidhoggrBodyRowOffsets].z;
        Collider_SetPosition(&t->colliders[i], &t->rows[i].position, 0);
    }
    for (i = 18, j = 0, origin = &t->pos; i <= 19; i++, j++) {
        t->rows[i].position.x = origin->x + j[gNidhoggrTailRowOffsets].x;
        t->rows[i].position.y = origin->y + j[gNidhoggrTailRowOffsets].y;
        t->rows[i].position.z = origin->z + j[gNidhoggrTailRowOffsets].z;
        Collider_SetPosition(&t->colliders[i], &t->rows[i].position, 0);
    }
    anchor = &t->pos;
    row21->x = anchor->x + gNidhoggrRow21Offset->x;
    row21->y = anchor->y + gNidhoggrRow21Offset->y;
    row21->z = anchor->z + gNidhoggrRow21Offset->z;
    row20->x = anchor->x + gNidhoggrRow20Offset->x;
    row20->y = anchor->y + gNidhoggrRow20Offset->y;
    row20->z = anchor->z + gNidhoggrRow20Offset->z;
    for (i = 22; i <= 23; i++) {
        t->rows[i].position.x = (&t->pos)->x + gNidhoggrRootRowOffset->x;
        t->rows[i].position.y = (&t->pos)->y + gNidhoggrRootRowOffset->y;
        t->rows[i].position.z = (&t->pos)->z + gNidhoggrRootRowOffset->z;
        Collider_SetPosition(&t->colliders[i], &t->rows[i].position, 0);
    }
    callback = (void **)t->paletteTransition;
    if (*callback != 0)
        Callback_InvokeActor(callback, *callback);
}

void SceneAnimation_UpdateSlotSequenceFourReveal(struct Nidhoggr *, s32);
void SceneAnimation_SetSlotFrameThirteen(struct Nidhoggr *, s32);
void SceneAnimation_UpdateSlotSequenceFourHide(struct Nidhoggr *, s32);

void (*const gNidhoggrPartStateCallbacks[])(struct Nidhoggr *, s32) = {
    NULL,
    SceneAnimation_UpdateSlotSequenceFourReveal,
    SceneAnimation_SetSlotFrameThirteen,
    SceneAnimation_UpdateSlotSequenceFiveEffect,
    SceneAnimation_UpdateSlotSequenceFourHide,
    Nidhoggr_HidePartWithExplosion,
    SceneAnimation_UpdateSlotSequenceSixReveal,
    SceneAnimation_SetSlotFrameTwenty,
    SceneAnimation_UpdateSlotSequenceSevenEffect,
    SceneAnimation_UpdateSlotSequenceSixHide,
    Nidhoggr_HidePartWithExplosion,
    SceneAnimation_UpdateSlotSequenceEightReveal,
    SceneAnimation_SetSlotFrameThirtyOne,
    SceneAnimation_UpdateSlotSequenceNineEffect,
    SceneAnimation_UpdateSlotSequenceEightHide,
    Nidhoggr_HidePartWithExplosion,
    SceneAnimation_UpdateSlotAnimation10,
    SceneAnimation_UpdateSlotAnimation11,
    SceneAnimation_UpdateSlotAnimation0,
    SceneAnimation_UpdateSlotAnimation2,
    SceneAnimation_UpdateSlotAnimation1,
    SceneAnimation_UpdateSlotAnimation3,
    SceneAnimation_UpdateSlotAnimation12,
    SceneAnimation_UpdateSlotAnimation13,
    SceneAnimation_UpdateSlotAnimation14,
    SceneAnimation_UpdateSlotAnimation15,
    SceneAnimation_UpdateSlotAnimation16,
    SceneAnimation_UpdateSlotAnimation17,
    SceneAnimation_UpdateSlotAnimation18,
    SceneAnimation_UpdateSlotAnimation19,
    SceneAnimation_UpdateSlotAnimation20,
    SceneAnimation_UpdateSlotAnimation21,
    SceneAnimation_UpdateSlotAnimation22,
    SceneAnimation_UpdateSlotAnimation23,
    Nidhoggr_UpdateOneShotAnimation18,
    Nidhoggr_UpdateOneShotAnimation19,
    Nidhoggr_UpdateOneShotAnimation1A,
    Nidhoggr_UpdateOneShotAnimation1B,
    Nidhoggr_UpdatePartAnimation1C,
    Nidhoggr_UpdatePartAnimation1D,
    Nidhoggr_UpdatePartAnimation1E,
    Nidhoggr_UpdatePartAnimation1F,
    Nidhoggr_UpdatePartAnimation20,
    Nidhoggr_UpdatePartAnimation21,
    Nidhoggr_UpdatePartAnimation22,
    Nidhoggr_UpdatePartAnimation23,
    Nidhoggr_UpdatePartAnimation24,
    Nidhoggr_UpdatePartAnimation25,
    Nidhoggr_UpdatePartAnimation26,
    Nidhoggr_UpdatePartAnimation27,
    Nidhoggr_UpdatePartAnimation28,
    SceneAnimation_UpdateSlotAnimation45,
    SceneAnimation_UpdateSlotAnimation46,
    Nidhoggr_UpdateLoopAnimation29,
    Nidhoggr_UpdateLoopAnimation2B,
    Nidhoggr_UpdateLoopAnimation2A,
    Nidhoggr_UpdateLoopAnimation2C,
    Nidhoggr_UpdateOneShotAnimation2F,
    Nidhoggr_UpdateOneShotAnimation30,
    Nidhoggr_UpdateOneShotAnimation31,
    Nidhoggr_UpdateOneShotAnimation32,
    Nidhoggr_UpdateOneShotAnimation33,
    Nidhoggr_UpdateOneShotAnimation34,
    Nidhoggr_UpdateOneShotAnimation35,
    Nidhoggr_UpdateOneShotAnimation36,
    Nidhoggr_UpdateOneShotAnimation37,
    Nidhoggr_UpdateOneShotAnimation15,
    Nidhoggr_UpdateOneShotAnimation39,
    Nidhoggr_UpdateOneShotAnimation3A,
};

void Bg_SetupLayers(int, int, void *, int, int, int, void *);

void Bg_SetPriority(u32, u32);

static inline void Or16(u32 m, u16 *p)
{
    *p |= m;
}

void Nidhoggr_InitBackgrounds(struct Nidhoggr *t)
{
    u32 index;
    t->bgScript = ScriptProc_Start(0xc091, 0xe356);
    index = 0;
    Bg_SetupLayers(2, 0, t->bgScript, 0, 0, 1, &index);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    Bg_SetPriority(3, 2);
    index = 2;
    Bg_SetupLayers(3, 0, t->bgScript, 0, 0, 1, &index);
    BgGfx_LoadTilemapSimple(1, 0, 0, 0, 0);
    Bg_EnableDisplay(DISPCNT_BG2_ON | DISPCNT_BG3_ON);
    t->bgScrollX = 0;
    t->bgScrollY = 0;
    t->bgMode = 0;
}

void BgGfx_LoadTilemapAtPosition(u32, s32, s32);

static inline s32 Shift5(s32 x)
{
    s32 r;
    if (x >= 0)
        r = x >> 5;
    else
        r = -((-x) >> 5);
    return r;
}

static inline void Project(struct ContactPosition *out, struct ContactPosition *v)
{
    s32 s, h;
    s32 x, z;
    x = v->x;
    z = v->z;
    out->x = Shift5((x - z) * 3);
    s = Shift5((x + z) * 3);
    h = Shift5(v->y * 3);
    out->y = s - h;
    out->z = s + h;
}

void Nidhoggr_UpdateBackgroundScroll(struct Nidhoggr *t)
{
    struct ContactPosition d;
    Project(&d, &t->pos);
    d.x = gCameraOrigin[0] - d.x;
    d.y = gCameraOrigin[1] + 10 - d.y;
    d.z = d.z - gCameraOrigin[2];
    t->bgScrollX = d.x;
    t->bgScrollY = d.y;
    BgGfx_LoadTilemapAtPosition(3, t->bgScrollX, t->bgScrollY);
    BgGfx_LoadTilemapAtPosition(1, t->bgScrollX, t->bgScrollY);
}

void SceneAnimation_SetSlotState(void *, u32, u32);

void Nidhoggr_SetBackgroundMode(struct Nidhoggr *t, u32 mode)
{
    if (t->bgMode != mode) {
        u32 index = mode;
        t->bgMode = mode;
        Bg_SetupLayers(2, 0, t->bgScript, 0, 0, 1, &index);
        BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
        if (t->bgMode) {
            SceneAnimation_SetSlotState(t, 0x15, 0x33);
            SceneAnimation_SetSlotState(t, 0x14, 0x34);
        } else {
            SceneAnimation_SetSlotState(t, 0x15, 0x10);
            SceneAnimation_SetSlotState(t, 0x14, 0x11);
        }
    }
}

extern const struct ContactPosition gNidhoggrTerrainCellPositions[];

void TerrainModifiers_RegisterCell(void *, u32, u32, s32, u32, u32);

static inline u32 CellIndex(s32 x, s32 z)
{
    if (x < 0 || z < 0 || x >= gTerrainWidth || z >= gTerrainHeight)
        return 0;
    return gTerrainMap->rows[z] + x;
}

void Nidhoggr_RegisterTerrainCells(struct Nidhoggr *t)
{
    if (!t->terrainCellsRegistered) {
        TerrainModifiers_RegisterCell(&t->terrainCells[0],
                                      CellIndex(gNidhoggrTerrainCellPositions[0].x >> 8,
                                                gNidhoggrTerrainCellPositions[0].z >> 8),
                                      0, gNidhoggrTerrainCellPositions[0].y >> 8, 0xff, 0x1000);
        TerrainModifiers_RegisterCell(&t->terrainCells[1],
                                      CellIndex(gNidhoggrTerrainCellPositions[1].x >> 8,
                                                gNidhoggrTerrainCellPositions[1].z >> 8),
                                      0, gNidhoggrTerrainCellPositions[1].y >> 8, 0xff, 0x1000);
        t->terrainCellsRegistered = 1;
    }
}

const struct ContactPosition gNidhoggrTerrainCellPositions[] = {{3328, 256, 2816},
                                                                {3584, 256, 2816}};

void TerrainModifiers_UnregisterCell(void *);

void Nidhoggr_UnregisterTerrainCells(struct Nidhoggr *p)
{
    if (p->terrainCellsRegistered) {
        p->terrainCellsRegistered = 0;
        TerrainModifiers_UnregisterCell(&p->terrainCells[0]);
        TerrainModifiers_UnregisterCell(&p->terrainCells[1]);
    }
}

void Nidhoggr_SetTerrainCellFlag40(struct Nidhoggr *p)
{
    p->terrainCells[0].flags |= 0x40;
    p->terrainCells[1].flags |= 0x40;
}

extern const struct ContactPosition gNidhoggrSparkSpread;

void SparkParticle_Spawn(struct ContactPosition *, u32, const void *, u32, u32, u32, u32, u32);

void Nidhoggr_EmitSparks(struct ContactPosition *pos)
{
    SparkParticle_Spawn(pos, 1, &gNidhoggrSparkSpread, 0x20, 3, 8, 2, 2);
}

const struct ContactPosition gNidhoggrSparkSpread = {32, 32, 32};

/* Collider-contact callback for Nidhoggr's grouped and independent body parts. */

/* The two grouped-health pools and their damage stages are indexed together. */

void Collision_CalculateDamageResponse(void *, void *);

void PlayerStats_AddContactHundredths(void *, void *, s32);

s32 sub_08249420(s32, s32);

void DamageNumberDisplay_Show(void *, s32, s32, void *, void *, s32);

void PaletteEffect_StartSpriteOverride(void *, s32, s32);

void Nidhoggr_CreateBurstEffects(void *, void *);

void Sound_PlaySong(u32);

void Sound_PlaySongChecked(u32);

static inline u8 *GetGroupStages(struct Nidhoggr *p)
{
    return &p->flags[3];
}

void Nidhoggr_ReceivePartContact(void *src, struct ContactCollider *c, struct Nidhoggr *input)
{
    struct Nidhoggr *t;
    u32 part;
    u32 slot = 0;
    u32 slotState = 0;
    s32 dmg;
    s32 total;
    s32 stage3Limit, stage2Limit, stage1Limit;

    t = input;
    Collision_CalculateDamageResponse(src, c);
    dmg = c->cost;
    PlayerStats_AddContactHundredths(src, c, t->optionS);
    part = (u32)c - (u32)&t->colliders[0];
    part /= sizeof(t->colliders[0]);
    if (t->rowBlink[part])
        return;
    t->rowBlink[part] = ((struct ContactCollider *)src)->responseValue;

    total = t->groupHp[0] + t->groupHp[1];
    if (part <= 1) {
        stage3Limit = t->optionY >> 2;
        stage2Limit = t->optionY >> 1;
        stage1Limit = (t->optionY * 3) >> 2;
        slot = part;
        if (t->groupHp[slot] <= 0)
            return;
        if (t->attackActive == 0) {
            Sound_PlaySongChecked(0x211);
            return;
        }
        t->groupHp[slot] -= dmg;
        if (t->groupHp[slot] < 0) {
            dmg += t->groupHp[slot];
            t->groupHp[slot] = 0;
        }
        total = t->groupHp[0] + t->groupHp[1];
        if (total <= 0 && t->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
            Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
        t->life -= dmg;
        if (t->life < total)
            t->life = total;
        if (t->life <= 0) {
            dmg += t->life;
            t->life = 0;
            if (t->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
        }
        gGameState->unk618 = t->life;
        if (dmg >= 0) {
            DamageNumberDisplay_Show(c, dmg, 0, &c->position, &c->offset, 1);
            PaletteEffect_StartSpriteOverride(&t->rows[part], 8, 1);
        }
        if (t->groupHp[slot] > 0) {
            if (slot)
                t->flags[2] &= 0xF7;
            else
                t->flags[2] &= 0xFB;
            if (dmg == 0)
                Sound_PlaySong(0x211);
            else
                Sound_PlaySongChecked(0x13E);
            if (c->costFlags & 4)
                Nidhoggr_EmitSparks((struct ContactPosition *)&c->x);
        } else {
            if (slot)
                t->flags[2] |= 8;
            else
                t->flags[2] |= 4;
            Sound_PlaySongChecked(0x1BB);
            Nidhoggr_CreateBurstEffects(&t->effectPool, &c->x);
        }
        if (t->groupHp[slot] > stage1Limit) {
            if (GetGroupStages(t)[slot])
                GetGroupStages(t)[slot] = 0;
            return;
        }
        if (t->groupHp[slot] > stage2Limit) {
            if (GetGroupStages(t)[slot] != 1)
                GetGroupStages(t)[slot] = 1;
            return;
        }
        if (t->groupHp[slot] > stage3Limit) {
            if (GetGroupStages(t)[slot] != 2)
                GetGroupStages(t)[slot] = 2;
            return;
        }
        if (t->groupHp[slot] > 0) {
            if (GetGroupStages(t)[slot] != 3)
                GetGroupStages(t)[slot] = 3;
            return;
        }
        if (GetGroupStages(t)[slot] != 4)
            GetGroupStages(t)[slot] = 4;
        return;
    }

    switch (t->mode) {
        case NIDHOGGR_BEHAVIOR_FIRST_PARTS:
        case NIDHOGGR_BEHAVIOR_SECOND_PHASE_TRANSITION:
        case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8:
            if ((part - 6) <= 3) {
                slot = part - 6;
                slotState = 5;
            } else if ((part - 14) <= 3) {
                slot = part - 10;
                slotState = 10;
            } else if (part == 19) {
                slot = 8;
                slotState = 15;
            } else {
                return;
            }
            break;
        case NIDHOGGR_BEHAVIOR_SECOND_PARTS:
        case NIDHOGGR_BEHAVIOR_SLOW_RETURN:
        case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_9:
            if ((part - 2) <= 3) {
                slot = part - 2;
                slotState = 5;
            } else if ((part - 10) <= 3) {
                slot = part - 6;
                slotState = 10;
            } else if (part == 18) {
                slot = 8;
                slotState = 15;
            } else {
                return;
            }
            break;
    }

    if (t->hp[slot] <= 0)
        return;
    t->hp[slot] -= dmg;
    if (t->hp[slot] <= 0) {
        dmg += t->hp[slot];
        t->hp[slot] = 0;
        t->partSequence[slot] = 0;
        SceneAnimation_SetSlotState(t, part, slotState);
        if ((u8)(t->state - 2) <= 1)
            t->posOffsetXVelocity = -0x600;
    } else {
        if (dmg == 0)
            Sound_PlaySong(0x211);
        else
            Sound_PlaySongChecked(0x13E);
        if (c->costFlags & 4)
            Nidhoggr_EmitSparks((struct ContactPosition *)&c->x);
    }
    t->life -= dmg;
    if (t->life < total)
        t->life = total;
    if (t->life <= 0) {
        dmg += t->life;
        t->life = 0;
        if (t->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
            Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
    }
    gGameState->unk618 = t->life;
    if (dmg >= 0) {
        DamageNumberDisplay_Show(c, dmg, 0, &c->position, &c->offset, 1);
        PaletteEffect_StartSpriteOverride(&t->rows[part], 8, 2);
    }
}

/* Tentative: sibling of Nidhoggr_ReceivePartContact (also assigned via Nidhoggr_InitParts's literal pool, used
 * once rather than five times), taking the same (task, index, damage) shape and operating
 * on t->groupHp[0]/groupHp[1] (0x728A/0x728C) and t->maxHp-derived scaling from t->optionY
 * (0x726C). 964 bytes; not attempted byte-for-byte this pass. confidence=low. */

/* Applies collider damage to Nidhoggr's two health groups or nine independent parts.
 * Damage is clamped against part and total health before displaying the hit. */

s32 Nidhoggr_ApplyPartDamage(struct ContactCollider *collider, s32 kind, s32 amount)
{
    struct Nidhoggr *p;
    u32 slot;
    s32 damage;
    u32 part;
    u32 slotState;
    if (kind)
        return 0;
    part = 0;
    slotState = 0;
    p = collider->owner;
    damage = amount;
    slot = (u32)collider - (u32)&p->colliders[0];
    slot /= sizeof(p->colliders[0]);
    if (slot <= 1) {
        s32 stage3Limit, stage2Limit, stage1Limit;
        u8 *stage;
        u32 next;
        stage3Limit = p->optionY >> 2;
        stage2Limit = p->optionY >> 1;
        stage1Limit = (p->optionY * 3) >> 2;
        part = slot;
        if (p->groupHp[slot] <= 0)
            return 0;
        p->groupHp[slot] -= damage;
        if (p->groupHp[slot] < 0) {
            damage += p->groupHp[slot];
            p->groupHp[slot] = 0;
        }
        if (p->groupHp[0] <= 0 && p->groupHp[1] <= 0 && p->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
            Nidhoggr_SetBehavior(p, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
        p->life -= damage;
        if (p->life <= 0) {
            damage += p->life;
            p->life = 0;
            if (p->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
                Nidhoggr_SetBehavior(p, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
        }
        gGameState->unk618 = p->life;
        if (damage > 0) {
            DamageNumberDisplay_Show(collider, damage, 0, &collider->position, &collider->offset,
                                     1);
            PaletteEffect_StartSpriteOverride(&p->rows[slot], 8, 1);
        }
        if (p->groupHp[part] > 0) {
            if (part)
                p->flags[2] &= ~8;
            else
                p->flags[2] &= ~4;
        } else {
            if (part)
                p->flags[2] |= 8;
            else
                p->flags[2] |= 4;
        }
        if (p->groupHp[part] > stage1Limit) {
            if (*(stage = GetGroupStages(p) + part)) {
                next = 0;
                goto setStage;
            }
        } else if (p->groupHp[part] > stage2Limit) {
            if (*(stage = GetGroupStages(p) + part) != 1) {
                next = 1;
                goto setStage;
            }
        } else if (p->groupHp[part] > stage3Limit) {
            if (*(stage = GetGroupStages(p) + part) != 2) {
                next = 2;
                goto setStage;
            }
        } else if (p->groupHp[part] > 0) {
            if (*(stage = GetGroupStages(p) + part) != 3) {
                next = 3;
                goto setStage;
            }
        } else {
            if (*(stage = GetGroupStages(p) + part) != 4) {
                next = 4;
                goto setStage;
            }
        }
        goto stageDone;
    setStage:
        *stage = next;
    stageDone:;
    } else {
        switch (p->mode) {
            case NIDHOGGR_BEHAVIOR_FIRST_PARTS:
            case NIDHOGGR_BEHAVIOR_SECOND_PHASE_TRANSITION:
            case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8:
                if (slot - 6 <= 3) {
                    part = slot - 6;
                    slotState = 5;
                } else if (slot - 14 <= 3) {
                    part = slot - 10;
                    slotState = 10;
                } else if (slot == 19) {
                    part = 8;
                    slotState = 15;
                } else
                    return 0;
                break;
            case NIDHOGGR_BEHAVIOR_SECOND_PARTS:
            case NIDHOGGR_BEHAVIOR_SLOW_RETURN:
            case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_9:
                if (slot - 2 <= 3) {
                    part = slot - 2;
                    slotState = 5;
                } else if (slot - 10 <= 3) {
                    part = slot - 6;
                    slotState = 10;
                } else if (slot == 18) {
                    part = 8;
                    slotState = 15;
                } else
                    return 0;
                break;
        }
        if (p->hp[part] <= 0)
            return 0;
        p->hp[part] -= damage;
        if (p->hp[part] <= 0) {
            damage += p->hp[part];
            p->hp[part] = 0;
            p->partSequence[part] = 0;
            SceneAnimation_SetSlotState(p, slot, slotState);
            if ((u8)(p->state - 2) <= 1)
                p->posOffsetXVelocity = -0x600;
        }
        p->life -= damage;
        if (p->life <= 0) {
            damage += p->life;
            p->life = 0;
            if (p->mode != NIDHOGGR_BEHAVIOR_TIMED_ATTACK)
                Nidhoggr_SetBehavior(p, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
        }
        gGameState->unk618 = p->life;
        if (damage > 0) {
            DamageNumberDisplay_Show(collider, damage, 0, &collider->position, &collider->offset,
                                     1);
            PaletteEffect_StartSpriteOverride(&p->rows[slot], 8, 2);
        }
    }
    return 1;
}

/* Initialize Nidhoggr's part animations, attack/body colliders, target records,
 * and the time-dependent palette used by part 21. */

static const u8 sNidhoggrInitialSlotStates[] = {0x12, 0x14, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                                0x0,  0x0,  0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                                0x11, 0x10, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};

static const u8 sNidhoggrZeroVector[] = {0, 0, 0, 0, 0, 0, 0, 0};

/* The reader sees these through non-const declarations, as in the ROM: with const ones
 * agbcc reuses the loaded words across its calls. The const definitions after it draw
 * agbcc's "const declaration follows non-const" warning; a conforming compiler rejects
 * the pair, so UBFIX declares them const. */
#ifdef UBFIX
extern const struct ContactPosition gNidhoggrSegmentColliderOffset, gNidhoggrSegmentColliderBounds;
extern const struct ContactPosition gNidhoggrPart0ColliderOffset, gNidhoggrPart0ColliderBounds;
extern const struct ContactPosition gNidhoggrPart1ColliderOffset, gNidhoggrPart1ColliderBounds;
#else
extern struct ContactPosition gNidhoggrSegmentColliderOffset, gNidhoggrSegmentColliderBounds;
extern struct ContactPosition gNidhoggrPart0ColliderOffset, gNidhoggrPart0ColliderBounds;
extern struct ContactPosition gNidhoggrPart1ColliderOffset, gNidhoggrPart1ColliderBounds;
#endif

void AnimSprite_InitLinked(void *, void *, u32, u32, u32, u32, s32, const void *);

void TargetRegistry_RegisterSceneActor(void *, void *, void *);

void Collider_SetBodyProperties(void *, u32, u32, u32);

void Collider_SetAttackProperties(void *, s32, s32, u32, u32, s32);

void TimePalette_InitTransition(void *, void *, void *, void *);

s32 Nidhoggr_ApplyPartDamage(struct ContactCollider *collider, s32 kind, s32 amount);

static inline void Nidhoggr_MaskPartFlags(struct ContactCollider *p, u32 mask)
{
    p->flags &= mask;
}

static inline void Nidhoggr_AddTargetFlags(u32 *p, u32 mask)
{
    *p |= mask;
}

void Nidhoggr_InitParts(void *arg0)
{
    struct Nidhoggr *t = arg0;
    struct AnimSpriteResource *src;
    s32 i;
    struct AnimSprite *row;
    struct MotionTarget *target;
    struct ContactCollider *collider;
    u32 damage;
    u32 partAttributes = 0x120;
    void *noOffset;
    u32 extent;
    u32 bodyOffset;
    u32 attackOffset;
    u32 address;
    u32 flags;
    void (*receiveContact)(void *, struct ContactCollider *, struct Nidhoggr *) =
        Nidhoggr_ReceivePartContact;
    src = ScriptProc_Start(0xcb05, 0x546b);
    t->animHdr = *src;
    ResourceHeader_Relocate(&t->animHdr, src);
    i = 0;
    noOffset = sNidhoggrZeroVector;
    extent = 16;
    for (row = t->rows, target = t->partExtra; i <= 25; row++, target++, i++) {
        AnimSprite_InitLinked(row, &t->animHdr, 0, 1, 2, 2, 60, noOffset);
        SceneAnimation_SetSlotState(t, i, sNidhoggrInitialSlotStates[i]);
        t->rowBlink[i] = 0;
        Collider_Init(&t->attackColliders[i], t->actorId, 0x2005, 0, extent, noOffset, noOffset);
        collider = &t->colliders[i];
        Collider_Init(collider, t->actorId, 0x4005, 0, extent, noOffset, noOffset);
        Collider_Refresh(collider);
        TargetRegistry_RegisterSceneActor(target, collider, Nidhoggr_ApplyPartDamage);
        Nidhoggr_AddTargetFlags(&target->flags, 1);
    }
    damage = t->optionD >> 1;
    bodyOffset = (u32)&t->colliders[0];
    bodyOffset -= (u32)t;
    collider = (void *)((u8 *)t + bodyOffset);
    collider->bounds = gNidhoggrPart0ColliderBounds;
    collider->offset = gNidhoggrPart0ColliderOffset;
    Nidhoggr_MaskPartFlags(collider, ~4);
    Collider_SetBodyProperties(collider, damage, 0x120, 16);
    Collider_SetCallback(collider, Nidhoggr_ReceivePartContact, t);
    {
        struct ContactCollider *collider;
        attackOffset = (u32)&t->attackColliders[0];
        attackOffset -= (u32)t;
        collider = (void *)((u8 *)t + attackOffset);
        collider->bounds = gNidhoggrPart0ColliderBounds;
        collider->offset = gNidhoggrPart0ColliderOffset;
        Nidhoggr_MaskPartFlags(collider, ~4);
        Collider_SetAttackProperties(collider, 10, 10, 0, 0x40000, 30);
        Collider_SetCallback(collider, 0, 0);
    }
    {
        struct ContactCollider *collider;
        collider = &t->colliders[1];
        collider->bounds = gNidhoggrPart1ColliderBounds;
        collider->offset = gNidhoggrPart1ColliderOffset;
        Nidhoggr_MaskPartFlags(collider, ~4);
        bodyOffset += sizeof(*collider);
        bodyOffset += (u32)t;
        Collider_SetBodyProperties((void *)bodyOffset, damage, 0x120, 16);
        Collider_SetCallback((void *)bodyOffset, Nidhoggr_ReceivePartContact, t);
    }
    {
        struct ContactCollider *collider;
        collider = &t->attackColliders[1];
        collider->bounds = gNidhoggrPart1ColliderBounds;
        collider->offset = gNidhoggrPart1ColliderOffset;
        Nidhoggr_MaskPartFlags(collider, ~4);
        attackOffset += sizeof(*collider);
        address = (u32)t + attackOffset;
        attackOffset = address;
        Collider_SetAttackProperties((void *)attackOffset, 10, 10, 0, 0x40000, 30);
        Collider_SetCallback((void *)attackOffset, 0, 0);
    }
    damage = t->optionD;
    collider = &t->colliders[2];
    flags = 0x1008;
    for (i = 7; i >= 0; collider++, i--) {
        collider->bounds = gNidhoggrSegmentColliderBounds;
        collider->offset = gNidhoggrSegmentColliderOffset;
        collider->flags |= flags;
        Collider_SetBodyProperties(collider, damage, 0x120, 16);
        Collider_SetCallback(collider, receiveContact, t);
    }
    collider = &t->colliders[10];
    flags = 0x1008;
    for (i = 7; i >= 0; collider++, i--) {
        collider->bounds = gNidhoggrSegmentColliderBounds;
        collider->offset = gNidhoggrSegmentColliderOffset;
        Collider_SetBodyProperties(collider, damage, 0x120, 16);
        Collider_SetCallback(collider, receiveContact, t);
        collider->flags |= flags;
    }
    {
        struct ContactCollider *collider = &t->colliders[18];
        u32 flags = 0x1008;
        for (i = 1; i >= 0;) {
            collider->bounds = gNidhoggrSegmentColliderBounds;
            collider->offset = gNidhoggrSegmentColliderOffset;
            Collider_SetBodyProperties(collider, damage, partAttributes, 16);
            Collider_SetCallback(collider, receiveContact, t);
            collider->flags |= flags;
            collider++;
            if (--i < 0) {
                TimePalette_InitTransition(t->paletteTransition, gPaletteBankData + 0x3500,
                                           gPaletteBankData + 0x3560, gPaletteBankData + 0x3580);
                t->rows[21].paletteBank = 0xf1a3;
                /* This palette aliases packed status storage; its layout is unresolved. */
                t->rows[21].palette = (u16 *)&t->rowBlink[18];
            }
        }
    }
}

/* Defined after Nidhoggr_InitParts (see the declarations above it). */
const struct ContactPosition gNidhoggrSegmentColliderOffset = {171, 128, 0};
const struct ContactPosition gNidhoggrSegmentColliderBounds = {96, 128, 96};
const struct ContactPosition gNidhoggrPart0ColliderOffset = {2400, 384, 1152};
const struct ContactPosition gNidhoggrPart0ColliderBounds = {96, 128, 96};
const struct ContactPosition gNidhoggrPart1ColliderOffset = {2720, 384, 1152};
const struct ContactPosition gNidhoggrPart1ColliderBounds = {48, 128, 48};

void Anim_Remove(void *);

void Collider_Remove(void *);

void SceneLink_RemoveNode(void *);

void Nidhoggr_DestroyParts(struct Nidhoggr *p)
{
    s32 i;
    for (i = 0; i < 26; i++) {
        Anim_Remove(&p->rows[i]);
        Collider_Remove(&p->colliders[i]);
        SceneLink_RemoveNode(&p->partExtra[i]);
    }
}

extern const struct ContactPosition gNidhoggrSuspendedObjectPosition;

extern const struct ContactPosition gNidhoggrSuspendedColliderBounds,
    gNidhoggrSuspendedColliderOffset;

void Nidhoggr_InitSuspendedObject(struct Nidhoggr *t)
{
    struct DisplaySequenceSprite *sprite;
    u32 h;
    u8 bz;
    AnimData_Load(&t->suspendedAnim, 0xc7f0);
    AnimData_SelectPaletteBank(&t->suspendedAnim, 0x1a3);
    sprite = &t->suspendedSprite;
    Sprite_Init(sprite, &t->suspendedAnim, 0);
    sprite->flags |= 1;
    bz = 0;
    sprite->frame = 0;
    t->suspendedSprite.position = gNidhoggrSuspendedObjectPosition;
    t->suspendedState = 0;
    t->terrainCellsRegistered = bz;
    t->suspendedTimer = 0;
    h = t->attackPower >> 1;
    Collider_Init(&t->suspendedCollider, t->actorId, 0x2001, 0, 16,
                  (void *)&gNidhoggrSuspendedColliderBounds,
                  (void *)&gNidhoggrSuspendedColliderOffset);
    Collider_SetAttackProperties(&t->suspendedCollider, h, 10, 0, 0x40000, 30);
    Collider_SetCallback(&t->suspendedCollider, NULL, NULL);
}

const struct ContactPosition gNidhoggrSuspendedObjectPosition = {3520, -832, 2688};
const struct ContactPosition gNidhoggrSuspendedColliderBounds = {256, 128, 256};
const struct ContactPosition gNidhoggrSuspendedColliderOffset = {256, 512, 256};

void Nidhoggr_DestroySuspendedObjectSprite(struct Nidhoggr *p)
{
    Sprite_Remove(&p->suspendedSprite);
}

void Nidhoggr_StartSuspendedObjectDescent(struct Nidhoggr *p)
{
    if (p->suspendedState == 0) {
        p->suspendedState = 1;
        p->suspendedTimer = 0;
    }
}

void Nidhoggr_StartSuspendedObjectRetraction(struct Nidhoggr *p)
{
    if (p->suspendedState == 4 || p->suspendedState == 6) {
        p->suspendedState = 7;
        p->suspendedTimer = 0;
    }
}

void Nidhoggr_StartSuspendedObjectShake(struct Nidhoggr *p)
{
    if (p->suspendedState == 4) {
        p->suspendedState = 5;
        p->suspendedTimer = 0;
    }
}

u32 Nidhoggr_IsSuspendedObjectReady(struct Nidhoggr *p)
{
    return p->suspendedState == 4;
}

u32 Nidhoggr_IsSuspendedObjectHidden(struct Nidhoggr *p)
{
    return p->suspendedState == 0;
}

/* Tentative: the suspended object's per-frame state machine (states advanced by the
 * Nidhoggr_Start.../Is...SuspendedObject helpers). A 9-case switch over t->suspendedState
 * (0x71BC) manipulating t->suspendedSprite's flags and a "jitter" pair of s16 fields at
 * t->suspendedBasePosX/+2 (0x7158/0x715A), the collider at t->suspendedCollider, and
 * t->suspendedTimer (0x71C0); case 6 adds per-tick offsets from a small table
 * (gNidhoggrSuspendedShakeOffsets) keyed by suspendedTimer & 7; cases 1 and 8 call
 * Nidhoggr_CreateThreePointBurst(gNidhoggrSuspendedBurstPosition). A full decode of the logic was written
 * (see git history/notes) but only reached 48.5% fuzzy -- the compiler keeps the task
 * pointer directly in a register and indexes the jitter pair through it rather than via
 * a separate pointer variable, which this draft did not reproduce. confidence=low. */

extern const struct ContactPosition gNidhoggrSuspendedBurstPosition;

extern const struct ContactPosition gNidhoggrSuspendedShakeOffsets[];

void Nidhoggr_CreateThreePointBurst(const void *);

void Nidhoggr_UpdateSuspendedObject(struct Nidhoggr *t)
{
    struct DisplaySequenceSprite *sp;
    switch (t->suspendedState) {
        case 0:
            t->suspendedSprite.flags |= 1;
            break;
        case 1:
            sp = &t->suspendedSprite;
            sp->flags &= ~1;
            sp->frame = 1;
            t->suspendedSprite.position.x = 0xdc0;
            t->suspendedSprite.position.y = 0xfcc0;
            t->suspendedSprite.position.z = 0xa80;
            t->suspendedState++;
            t->suspendedTimer = 0x14;
            Nidhoggr_CreateThreePointBurst(&gNidhoggrSuspendedBurstPosition);
            break;
        case 2:
            t->suspendedSprite.position.y += 0x33;
            if (t->suspendedSprite.position.y > -0x140)
                t->suspendedSprite.position.y = 0xfec0;
            if ((s16)--t->suspendedTimer <= 0)
                t->suspendedState++;
            break;
        case 3: {
            struct DisplaySequenceSprite *sp2 = &t->suspendedSprite;
            sp2->frame = 0;
        }
            Collider_Refresh(&t->suspendedCollider);
            Collider_SetPosition(&t->suspendedCollider, &t->suspendedSprite.position, 0);
            t->suspendedState++;
            Sound_PlaySongChecked(0x1be);
            break;
        case 4:
            break;
        case 5:
            t->suspendedTimer = 0;
            t->suspendedState++;
            break;
        case 6: {
            u32 i = t->suspendedTimer & 7;
            const struct ContactPosition *tab = gNidhoggrSuspendedShakeOffsets;
            const struct ContactPosition *e;
            e = tab + i;
            t->suspendedSprite.position.x = 0xdc0 + e->x;
            t->suspendedSprite.position.z = 0xa80 + e->z;
            t->suspendedTimer++;
            break;
        }
        case 7: {
            struct DisplaySequenceSprite *sp3 = &t->suspendedSprite;
            sp3->frame = 1;
        }
            t->suspendedState++;
            break;
        case 8:
            t->suspendedSprite.position.y -= 0x33;
            if (t->suspendedSprite.position.y < -0x340) {
                t->suspendedSprite.flags |= 1;
                t->suspendedSprite.position.y = 0xfcc0;
                t->suspendedState = 0;
                Nidhoggr_CreateThreePointBurst(&gNidhoggrSuspendedBurstPosition);
            }
            break;
    }
}

const struct ContactPosition gNidhoggrSuspendedBurstPosition = {3712, 0, 2944};
const struct ContactPosition gNidhoggrSuspendedShakeOffsets[] = {
    {-32, 0, 0}, {16, 0, -16}, {-16, 0, 16},  {0, 0, -32},
    {0, 0, 32},  {32, 0, 0},   {-16, 0, -16}, {16, 0, 16}};

/* Restore a completed part's body and attack colliders from the same bounds and offset.
 * The background mode selects which part's pair is copied. The active flag controls
 * the collision flags on the part tracked by each callback. */

#define NIDHOGGR_LOAD_PART_RANGES(collider, boundsOut, offsetOut, boundsData, offsetData)          \
    do {                                                                                           \
        (boundsOut) = &(boundsData);                                                               \
        (collider)->bounds = *(boundsOut);                                                         \
        (offsetOut) = &(offsetData);                                                               \
        (collider)->offset = *(offsetOut);                                                         \
    } while (0)

extern const struct ContactPosition gNidhoggrFirstRangesPart1Offset,
    gNidhoggrFirstRangesPart1Bounds, gNidhoggrFirstRangesPart0Offset,
    gNidhoggrFirstRangesPart0Bounds;

// confidence=low: restores first-part collider ranges after the completion state.

void Nidhoggr_RestoreFirstPartRanges(struct Nidhoggr *p)
{
    struct ContactCollider *collider;
    const struct ContactPosition *bounds, *offset;
    if (p->bgMode) {
        if (Nidhoggr_ChangeCompletedPartState(p, 0, 0x37)) {
            collider = &p->colliders[1];
            NIDHOGGR_LOAD_PART_RANGES(collider, bounds, offset, gNidhoggrFirstRangesPart1Bounds,
                                      gNidhoggrFirstRangesPart1Offset);
            collider = &p->attackColliders[1];
            collider->bounds = *bounds;
            collider->offset = *offset;
        }
    } else {
        if (Nidhoggr_ChangeCompletedPartState(p, 0, 0x12)) {
            collider = &p->colliders[0];
            NIDHOGGR_LOAD_PART_RANGES(collider, bounds, offset, gNidhoggrFirstRangesPart0Bounds,
                                      gNidhoggrFirstRangesPart0Offset);
            collider = &p->attackColliders[0];
            collider->bounds = *bounds;
            collider->offset = *offset;
        }
    }
    if (p->active) {
        Nidhoggr_DisablePartCollider(&p->colliders[0]);
        Nidhoggr_DisablePartCollider(&p->attackColliders[0]);
        Nidhoggr_SetPartExtraFlags(&p->partExtra[0], 1);
    } else {
        struct ContactCollider *first = &p->colliders[0];
        s32 mask = ~4;
        first->flags &= mask;
        Nidhoggr_MaskPartFlags(&p->attackColliders[0], mask);
    }
}

const struct ContactPosition gNidhoggrFirstRangesPart1Offset = {4032, 384, -128};
const struct ContactPosition gNidhoggrFirstRangesPart1Bounds = {48, 128, 48};
const struct ContactPosition gNidhoggrFirstRangesPart0Offset = {2400, 384, 1152};
const struct ContactPosition gNidhoggrFirstRangesPart0Bounds = {96, 128, 96};

extern const struct ContactPosition gNidhoggrSecondRangesPart0Offset,
    gNidhoggrSecondRangesPart0Bounds, gNidhoggrSecondRangesPart1Offset,
    gNidhoggrSecondRangesPart1Bounds;

// confidence=low: restores second-part collider ranges after the completion state.

void Nidhoggr_RestoreSecondPartRanges(struct Nidhoggr *p)
{
    struct ContactCollider *collider;
    const struct ContactPosition *bounds, *offset;
    if (p->bgMode) {
        if (Nidhoggr_ChangeCompletedPartState(p, 1, 0x35)) {
            collider = &p->colliders[0];
            NIDHOGGR_LOAD_PART_RANGES(collider, bounds, offset, gNidhoggrSecondRangesPart0Bounds,
                                      gNidhoggrSecondRangesPart0Offset);
            collider = &p->attackColliders[0];
            collider->bounds = *bounds;
            collider->offset = *offset;
        }
    } else {
        if (Nidhoggr_ChangeCompletedPartState(p, 1, 0x14)) {
            collider = &p->colliders[1];
            NIDHOGGR_LOAD_PART_RANGES(collider, bounds, offset, gNidhoggrSecondRangesPart1Bounds,
                                      gNidhoggrSecondRangesPart1Offset);
            collider = &p->attackColliders[1];
            collider->bounds = *bounds;
            collider->offset = *offset;
        }
    }
    if (p->active) {
        Nidhoggr_DisablePartCollider(&p->colliders[1]);
        Nidhoggr_DisablePartCollider(&p->attackColliders[1]);
        Nidhoggr_SetPartExtraFlags(&p->partExtra[1], 1);
    } else {
        struct ContactCollider *first = &p->colliders[1];
        s32 mask = ~4;
        first->flags &= mask;
        Nidhoggr_MaskPartFlags(&p->attackColliders[1], mask);
    }
}

const struct ContactPosition gNidhoggrSecondRangesPart0Offset = {4032, 384, -448};
const struct ContactPosition gNidhoggrSecondRangesPart0Bounds = {96, 128, 96};
const struct ContactPosition gNidhoggrSecondRangesPart1Offset = {2720, 384, 1152};
const struct ContactPosition gNidhoggrSecondRangesPart1Bounds = {48, 128, 48};

void Nidhoggr_StartFirstPartAction(struct Nidhoggr *p)
{
    if (p->bgMode != 0)
        Nidhoggr_ChangeCompletedPartState(p, 0, 0x38);
    else
        Nidhoggr_ChangeCompletedPartState(p, 0, 0x13);
    Nidhoggr_DisablePartCollider(&p->colliders[0]);
    Nidhoggr_DisablePartCollider(&p->attackColliders[0]);
    Nidhoggr_SetPartExtraFlags(&p->partExtra[0], 1);
}

void Nidhoggr_StartSecondPartAction(struct Nidhoggr *p)
{
    if (p->bgMode != 0)
        Nidhoggr_ChangeCompletedPartState(p, 1, 0x36);
    else
        Nidhoggr_ChangeCompletedPartState(p, 1, 0x15);
    Nidhoggr_DisablePartCollider(&p->colliders[1]);
    Nidhoggr_DisablePartCollider(&p->attackColliders[1]);
    Nidhoggr_SetPartExtraFlags(&p->partExtra[1], 1);
}

void Nidhoggr_ResetPart22Animation(struct Nidhoggr *p)
{
    Nidhoggr_ChangeCompletedPartState(p, 0x16, 0);
}

void Nidhoggr_ResetPart23Animation(struct Nidhoggr *p)
{
    Nidhoggr_ChangeCompletedPartState(p, 0x17, 0);
}

extern u16 gEffectRandomSamples[];

void Nidhoggr_SelectRandomPart22Animation(struct Nidhoggr *p)
{
    u8 *c;
    u16 t;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    t = gEffectRandomSamples[gEffectRandomTableIndex];
    c = &p->flags[7];
    *c = (t & 3) + (1 + *c);
    if (*c > 5)
        *c = 0;
    if (p->bgMode)
        Nidhoggr_ChangeCompletedPartState(p, 0x16, *c + 0x3f);
    else
        Nidhoggr_ChangeCompletedPartState(p, 0x16, *c + 0x16);
}

void Nidhoggr_SelectRandomPart23Animation(struct Nidhoggr *p)
{
    u8 *c;
    u16 t;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    t = gEffectRandomSamples[gEffectRandomTableIndex];
    c = &p->flags[8];
    *c = (t & 3) + (1 + *c);
    if (*c > 5)
        *c = 0;
    if (p->bgMode)
        Nidhoggr_ChangeCompletedPartState(p, 0x17, *c + 0x39);
    else
        Nidhoggr_ChangeCompletedPartState(p, 0x17, *c + 0x1c);
}

void Nidhoggr_SelectRandomPart22AlternateAnimation(struct Nidhoggr *p)
{
    u8 *c;
    u16 t;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    t = gEffectRandomSamples[gEffectRandomTableIndex];
    c = &p->flags[7];
    *c = (t & 3) + (1 + *c);
    if (*c > 5)
        *c = 0;
    Nidhoggr_ChangeCompletedPartState(p, 0x16, *c + 0x22);
}

void Nidhoggr_SelectRandomPart23AlternateAnimation(struct Nidhoggr *p)
{
    u8 *c;
    u16 t;
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    t = gEffectRandomSamples[gEffectRandomTableIndex];
    c = &p->flags[8];
    *c = (t & 3) + (1 + *c);
    if (*c > 5)
        *c = 0;
    Nidhoggr_ChangeCompletedPartState(p, 0x17, *c + 0x2a);
}

void Nidhoggr_SetPart23SpecialAnimation(struct Nidhoggr *p)
{
    Nidhoggr_ChangeCompletedPartState(p, 0x17, 0x32);
}

static inline s32 Random2(void)
{
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 1023;
    return gEffectRandomSamples[gEffectRandomTableIndex];
}

void Nidhoggr_PlayNearbyRandomSound(struct ContactPosition *pos)
{
    struct ContactPosition d;
    d.x = pos->x - gGameState->positionX;
    d.z = pos->z - gGameState->positionZ;
    if (d.x < 0)
        d.x = -d.x;
    if (d.z < 0)
        d.z = -d.z;
    if (d.x <= 0x900 && d.z <= 0xc00) {
        if (Random2() > 0x7fff)
            Sound_PlaySongChecked(0x1c0);
        else
            Sound_PlaySongChecked(0x1bf);
    }
}

/* Tentative: called once per frame from Nidhoggr_Update, drives a death-flash effect while
 * t->flags[1] (0x724D) counts down (Blend_SetAlpha from a fade table gNidhoggrDamageFlashAlphas, toggling
 * bg blend bits in gDispCntShadow, and refreshing t->timedCollider at 0x5DFC), otherwise
 * sets bits in t->flags[2] (0x724E). Calls Nidhoggr_RestoreFirstPartRanges and
 * Nidhoggr_RestoreSecondPartRanges for part completion further down.
 * 564 bytes; not attempted byte-for-byte this pass. confidence=low. */

extern const u8 gNidhoggrPartAnimationDelays[];

extern const u8 gNidhoggrDamageFlashAlphas[];

void Nidhoggr_UpdateDamageFlashAndPartAnimations(struct Nidhoggr *t)
{
    u16 *g;
    u32 m;
    if (t->flags[1]) {
        s32 n = 0x1e - t->flags[1];
        if (n <= 0xf) {
            Or16(0x200, &gDispCntShadow);
            Blend_SetAlpha(1, 0x10, gNidhoggrDamageFlashAlphas[n]);
            Collider_Refresh(&t->timedCollider);
        } else {
            t->flags[2] |= 0x10;
            g = &gDispCntShadow;
            m = ~0x200;
            *g = *g & m;
        }
        t->flags[2] |= 3;
        t->flags[1]--;
    } else {
        {
            u16 *g = &gDispCntShadow;
            u32 m = ~0x200;
            *g = *g & m;
        }
    }
    if (t->flags[2] & 4) {
        t->flags[2] &= ~1;
        Nidhoggr_StartFirstPartAction(t);
    } else {
        Nidhoggr_RestoreFirstPartRanges(t);
    }
    if (t->flags[2] & 8) {
        t->flags[2] &= ~2;
        Nidhoggr_StartSecondPartAction(t);
    } else {
        Nidhoggr_RestoreSecondPartRanges(t);
    }
    if (t->flags[2] & 0x10) {
        Nidhoggr_SetPart23SpecialAnimation(t);
    } else if (t->flags[2] & 1) {
        Nidhoggr_SelectRandomPart22AlternateAnimation(t);
        t->flags[2] &= ~1;
    } else {
        switch (t->flags[3]) {
            case 0:
                Nidhoggr_ResetPart22Animation(t);
                break;
            case 1:
            case 2:
            case 3:
                if (t->flags[5]) {
                    Nidhoggr_ResetPart22Animation(t);
                    t->flags[5]--;
                } else {
                    Nidhoggr_SelectRandomPart22Animation(t);
                    Nidhoggr_PlayNearbyRandomSound((struct ContactPosition *)&t->colliders[0].x);
                    t->flags[5] = gNidhoggrPartAnimationDelays[t->flags[3]];
                }
                break;
            case 4:
                Nidhoggr_ResetPart22Animation(t);
                break;
        }
    }
    if (t->flags[2] & 0x10) {
        t->flags[2] &= ~0x10;
        Nidhoggr_ResetPart23Animation(t);
    } else if (t->flags[2] & 2) {
        Nidhoggr_SelectRandomPart23AlternateAnimation(t);
        t->flags[2] &= ~2;
    } else {
        switch (t->flags[4]) {
            case 0:
                Nidhoggr_ResetPart23Animation(t);
                break;
            case 1:
            case 2:
            case 3:
                if (t->flags[6]) {
                    Nidhoggr_ResetPart23Animation(t);
                    t->flags[6]--;
                } else {
                    Nidhoggr_SelectRandomPart23Animation(t);
                    Nidhoggr_PlayNearbyRandomSound((struct ContactPosition *)&t->colliders[1].x);
                    t->flags[6] = gNidhoggrPartAnimationDelays[t->flags[4]];
                }
                break;
            case 4:
                Nidhoggr_ResetPart23Animation(t);
                break;
        }
    }
}

const u8 gNidhoggrPartAnimationDelays[] = {0, 50, 20, 5};
const u8 gNidhoggrDamageFlashAlphas[] = {10, 16, 16, 14, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};

void Nidhoggr_InitBobbingMotion(struct Nidhoggr *p, s32 x, s32 y)
{
    p->posOffsetX = (p->pos.x - x) << 8;
    p->swayX = 0;
    p->posOffsetZ = (p->pos.z - y) << 8;
    p->posOffsetXVelocity = 0x30;
    p->swayXVelocity = 0x88;
    p->posOffsetZVelocity = 0x400;
}

void Nidhoggr_InitRelativeMotion(struct Nidhoggr *p, s32 x, s32 y)
{
    p->posOffsetX = (p->pos.x - x) << 8;
    p->swayX = 0;
    p->posOffsetZ = (p->pos.z - y) << 8;
    p->posOffsetXVelocity = 0;
    p->posOffsetZVelocity = -0x400;
}

void Nidhoggr_UpdateAnchoredSway(struct Nidhoggr *t, s32 cx, s32 cz)
{
    s32 x, z;
    t->swayX += t->swayXVelocity;
    if (t->swayXVelocity < 0) {
        if (t->swayX < -0x1000) {
            t->swayX = -0x1000;
            t->swayXVelocity = 0x88;
        }
    } else if (t->swayX > 0x1000) {
        t->swayX = 0x1000;
        t->swayXVelocity = -0x88;
    }
    t->posOffsetZ += t->posOffsetZVelocity;
    if (t->posOffsetZVelocity < 0) {
        if (t->posOffsetZ < -0x18000)
            t->posOffsetZVelocity = 0x400;
    } else if (t->posOffsetZ > 0x18000)
        t->posOffsetZVelocity = -0x400;
    x = t->posOffsetX + t->swayX;
    z = t->posOffsetZ;
    if (x > 0)
        x = 0;
    t->pos.x = cx + (x >> 8);
    t->pos.z = cz + (z >> 8);
}

void Nidhoggr_UpdateHorizontalSway(struct Nidhoggr *p)
{
    p->swayX += p->swayXVelocity;
    if (p->swayXVelocity < 0) {
        if (p->swayX < -0x1000) {
            p->swayX = -0x1000;
            p->swayXVelocity = 0x88;
        }
    } else {
        if (p->swayX > 0x1000) {
            p->swayX = 0x1000;
            p->swayXVelocity = -0x88;
        }
    }
}

void Nidhoggr_UpdateWideSway(struct Nidhoggr *t)
{
    s32 x, z;
    t->swayX += t->swayXVelocity;
    if (t->swayXVelocity < 0) {
        if (t->swayX < -0x8000) {
            t->swayX = -0x8000;
            t->swayXVelocity = 0x88;
        }
    } else if (t->swayX > 0x8000) {
        t->swayX = 0x8000;
        t->swayXVelocity = -0x88;
    }
    t->posOffsetZ += t->posOffsetZVelocity;
    if (t->posOffsetZVelocity < 0) {
        if (t->posOffsetZ < -0x5000)
            t->posOffsetZVelocity = 0x400;
    } else if (t->posOffsetZ > 0x5000)
        t->posOffsetZVelocity = -0x400;
    x = t->posOffsetX + t->swayX;
    z = t->posOffsetZ;
    t->pos.x = (x >> 8) + t->basePos.x;
    t->pos.z = (z >> 8) + t->basePos.z;
}

extern const struct ContactPosition gNidhoggrBasePosition, gNidhoggrEffectAttackPositionA,
    gNidhoggrEffectAttackPositionB, gNidhoggrEffectAttackPositionC;

void Nidhoggr_TrackPlayerDepth(struct Nidhoggr *t)
{
    s32 d = gGameState->positionZ - (t->basePos.z - gNidhoggrBasePosition.z);
    s32 target;
    if (d > 0x200)
        target = 40;
    else if (d > 0x40)
        target = 12;
    else if (d > 0)
        target = 4;
    else if (d == 0)
        target = 0;
    else if (d > -0x40)
        target = -4;
    else if (d > -0x200)
        target = -12;
    else
        target = -40;
    d = target - t->speed;
    if (d > 16)
        t->speed += 4;
    else if (d > 4)
        t->speed += 2;
    else if (d > 0)
        t->speed += 1;
    else if (d) {
        if (d > -4)
            t->speed -= 1;
        else if (d > -16)
            t->speed -= 2;
        else
            t->speed -= 4;
    }
    t->basePos.z += t->speed;
}

/* Tentative: called once per frame from Nidhoggr_UpdateState, right after the behavior
 * dispatch table. Advances each part's attack sequence (partSequence[], steps 1-9): picks three
 * row groups from the current mode, and for each stage waits for the row's animation to
 * finish (rowDoneFlag/rowCounter) before requesting the next completed-part state.
 * confidence=low. */

void Nidhoggr_UpdatePartSequences(struct Nidhoggr *t)
{
    s32 firstGroup = 0, secondGroup = 0, singlePart = 0;
    s32 i, partSlot;
    switch (t->mode) {
        case NIDHOGGR_BEHAVIOR_FIRST_PARTS:
        case NIDHOGGR_BEHAVIOR_SECOND_PHASE_TRANSITION:
        case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8:
            firstGroup = 6;
            secondGroup = 14;
            singlePart = 0x13;
            break;
        case NIDHOGGR_BEHAVIOR_SECOND_PARTS:
        case NIDHOGGR_BEHAVIOR_SLOW_RETURN:
        case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_9:
            firstGroup = 2;
            secondGroup = 10;
            singlePart = 0x12;
            break;
    }
    partSlot = 0;
    for (i = 0; i < 4; i++, partSlot++) {
        switch (t->partSequence[partSlot]) {
            case 0:
                break;
            case 1:
                Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                  NIDHOGGR_PART_ANIM_REVEAL_FOUR);
                t->partSequence[partSlot]++;
                break;
            case 2:
                if (t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                      NIDHOGGR_PART_ANIM_EFFECT_FIVE);
                    t->partSequence[partSlot]++;
                }
                break;
            case 4:
            case 6:
                if (t->rowCounter[firstGroup + i] >= NIDHOGGR_PART_SEQUENCE_FOUR_DELAY &&
                    t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                      NIDHOGGR_PART_ANIM_EFFECT_FIVE);
                    t->partSequence[partSlot]++;
                }
                break;
            case 3:
            case 7:
                if (t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                      NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTEEN);
                    t->partSequence[partSlot]++;
                }
                break;
            case 5:
                if (t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                      NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTEEN);
                    if (t->mode == NIDHOGGR_BEHAVIOR_SECOND_PARTS)
                        t->partSequence[partSlot]++;
                    else
                        t->partSequence[partSlot] = 8;
                }
                break;
            case 8:
                if (t->rowCounter[firstGroup + i] >= NIDHOGGR_PART_SEQUENCE_FOUR_DELAY &&
                    t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i,
                                                      NIDHOGGR_PART_ANIM_HIDE_FOUR);
                    t->partSequence[partSlot]++;
                }
                break;
            case 9:
                if (t->rowDoneFlag[firstGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, firstGroup + i, NIDHOGGR_PART_ANIM_NONE);
                    t->partSequence[partSlot] = 0;
                }
                break;
        }
    }
    for (i = 0; i < 4; i++, partSlot++) {
        switch (t->partSequence[partSlot]) {
            case 0:
                break;
            case 1:
                Nidhoggr_ChangeCompletedPartState(t, secondGroup + i,
                                                  NIDHOGGR_PART_ANIM_REVEAL_SIX);
                t->partSequence[partSlot]++;
                break;
            case 2:
                if (t->rowCounter[secondGroup + i] >= NIDHOGGR_PART_SEQUENCE_SIX_DELAY &&
                    t->rowDoneFlag[secondGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, secondGroup + i,
                                                      NIDHOGGR_PART_ANIM_EFFECT_SEVEN);
                    t->partSequence[partSlot]++;
                }
                break;
            case 3:
                if (t->rowDoneFlag[secondGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, secondGroup + i,
                                                      NIDHOGGR_PART_ANIM_HOLD_FRAME_TWENTY);
                    t->partSequence[partSlot]++;
                }
                break;
            case 4:
                if (t->rowCounter[secondGroup + i] >= NIDHOGGR_PART_SEQUENCE_SIX_DELAY &&
                    t->rowDoneFlag[secondGroup + i]) {
                    Nidhoggr_ChangeCompletedPartState(t, secondGroup + i,
                                                      NIDHOGGR_PART_ANIM_HIDE_SIX);
                    t->partSequence[partSlot]++;
                }
                break;
            case 5:
                if (t->rowDoneFlag[secondGroup + i] != 0) {
                    Nidhoggr_ChangeCompletedPartState(t, secondGroup + i, NIDHOGGR_PART_ANIM_NONE);
                    t->partSequence[partSlot] = 0;
                }
                break;
        }
    }
    switch (t->partSequence[partSlot]) {
        case 0:
            break;
        case 1:
            Nidhoggr_ChangeCompletedPartState(t, singlePart, NIDHOGGR_PART_ANIM_REVEAL_EIGHT);
            t->partSequence[partSlot]++;
            break;
        case 2:
            if (t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart, NIDHOGGR_PART_ANIM_EFFECT_NINE);
                t->partSequence[partSlot]++;
            }
            break;
        case 4:
        case 6:
            if (t->rowCounter[singlePart] >= NIDHOGGR_PART_SEQUENCE_EIGHT_DELAY &&
                t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart, NIDHOGGR_PART_ANIM_EFFECT_NINE);
                t->partSequence[partSlot]++;
            }
            break;
        case 3:
        case 7:
            if (t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart,
                                                  NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTY_ONE);
                t->partSequence[partSlot]++;
            }
            break;
        case 5:
            if (t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart,
                                                  NIDHOGGR_PART_ANIM_HOLD_FRAME_THIRTY_ONE);
                if (t->mode == NIDHOGGR_BEHAVIOR_SECOND_PARTS)
                    t->partSequence[partSlot]++;
                else
                    t->partSequence[partSlot] = 8;
            }
            break;
        case 8:
            if (t->rowCounter[singlePart] >= NIDHOGGR_PART_SEQUENCE_EIGHT_DELAY &&
                t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart, NIDHOGGR_PART_ANIM_HIDE_EIGHT);
                t->partSequence[partSlot]++;
            }
            break;
        case 9:
            if (t->rowDoneFlag[singlePart] != 0) {
                Nidhoggr_ChangeCompletedPartState(t, singlePart, NIDHOGGR_PART_ANIM_NONE);
                t->partSequence[partSlot] = 0;
            }
            break;
    }
}

s32 sub_08249350(s32, s32);

void Nidhoggr_ShufflePartOrder(struct Nidhoggr *p)
{
    const u16 *tbl;
    s32 i;
    p->shuffleCursor = 0;
    tbl = gEffectRandomSamples;
    for (i = 0; i < 9; i++)
        p->shuffleOrder[i] = i;
    for (i = 0; i < 9; i++) {
        u8 t;
        s32 r;
        gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
        r = sub_08249350(tbl[gEffectRandomTableIndex], 9);
        t = p->shuffleOrder[i];
        p->shuffleOrder[i] = p->shuffleOrder[r];
        p->shuffleOrder[r] = t;
    }
}

s32 Nidhoggr_GetNextShuffledPart(struct Nidhoggr *p)
{
    u8 r;
    if (p->shuffleCursor > 8)
        Nidhoggr_ShufflePartOrder(p);
    r = p->shuffleOrder[p->shuffleCursor];
    p->shuffleCursor++;
    return r;
}

void Nidhoggr_ActivateRandomPart(struct Nidhoggr *t)
{
    s32 tries;
    s32 i;
    if (t->timer <= 0x6d)
        return;
    t->timer = 0;
    tries = 9;
    for (;;) {
        i = Nidhoggr_GetNextShuffledPart(t);
        if (t->hp[i] > 0) {
            if (i <= 3) {
                if (!t->partSequence[i] && !t->partSequence[i + 4])
                    goto found;
            } else if (i <= 7) {
                if (!t->partSequence[i] && !t->partSequence[i - 4])
                    goto found;
            } else if (!t->partSequence[i])
                goto found;
        }
        if (--tries <= 0)
            return;
    }
found:
    t->partSequence[i] = 1;
}

/* Tentative: the second-phase counterpart of Nidhoggr_ActivateRandomPart (activates up to two
 * parts per call instead of one, and uses `timer` instead of `timer2`). confidence=low. */

void Nidhoggr_ActivateRandomParts2(struct Nidhoggr *t)
{
    s32 tries, limit;
    if (t->timer <= 0x59)
        return;
    t->timer = 0;
    tries = 9;
    limit = 2;
    do {
        s32 i = Nidhoggr_GetNextShuffledPart(t);
        if (t->hp[i] > 0) {
            if (i <= 3) {
                if (!t->partSequence[i] && !t->partSequence[i + 4]) {
                    t->partSequence[i] = 1;
                    if (--limit <= 0)
                        return;
                }
            } else if (i <= 7) {
                if (!t->partSequence[i] && !t->partSequence[i - 4]) {
                    t->partSequence[i] = 1;
                    if (--limit <= 0)
                        return;
                }
            } else if (!t->partSequence[i]) {
                t->partSequence[i] = 1;
                if (--limit <= 0)
                    return;
            }
        }
    } while (--tries > 0);
}

void Nidhoggr_InitFirstPhaseParts(struct Nidhoggr *t)
{
    s32 i;
    for (i = 0; i <= 3; i++) {
        t->hp[i] = t->maxHp;
        t->partSequence[i] = 0;
    }
    for (; i <= 7; i++) {
        t->hp[i] = 0;
        t->partSequence[i] = 0;
    }
    t->hp[i] = t->maxHp;
    t->partSequence[i] = 0;
}

void Nidhoggr_ResetAllPartHealth(struct Nidhoggr *p)
{
    s32 i;
    for (i = 0; i < 9; i++) {
        p->hp[i] = p->maxHp;
        p->partSequence[i] = 0;
    }
}

void Nidhoggr_ClearTargetValues(struct Nidhoggr *p)
{
    p->cameraTarget.x = 0;
    p->cameraTarget.y = 0;
    p->cameraTarget.z = 0;
}

void Nidhoggr_SetConfiguredTargetValues(struct Nidhoggr *p)
{
    p->cameraTarget.x = p->targetSourceX;
    p->cameraTarget.y = p->targetSourceY;
    p->cameraTarget.z = p->targetSourceZ;
}

void Nidhoggr_SetBehavior(struct Nidhoggr *p, s32 v)
{
    p->mode = v;
    p->state = 0;
}

void Nidhoggr_InitWaitingPose(struct Nidhoggr *p)
{
    if (p->state == 0) {
        Nidhoggr_SetBackgroundMode(p, 0);
        p->pos.x = 0x260;
        p->pos.y = 0;
        p->pos.z = 0x500;
        p->state++;
    }
}

void Nidhoggr_UpdateEntrance(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            Nidhoggr_SetConfiguredTargetValues(t);
            t->pos.x = 0x260;
            t->pos.y = 0;
            t->pos.z = 0x500;
            Nidhoggr_InitRelativeMotion(t, 0x200, 0xf80);
            t->posOffsetXVelocity = -0x300;
            t->state++;
            Sound_PlaySongChecked(0x404);
            break;
        case 1: {
            s32 z;
            t->posOffsetX += t->posOffsetXVelocity;
            Nidhoggr_UpdateHorizontalSway(t);
            z = t->posOffsetZ += 0x2000;
            t->pos.x = ((t->posOffsetX + t->swayX) >> 8) + 0x200;
            t->pos.z = (z >> 8) + 0xf80;
            if (t->posOffsetZ >= 0) {
                t->state++;
                t->posOffsetXVelocity = -0xc00;
                t->swayXVelocity = 0x88;
                t->posOffsetZVelocity = 0x400;
            }
            break;
        }
        case 2:
            t->posOffsetX += t->posOffsetXVelocity;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0xf80);
            if (t->posOffsetX < -0x20000) {
                Nidhoggr_InitFirstPhaseParts(t);
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_FIRST_PARTS);
                t->active = 0;
            }
            break;
    }
}

void BossAttack_ActivateCollider(void *);

void Nidhoggr_CreateLowerSweepBurst(void *);

void Nidhoggr_UpdateFirstPartPhase(struct Nidhoggr *t)
{
    s32 allDead, i;
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            Nidhoggr_InitBobbingMotion(t, 0x200, 0xf80);
            if (t->posOffsetX < -0x20000)
                t->state = 1;
            else {
                t->state = 2;
                t->timer2 = 0;
            }
            break;
        case 1:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX > -0x20000) {
                t->state = 2;
                t->timer2 = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > 0x800)
                t->posOffsetXVelocity = 0x800;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0xf80);
            break;
        case 2:
            t->state++;
            Sound_PlaySongChecked(0x403);
        case 3:
            Nidhoggr_ActivateRandomPart(t);
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            } else if (t->posOffsetX > 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > 0x30)
                t->posOffsetXVelocity = 0x30;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0xf80);
            if (t->pos.x == 0x200) {
                t->state = 4;
                t->posOffsetXVelocity = -0x600;
                BossAttack_ActivateCollider(t);
                Nidhoggr_CreateLowerSweepBurst(&t->pos.x);
            }
            break;
        case 4:
            t->state++;
            Sound_PlaySongChecked(0x403);
        case 5:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > -0x30)
                t->posOffsetXVelocity = -0x30;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0xf80);
            if (t->pos.x < 0) {
                t->state = 2;
                t->posOffsetXVelocity = 0x30;
            }
            break;
    }
    t->timer2++;
    allDead = 1;
    for (i = 0; i < 9; i++) {
        if (t->hp[i] > 0)
            allDead = 0;
    }
    if (allDead)
        Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_SECOND_PHASE_TRANSITION);
}

void Nidhoggr_UpdateSecondPhaseTransition(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0: {
            s32 saved = t->posOffsetXVelocity;
            Nidhoggr_InitRelativeMotion(t, 0x200, 0x980);
            t->posOffsetXVelocity = saved;
            t->state = 1;
            Sound_PlaySongChecked(0x408);
        }
        case 1: {
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0x980);
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            }
            if (t->posOffsetZVelocity > 0) {
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_SECOND_PARTS);
                Nidhoggr_ResetAllPartHealth(t);
            }
            break;
        }
    }
}

void Nidhoggr_CreateUpperSweepBurst(void *);

void Nidhoggr_UpdateSecondPartPhase(struct Nidhoggr *t)
{
    s32 allDead, i;
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            Nidhoggr_InitBobbingMotion(t, 0x200, 0x980);
            if (t->posOffsetX < -0x20000) {
                t->state = 1;
                Sound_PlaySongChecked(0x403);
            } else {
                t->state = 2;
                t->timer2 = 0;
            }
            break;
        case 1:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX > -0x20000) {
                t->state = 2;
                t->timer2 = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > 0x800)
                t->posOffsetXVelocity = 0x800;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0x980);
            break;
        case 2:
            t->state++;
            Sound_PlaySongChecked(0x403);
        case 3:
            Nidhoggr_ActivateRandomParts2(t);
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            } else if (t->posOffsetX > 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > 0x30)
                t->posOffsetXVelocity = 0x30;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0x980);
            if (t->pos.x == 0x200) {
                t->state = 4;
                t->posOffsetXVelocity = -0x600;
                BossAttack_ActivateCollider(t);
                Nidhoggr_CreateUpperSweepBurst(&t->pos.x);
            }
            break;
        case 4:
            t->state++;
            Sound_PlaySongChecked(0x403);
        case 5:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > -0x30)
                t->posOffsetXVelocity = -0x30;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0x980);
            if (t->pos.x < 0) {
                t->state = 2;
                t->posOffsetXVelocity = 0x30;
            }
            break;
    }
    t->timer2++;
    allDead = 1;
    for (i = 0; i < 9; i++) {
        if (t->hp[i] > 0)
            allDead = 0;
    }
    if (allDead)
        Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_SLOW_RETURN);
}

void Nidhoggr_UpdateSlowReturn(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_InitRelativeMotion(t, 0x1e0, 0x500);
            if (t->posOffsetX < 0)
                t->posOffsetXVelocity = 0x90;
            else if (t->posOffsetX > 0)
                t->posOffsetXVelocity = 0x90;
            else
                t->posOffsetXVelocity = 0;
            t->state = 1;
        case 1:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX > 0 && t->posOffsetXVelocity > 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            } else if (t->posOffsetX < 0 && t->posOffsetXVelocity < 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            }
            Nidhoggr_UpdateAnchoredSway(t, 0x1e0, 0x500);
            if (t->posOffsetX == 0 && t->pos.x == 0x1e0) {
                t->pos.x = 0x1e0;
                t->swayX = 0;
                t->swayXVelocity = 0;
                if (t->pos.x == 0x1e0 && t->pos.z > 0x4fb && t->pos.z <= 0x504) {
                    t->pos.z = 0x500;
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_TIMED_ATTACK);
                }
            }
            break;
    }
}

void Nidhoggr_UpdateFastReturn(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            Nidhoggr_InitRelativeMotion(t, 0x1e0, 0x500);
            if (t->posOffsetX < 0)
                t->posOffsetXVelocity = 0x800;
            else if (t->posOffsetX > 0)
                t->posOffsetXVelocity = 0x90;
            else
                t->posOffsetXVelocity = 0;
            t->state = 1;
            Sound_PlaySongChecked(0x40b);
        case 1:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX > 0 && t->posOffsetXVelocity > 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            } else if (t->posOffsetX < 0 && t->posOffsetXVelocity < 0) {
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            }
            Nidhoggr_UpdateAnchoredSway(t, 0x1e0, 0x500);
            if (t->posOffsetX == 0 && t->pos.x == 0x1e0) {
                t->pos.x = 0x1e0;
                t->swayX = 0;
                t->swayXVelocity = 0;
                if (t->pos.x == 0x1e0 && t->pos.z > 0x4fb && t->pos.z <= 0x504) {
                    t->pos.z = 0x500;
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_TIMED_ATTACK);
                }
            }
            break;
    }
}

void Camera_RequestShake(u32);

void SceneAnimation_InitTimedCollider(void *);

void Sound_StopSong(u32);

static inline u32 Tst32(u32 mask, u32 *p)
{
    return *p & mask;
}

static inline void Track(struct Nidhoggr *t)
{
    if (gGameState->positionX > 0xeff)
        Nidhoggr_SetConfiguredTargetValues(t);
    else
        Nidhoggr_ClearTargetValues(t);
}

void Nidhoggr_UpdateTimedAttackSequence(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_StartSuspendedObjectDescent(t);
            t->state++;
            break;
        case 1:
            if (Nidhoggr_IsSuspendedObjectReady(t)) {
                t->state++;
                t->timer = 0;
            }
            break;
        case 2:
            if (t->timer <= 9) {
                Camera_RequestShake(0x14);
                break;
            }
            Nidhoggr_RegisterTerrainCells(t);
            t->timer = 0;
            t->state++;
            t->attackActive = 1;
            break;
        case 3:
            Track(t);
            if (t->timer > 0x1a3) {
                Nidhoggr_StartSuspendedObjectShake(t);
                Sound_PlaySongChecked(0x1c1);
                t->state++;
            }
            break;
        case 4:
            Track(t);
            if (!(t->timer & 7))
                t->flags[2] |= 3;
            if (t->timer > 0x257) {
                t->attackActive = 0;
                if (gGameState->positionX > 0xeff)
                    Nidhoggr_UnregisterTerrainCells(t);
                else
                    Nidhoggr_SetTerrainCellFlag40(t);
                Nidhoggr_StartSuspendedObjectRetraction(t);
                Sound_StopSong(0x1c1);
                t->state++;
            }
            break;
        case 5:
            Track(t);
            t->flags[2] |= 3;
            if (Nidhoggr_IsSuspendedObjectHidden(t))
                t->state++;
            break;
        case 6:
            if (gGameState->positionX > 0xeff) {
                if ((t->groupHp[0] <= 0 && t->groupHp[1] <= 0) || t->life <= 0)
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_LEFTWARD_RETREAT);
                else
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_EFFECT_ATTACK);
            } else {
                SceneAnimation_InitTimedCollider(t);
                t->state++;
            }
            break;
        case 7:
            if (!t->flags[1]) {
                if (!Engine_PauseBits(0x400) && !Tst32(4, gPlayerSlotStatus))
                    SceneAnimation_InitTimedCollider(t);
                else {
                    Nidhoggr_UnregisterTerrainCells(t);
                    t->state++;
                }
            }
            break;
        case 8:
            break;
    }
}

void Nidhoggr_UpdateRetreat(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_InitRelativeMotion(t, 0x200, 0x980);
            t->posOffsetXVelocity = -0x600;
            t->state++;
        case 1: {
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x20000) {
                t->posOffsetX = -0x20000;
                t->posOffsetXVelocity = 0;
            }
            t->posOffsetXVelocity += 6;
            if (t->posOffsetXVelocity > -0x30)
                t->posOffsetXVelocity = -0x30;
            Nidhoggr_UpdateAnchoredSway(t, 0x200, 0x980);
            if (t->pos.x <= 0) {
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_SECOND_PARTS);
                Nidhoggr_ResetAllPartHealth(t);
            }
            break;
        }
    }
}

extern const struct ContactPosition gNidhoggrEffectAttackOffset;

void Nidhoggr_CreateFlybyProjectile(void *, void *, const void *, void *);

void Nidhoggr_UpdateEffectAttack(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            t->basePos.x = -0xe80;
            t->basePos.y = t->pos.y;
            t->basePos.z = t->pos.z;
            Nidhoggr_InitRelativeMotion(t, t->basePos.x, t->basePos.z);
            t->posOffsetXVelocity = -0xe00;
            t->swayXVelocity = -0x88;
            t->state++;
            t->timer = 0;
            break;
        case 1:
            if (t->timer == 6)
                Sound_PlaySongChecked(0x409);
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < 0)
                t->state++;
            Nidhoggr_UpdateWideSway(t);
            break;
        case 2:
            Nidhoggr_SetBackgroundMode(t, 1);
            t->basePos = gNidhoggrBasePosition;
            t->basePos.z += gGameState->positionZ;
            t->speed = 0;
            t->pos = t->basePos;
            t->pos.x += -0x800;
            Nidhoggr_InitRelativeMotion(t, t->basePos.x, t->basePos.z);
            t->posOffsetXVelocity = 0xe00;
            t->state++;
            Sound_PlaySongChecked(0x405);
            break;
        case 3:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX > 0) {
                t->state++;
                t->timer = 0;
                t->posOffsetX = 0;
                t->posOffsetXVelocity = 0;
            }
            Nidhoggr_UpdateWideSway(t);
            break;
        case 4:
            if (t->timer > 0x28) {
                t->state++;
                t->timer = 0;
                Sound_PlaySongChecked(0x1b8);
            }
            Nidhoggr_UpdateWideSway(t);
            break;
        case 5:
            if (!(t->timer & 1))
                Nidhoggr_CreateFlybyProjectile(&t->effectPool, &t->pos,
                                                     &gNidhoggrEffectAttackOffset, t);
            Nidhoggr_TrackPlayerDepth(t);
            Nidhoggr_UpdateWideSway(t);
            if (t->timer > 0x78) {
                t->state++;
                Sound_StopSong(0x1b8);
                Sound_PlaySongChecked(0x40a);
            }
            break;
        case 6:
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < -0x80000)
                t->state++;
            t->posOffsetXVelocity -= 6;
            if (t->posOffsetXVelocity < -0xe00)
                t->posOffsetXVelocity = -0xe00;
            Nidhoggr_UpdateWideSway(t);
            break;
        case 7:
            Nidhoggr_SetBackgroundMode(t, 0);
            switch (t->mode) {
                case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8:
                    t->pos = gNidhoggrEffectAttackPositionA;
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_FIRST_PARTS);
                    break;
                case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_9:
                    t->pos = gNidhoggrEffectAttackPositionB;
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_SECOND_PARTS);
                    break;
                case NIDHOGGR_BEHAVIOR_EFFECT_ATTACK:
                    t->pos = gNidhoggrEffectAttackPositionC;
                    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_FAST_RETURN);
                    break;
            }
            t->posOffsetXVelocity = 0;
            break;
    }
}

const struct ContactPosition gNidhoggrBasePosition = {-1664, 0, 128};
const struct ContactPosition gNidhoggrEffectAttackOffset = {4992, 384, -192};
const struct ContactPosition gNidhoggrEffectAttackPositionA = {-1536, 0, 3968};
const struct ContactPosition gNidhoggrEffectAttackPositionB = {-1536, 0, 2432};
const struct ContactPosition gNidhoggrEffectAttackPositionC = {-1568, 0, 1280};

/* Tentative: disable the part colliders and retreat left before selecting the
 * offscreen pose behavior. The alternate collider range begins at slot one. */

void Nidhoggr_UpdateLeftwardRetreat(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0: {
            s32 i;

            t->active = 1;
            for (i = 0; i < 26; i++) {
                Nidhoggr_DisablePartCollider(&t->attackColliders[i]);
                Nidhoggr_DisablePartCollider(&t->colliders[i]);
                Nidhoggr_SetPartExtraFlags(&t->partExtra[i], 1);
            }

            t->basePos.x = t->pos.x - 0x800;
            t->basePos.y = t->pos.y;
            t->basePos.z = t->pos.z;
            Nidhoggr_InitRelativeMotion(t, t->basePos.x, t->basePos.z);
            t->posOffsetXVelocity = -0xe00;
            t->swayXVelocity = -0x88;
            t->state++;
            t->timer = 0;
            break;
        }
        case 1:
            if (t->timer == 6)
                Sound_PlaySongChecked(0x409);
            t->posOffsetX += t->posOffsetXVelocity;
            if (t->posOffsetX < 0)
                t->state++;
            Nidhoggr_UpdateWideSway(t);
            break;
        case 2:
            Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_DEPARTURE);
            break;
    }
}

void Nidhoggr_InitOffscreenPose(struct Nidhoggr *p)
{
    if (p->state == 0) {
        p->pos.x = 0;
        p->pos.y = 0;
        p->pos.z = -0x680;
        p->state++;
    }
}

void Nidhoggr_UpdateDescendingExit(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            t->pos.x = 0;
            t->pos.y = 0;
            t->pos.z = -0x680;
            Nidhoggr_InitRelativeMotion(t, 0x200, 0x980);
            t->state++;
            Sound_PlaySongChecked(0x400);
            break;
        case 1: {
            s32 z;
            Nidhoggr_UpdateHorizontalSway(t);
            z = t->posOffsetZ += 0x2000;
            t->pos.x = ((t->posOffsetX + t->swayX) >> 8) + 0x200;
            t->pos.z = (z >> 8) + 0x980;
            if (t->posOffsetZ >= 0) {
                t->state++;
                t->posOffsetXVelocity = -0xc00;
                t->swayXVelocity = 0x88;
                t->posOffsetZVelocity = 0x400;
            }
            break;
        }
        case 2: {
            s32 z;
            Nidhoggr_UpdateHorizontalSway(t);
            t->posOffsetX += t->posOffsetXVelocity;
            z = t->posOffsetZ += 0x2000;
            t->pos.x = ((t->posOffsetX + t->swayX) >> 8) + 0x200;
            t->pos.z = (z >> 8) + 0x980;
            if (t->posOffsetX < -0x60000) {
                t->state++;
                Trigger_ConsumePending(&t->receiver, 1);
            }
            break;
        }
    }
}

void Nidhoggr_UpdateRightwardPass(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 1);
            t->pos.x = -0xd80;
            t->pos.y = 0;
            t->pos.z = 0xb80;
            Nidhoggr_InitRelativeMotion(t, -0x680, 0xb80);
            t->state++;
            Sound_PlaySongChecked(0x405);
            break;
        case 1: {
            s32 x, z;
            t->posOffsetX += 0x3000;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            t->pos.x = (x >> 8) - 0x680;
            t->pos.z = (z >> 8) + 0xb80;
            if (t->posOffsetX >= 0)
                t->state++;
            break;
        }
        case 2: {
            s32 x, z;
            t->posOffsetX += 0x3000;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            t->pos.x = (x >> 8) - 0x680;
            t->pos.z = (z >> 8) + 0xb80;
            if (t->posOffsetX > 0x2ffff) {
                t->state++;
                Trigger_ConsumePending(&t->receiver, 1);
            }
            break;
        }
    }
}

void Nidhoggr_UpdateLeftwardExit(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 1);
            t->pos.x = -0x680;
            t->pos.y = 0;
            t->pos.z = 0xb80;
            Nidhoggr_InitRelativeMotion(t, -0x680, 0xb80);
            t->state++;
            Sound_PlaySongChecked(0x40a);
            break;
        case 1: {
            s32 x, z;
            t->posOffsetX -= 0x1000;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            t->pos.x = (x >> 8) - 0x680;
            t->pos.z = (z >> 8) + 0xb80;
        }
            if (t->posOffsetX < -0x70000) {
                t->state++;
                Trigger_ConsumePending(&t->receiver, 1);
            }
            break;
    }
}

void Hud_SetMode(u32);

void ScreenTransition_SendCommand(u32, u32, u32, u32, u32, u32, u32);

void Player_AddExperience(u32);

void Bestiary_UnlockEntry(u32);

void Nidhoggr_UpdateDepartureTransition(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 1);
            t->pos.x = -0xd80;
            t->pos.y = 0;
            t->pos.z = 0x80;
            t->pos.z = gGameState->positionZ + 0x80;
            t->basePos = t->pos;
            t->basePos.x = -0x680;
            Nidhoggr_InitRelativeMotion(t, t->basePos.x, t->basePos.z);
            t->basePos.x += t->swayX >> 8;
            t->basePos.z += t->posOffsetZ >> 8;
            t->swayX = 0;
            t->posOffsetZ = 0;
            t->speed = 0;
            t->state++;
            Sound_PlaySongChecked(0x405);
            break;
        case 1: {
            s32 x, z;
            t->posOffsetX += 0x3000;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            Nidhoggr_TrackPlayerDepth(t);
            t->pos.x = (x >> 8) + t->basePos.x;
            t->pos.z = (z >> 8) + t->basePos.z;
            if (t->posOffsetX >= 0) {
                t->state++;
                Hud_SetMode(7);
                ScreenTransition_SendCommand(3, 4, 0x1f, 0x1f, 0x1f, 0xffff, 0);
            }
            break;
        }
        case 2: {
            s32 x, z;
            t->posOffsetX += 0x3000;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            Nidhoggr_TrackPlayerDepth(t);
            t->pos.x = (x >> 8) + t->basePos.x;
            t->pos.z = (z >> 8) + t->basePos.z;
            if (t->posOffsetX > 0x2ffff)
                t->state++;
            break;
        }
        case 3:
            Player_AddExperience(t->optionE);
            Bestiary_UnlockEntry(0x41);
            if (t->script)
                Script_Call(t->script, 0);
            Task_Kill(t);
            break;
    }
}

void Nidhoggr_UpdateArrival(struct Nidhoggr *t)
{
    switch (t->state) {
        case 0:
            Nidhoggr_SetBackgroundMode(t, 0);
            t->pos.x = 0;
            t->pos.y = 0;
            t->pos.z = -0x680;
            Nidhoggr_InitRelativeMotion(t, 0x260, 0x500);
            t->state++;
            Sound_PlaySongChecked(0x402);
            break;
        case 1: {
            s32 x, z;
            Nidhoggr_UpdateHorizontalSway(t);
            t->posOffsetX += 0xc00;
            if (t->posOffsetX > 0)
                t->posOffsetX = 0;
            t->posOffsetZ += 0x2000;
            if (t->posOffsetZ > 0)
                t->posOffsetZ = 0;
            x = t->posOffsetX + t->swayX;
            z = t->posOffsetZ;
            t->pos.x = (x >> 8) + 0x260;
            t->pos.z = (z >> 8) + 0x500;
            if (t->posOffsetX >= 0 && t->posOffsetZ >= 0) {
                t->state++;
                Trigger_ConsumePending(&t->receiver, 1);
            }
            break;
        }
    }
}

extern void (*const gNidhoggrBehaviorCallbacks[])(struct Nidhoggr *);

void Nidhoggr_UpdatePartSequences(struct Nidhoggr *);

void Nidhoggr_UpdateState(struct Nidhoggr *p)
{
    Callback_InvokeActor(p, gNidhoggrBehaviorCallbacks[p->mode]);
    Nidhoggr_UpdatePartSequences(p);
}

void (*const gNidhoggrBehaviorCallbacks[])(struct Nidhoggr *) = {
    Nidhoggr_InitWaitingPose,
    Nidhoggr_UpdateEntrance,
    Nidhoggr_UpdateFirstPartPhase,
    Nidhoggr_UpdateSecondPhaseTransition,
    Nidhoggr_UpdateSecondPartPhase,
    Nidhoggr_UpdateSlowReturn,
    Nidhoggr_UpdateTimedAttackSequence,
    Nidhoggr_UpdateRetreat,
    Nidhoggr_UpdateEffectAttack,
    Nidhoggr_UpdateEffectAttack,
    Nidhoggr_UpdateEffectAttack,
    Nidhoggr_UpdateFastReturn,
    Nidhoggr_UpdateLeftwardRetreat,
    Nidhoggr_InitOffscreenPose,
    Nidhoggr_UpdateDescendingExit,
    Nidhoggr_UpdateRightwardPass,
    Nidhoggr_UpdateLeftwardExit,
    Nidhoggr_UpdateDepartureTransition,
    Nidhoggr_UpdateArrival,
};

static inline s32 Approach(s32 d)
{
    s32 step = d >> 4;
    if (d > 0 && step == 0)
        step = 1;
    return step;
}

void Nidhoggr_ApproachCameraTarget(struct Nidhoggr *t)
{
    t->cameraPos.x += Approach(t->cameraTarget.x - t->cameraPos.x);
    t->cameraPos.y += Approach(t->cameraTarget.y - t->cameraPos.y);
    t->cameraPos.z += Approach(t->cameraTarget.z - t->cameraPos.z);
}

void Nidhoggr_CheckActivationTriggers(struct Nidhoggr *p)
{
    struct QueueMessage *message;
    s32 remaining = MessageQueue_GetMessagesById(p->actorId, &message);
    for (; remaining > 0; remaining--, message++) {
        if (*(const u16 *)message->values == 0 && p->mode == NIDHOGGR_BEHAVIOR_WAITING)
            Nidhoggr_SetBehavior(p, NIDHOGGR_BEHAVIOR_ENTRANCE);
    }
}

void NidhoggrEffect_UpdatePool(void *);

void Nidhoggr_InitParts(void *);

void Camera_SetPosition(void *);

void Camera_SetIsometricOffset(s32, s32);

s32 Nidhoggr_Update(struct Nidhoggr *t)
{
    Nidhoggr_CheckActivationTriggers(t);
    Nidhoggr_UpdateState(t);
    if (Engine_PauseBits(0x400) || Tst32(4, gPlayerSlotStatus))
        t->flags[0] = 0;
    if (t->flags[0]) {
        Collider_Refresh(&t->timedCollider);
        Camera_RequestShake(0x80);
        t->flags[0]--;
    }
    Nidhoggr_UpdateDamageFlashAndPartAnimations(t);
    Nidhoggr_UpdateSuspendedObject(t);
    Nidhoggr_UpdateBackgroundScroll(t);
    Nidhoggr_UpdatePartMotion(t);
    NidhoggrEffect_UpdatePool(&t->effectPool);
    Nidhoggr_ApproachCameraTarget(t);
    if (t->targetMode)
        Camera_SetPosition(&t->cameraPos);
    else
        Camera_SetIsometricOffset(t->cameraPos.x, t->cameraPos.y);
    t->timer++;
    return 0;
}

void Nidhoggr_ClearEffectPools(void *);

s32 Nidhoggr_Destroy(struct Nidhoggr *t)
{
    Nidhoggr_ClearEffectPools(&t->effectPool);
    Nidhoggr_DestroyParts(t);
    Nidhoggr_DestroySuspendedObjectSprite(t);
    Nidhoggr_UnregisterTerrainCells(t);
    return 0;
}

static inline int count(struct SceneEventReceiver *q)
{
    u8 *bank = &gSceneEventDispatchState->phase;
    return q->count[*bank];
}

s32 Nidhoggr_UpdateCutscene(struct Nidhoggr *t)
{
    struct SceneEventReceiver *queue = &t->receiver;
    int i;
    for (i = 0; i < count(queue); i++) {
        struct SceneEventDispatchState *g = gSceneEventDispatchState;
        struct SceneEventCommand *cmd = queue->pending[g->phase][i];
        switch (cmd->kind) {
            case 0:
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_OFFSCREEN);
                break;
            case 33:
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_DESCENDING_EXIT);
                break;
            case 34:
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_RIGHTWARD_PASS);
                break;
            case 35:
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_LEFTWARD_EXIT);
                break;
            case 36:
                Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_ARRIVAL);
                break;
        }
        SceneMessages_SetPendingTrigger(queue, cmd);
    }
    return Nidhoggr_Update(t);
}

void SceneMessages_UnregisterReceiver(void *);

s32 Nidhoggr_DestroyCutscene(struct Nidhoggr *t)
{
    SceneMessages_UnregisterReceiver(&t->receiver);
    return Nidhoggr_Destroy(t);
}

/* Script options of the Nidhoggr boss (both of its creators call this):
   -l (4000, kept twice, likely current and maximum life), -g, -Y, -e, -A,
   -D, -E, -S, and -c two or -f three values with a mode byte (0 or 1). */

void Nidhoggr_ReadOptions(struct Nidhoggr *p)
{
    p->life = p->maxLife = Script_GetKeywordValue('l', 4000);
    p->maxHp = Script_GetKeywordValue('g', 100);
    p->optionY = Script_GetKeywordValue('Y', 1000);
    p->script = Script_GetKeywordValue('e', 0);
    p->attackPower = Script_GetKeywordValue('A', 40);
    p->optionD = Script_GetKeywordValue('D', 20);
    p->optionE = Script_GetKeywordValue('E', 100);
    p->optionS = Script_GetKeywordValue('S', 0);
    p->targetSourceX = 0;
    p->targetSourceY = 0;
    p->targetSourceZ = 0;
    p->targetMode = 0;
    if (Script_SeekToKeyword('c')) {
        p->targetSourceX = Script_GetValue();
        p->targetSourceY = Script_GetValue();
        p->targetMode = 0;
    }
    if (Script_SeekToKeyword('f')) {
        p->targetSourceX = Script_GetValue();
        p->targetSourceY = Script_GetValue();
        p->targetSourceZ = Script_GetValue();
        p->targetMode = 1;
    }
}

void NidhoggrEffect_InitPool(void *);

static inline void Fill32(void *dst, u32 *tmp, u32 size)
{
    *tmp = 0;
    CpuSet(tmp, dst, 0x05000000 | size / 4);
}

s32 Nidhoggr_Init(struct Nidhoggr *t, s32 unusedA, s32 unusedB)
{
    s32 i;
    u32 tmp;
    s32 *maximum;
    t->active = 1;
    t->pos.x = -0xe00;
    t->pos.y = 0;
    t->pos.z = -0x80;
    t->timer = 0;
    t->shuffleCursor = 0xff;
    for (i = 0; i < 9; i++)
        t->partSequence[i] = 0;
    NidhoggrEffect_InitPool(&t->effectPool);
    Nidhoggr_InitBackgrounds(t);
    Nidhoggr_InitParts(t);
    Nidhoggr_InitSuspendedObject(t);
    Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_WAITING);
    t->life = t->maxLife;
    maximum = &gGameState->unk61C;
    *maximum = (s16)t->maxLife;
    gGameState->unk618 = t->life;
    t->flags[0] = 0;
    t->flags[1] = 0;
    t->attackActive = 0;
    t->flags[2] = 0;
    t->flags[3] = 0;
    t->flags[4] = 0;
    t->flags[5] = 0;
    t->flags[6] = 0;
    t->flags[7] = 0;
    t->flags[8] = 0;
    t->groupHp[0] = t->optionY;
    t->groupHp[1] = t->optionY;
    Fill32(&t->cameraPos, &tmp, 8);
    Fill32(&t->cameraTarget, &tmp, 8);
    return 0;
}

struct Nidhoggr *Nidhoggr_Create(u16 a, u16 b)
{
    struct Nidhoggr *p = Task_Create(8, 0x72FC);
    if (p != 0) {
        p->actorId = a;
        Task_SetCallbacks(p, Nidhoggr_Update, Nidhoggr_Destroy);
        Nidhoggr_ReadOptions(p);
        if (Nidhoggr_Init(p, a, b) < 0) {
            Task_Kill(p);
            return 0;
        }
    }
    return p;
}

void SceneMessages_RegisterReceiver(void *, u32, u32);

void *Nidhoggr_CreateCutscene(u16 id, u16 arg)
{
    struct Nidhoggr *t = Task_Create(8, 0x72fc);
    if (t) {
        t->actorId = id;
        Task_SetCallbacks(t, Nidhoggr_UpdateCutscene, Nidhoggr_DestroyCutscene);
        Nidhoggr_ReadOptions(t);
        if (Nidhoggr_Init(t, id, arg) < 0) {
            Task_Kill(t);
            return NULL;
        }
        t->cameraPos.x = t->targetSourceX;
        /* the original writes x three times (y and z never set) */
        t->cameraPos.x = t->targetSourceY;
        t->cameraPos.x = t->targetSourceZ;
        t->cameraTarget = t->cameraPos;
        SceneMessages_RegisterReceiver(&t->receiver, t->actorId, 4);
        Nidhoggr_SetBehavior(t, NIDHOGGR_BEHAVIOR_OFFSCREEN);
    }
    return t;
}
