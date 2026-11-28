#include "engine/video/display_sequence_sprite.h"
#include "monsters/statue.h"
#include "player/cutscene/player_cue_sequence.h"
#include "engine/video/render.h"
#include "engine/ram.h"
#include "engine/engine_globals.h"
#include "engine/video/display_sequence_inline.h"
#include "engine/engine_pause.h"
#include "engine/word_flags.h"
#include "engine/math/monster_particle_random.h"
#include "player/player.h"
void Collider_SetPosition(void *collider, void *position, u32 value);
void DamageNumberDisplay_Show(void *, int, int, void *, void *, int);
void Sound_PlaySong(u32 song);
void TerrainModifiers_UnregisterCell(void *);
void Anim_RestartSequence(void *, void *, u32, u32, u32);
s32 Callback_InvokeActor(void *arg, void *function);
void SceneHud_SetTimedState(void *, int, int, int, int, int);
void ImpactParticleGroup_SpawnBouncing(s32, s32, void *, void *, void *, s32, s32);
void Statue_UpdateDeath(void);

/* Tentative species identity: applies damage, starts defeat effects, and advances animation. */
u32 Statue_UpdateDamageState(struct Statue *statue)
{
    u16 amount;
    if (Engine_PauseBits(0x400) || Flags_MaskedWord(4, &gPlayerSlotStatus[0]))
        return 0;
    Callback_InvokeActor(statue, statue->update);
    statue->sprite.flags &= ~1;
    if (!statue->dead) {
        struct ContactCollider *collider = &statue->collider;

        collider->flags &= ~4;
        Collider_SetPosition(collider, &statue->sprite.position, 0);
    } else {
        struct ContactCollider *collider = &statue->collider;

        collider->flags |= 4;
    }
    amount = statue->damage;
    if (statue->damage > 0 && !statue->dead) {
        statue->hp -= amount;
        statue->hitFlags = statue->colliderHitFlags;
        Sound_PlaySong(0x13e);
        if (statue->damage > 0) {
            DamageNumberDisplay_Show(&statue->collider, statue->damage, 0,
                                     &statue->collider.position, &statue->collider.offset, 1);
            SceneHud_SetTimedState(statue->owner, statue->hp, statue->maxHp, statue->hudStyle,
                                   statue->collider.costFlags == 4, statue->hudTime);
        }
        if (statue->hp <= 0) {
            struct ContactPackedVector spread, velocity;
            struct ContactPosition center;
            statue->dead = 1;
            if (statue->terrainEnabled)
                TerrainModifiers_UnregisterCell(statue->terrain);
            {
                struct ContactPosition *raised = &center;

                *raised = statue->sprite.position;
                raised->y += 0x12c;
            }
            velocity.x = -4;
            velocity.y = ParticleRandom_ReadDirectSample(gRandomTable) & 7;
            velocity.z = -4;
            spread.x = 0x18;
            spread.y = (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 3;
            spread.z = 0x18;
            ImpactParticleGroup_SpawnBouncing((ParticleRandom_ReadDirectSample(gRandomTable) & 3) +
                                                  4,
                                              3, &center, &velocity, &spread, 15, 15);
            Anim_RestartSequence(&statue->sequence, statue->resource, 1, statue->facing, 0);
            AnimData_SelectPaletteBank(&statue->graphics, 0x1b7);
            statue->graphics.paletteData = gPaletteBankData + 0x44a0;
            statue->flash = 0;
            statue->update = Statue_UpdateDeath;
            statue->timer = 0;
            Sound_PlaySong(0x52a);
        }
        statue->flash = 8;
        statue->hit = 1;
        statue->damage = 0;
    }
    if (statue->flash > 0 && !statue->dead) {
        AnimData_SelectPaletteBank(&statue->graphics, 0x192);
        statue->flash--;
    } else {
        AnimData_SelectPaletteBank(&statue->graphics, 0x225);
    }
    if (statue->collider.responseValue) {
        statue->collider.responseValue--;
        if ((statue->collider.responseValue >> 2) & 1)
            statue->sprite.flags |= 1;
        else
            statue->sprite.flags &= ~1;
    }
    PlayerCue_StepSequenceEnded(&statue->sprite, &statue->sequence);
    statue->timer++;
}
