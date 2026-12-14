#include "global.h"
#include "engine/math/scene_vec.h"
#include "engine/video/render.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "ui/pause/scene_hud_display.h"

static inline void SetVector(struct ContactPosition *v, s32 x, s32 y, s32 z, s32 pad)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->pad = pad;
}

s32 Mod(s32, s32);
void *SpriteEffectController_Create(const struct ContactPosition *, const struct ContactPosition *,
                                    u32, u32, u32, u32, u32, u32, u32, u32, u32, u32, s32, s32, s32,
                                    s32, s32, s32);
void Hud_DrawAlternateMeterLabel(struct SceneHudState *, s32, s32);
void Hud_DrawPlayerGauge(struct SceneHudState *, s32, s32);
void Hud_RefreshActivePanel(struct SceneHudState *);
s32 PauseMenu_TryBeginEquipmentSelection(struct SceneHudState *);
void Hud_BeginSavedBlend(struct SceneHudState *);
void Sound_PlaySong(u32);

// Tentative role: updates the HUD prompt before equipment selection.
void Hud_UpdateEquipmentPrompt(struct SceneHudState *hud)
{
    struct ContactPosition velocity;
    struct ContactPosition position;
    u32 effectType = 0x1C1E;
    u32 resource = 0xD43F;
    if (hud->messageDisplayTimer) {
        if (hud->messageDisplayTimer > 30) {
            s32 x, y, z;
            struct ContactPosition *v;
            s32 zero;
            x = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1;
            y = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1;
            z = ((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1;
            v = &velocity;
            zero = 0;
            v->x = x;
            v->y = y;
            v->z = z;
            if (((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1)
                v->x *= -1;
            if (((s32)ParticleRandom_ReadDirectSample(gRandomTable) >> 4) & 1)
                v->y *= -1;
            SetVector(&position, Mod(ParticleRandom_ReadSample(gRandomTable), 80) + 16,
                      Mod(ParticleRandom_ReadSample(gRandomTable), 8) + 16, zero, zero);
            SpriteEffectController_Create(
                &position, &velocity, effectType, resource, zero, 16, 17, 1, zero, 1, zero,
                (((s32)ParticleRandom_ReadSample(gRandomTable) >> 4) & 7) + 1, zero, zero, zero,
                zero, -4, -4);
        }
        if (hud->messageDisplayTimer <= 39) {
            Hud_DrawAlternateMeterLabel(hud, 0, 3);
            Hud_DrawPlayerGauge(hud, 3, 3);
        }
        hud->messageDisplayTimer--;
        if (!hud->messageDisplayTimer)
            hud->messageDisplayTimer = 1;
    }
    if (!(gEnginePauseFlags & 1)) {
        Hud_RefreshActivePanel(hud);
        if (PauseMenu_TryBeginEquipmentSelection(hud))
            Sound_PlaySong(0x10C);
        else
            Hud_BeginSavedBlend(hud);
    }
}
