#include "engine/math/monster_particle_random.h"
#include "objects/pile_driver/pile_driver.h"
#include "objects/pile_driver/pile_driver_effects.h"
#include "gba/io_reg.h"
#include "gba/syscall.h"

void PileDriver_UpdateBackgroundEffect(struct PileDriver *panel, s32 tileX, s32 tileY, s32 screenX,
                                       s32 screenY)
{
    s32 effectAlpha;
    s32 blend;
    if (gGameState->unk618 > 0) {
        u32 frame = panel->mode;
        u32 shifted = (u32)frame << 16;
        u32 value;
        s32 alpha;
        value = shifted >> 16;
        if (value == 0)
            goto hide;
        Bg_EnableDisplay(DISPCNT_BG1_ON);
        if (value > 31) {
            alpha = 16;
            if (value > 35) {
                panel->shakeOffset =
                    ((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) >> 3) & 7;
            } else
                panel->shakeOffset = 5;
        } else {
            u32 mask;
            alpha = shifted >> 17;
            mask = 3;
            mask &= frame;
            if (!mask && panel->shakeOffset > 0)
                panel->shakeOffset--;
        }
        blend = ((16 - alpha) >> 1) + 8;
        REG_BLDALPHA = BLDALPHA_BLEND(alpha, blend);
        BgGfx_LoadTilemapSimple(1, tileX, tileY, screenX, screenY + panel->shakeOffset);
        panel->mode--;
    } else {
        CpuCopy32((u16 *)panel->palette + 16, gBgPaletteBank12, 32);
        if (panel->effectPhase == 0) {
            s32 count;

            Bg_EnableDisplay(DISPCNT_BG1_ON);
            if (++panel->mode > 63)
                panel->mode = 0;
            if (panel->mode > 32)
                count = (64 - panel->mode) >> 3;
            else
                count = panel->mode >> 3;
            effectAlpha = count + 12;
            blend = ((16 - effectAlpha) >> 1) + 8;
            REG_BLDALPHA = BLDALPHA_BLEND(effectAlpha, blend);
            panel->shakeOffset =
                ((s32)ParticleRandom_ReadDirectSample((const u16 *)RANDOM_TABLE_ADDR) >> 3) & 7;
            BgGfx_LoadTilemapSimple(1, tileX, tileY, screenX, screenY + panel->shakeOffset);
            if (!(panel->mode & 3)) {
                struct ContactPackedVector position =
                                               (*(struct ContactPackedVector *)&panel->center),
                                           velocity;
                position.x += 64;
                position.z += 64;
                velocity.x = 300;
                velocity.y = 300;
                velocity.z = 300;
                SparkParticle_Spawn(&position, 1, &velocity, 0, 0, 48, 2, 1);
            }
        } else {
            if (panel->mode == 0)
                goto hide;
            {
                union PileDriverPosition position, velocity;
                position.world = *(struct SceneVec *)&panel->center;
                position.world.x += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 500) - 250;
                position.world.y += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 500) - 250;
                position.world.z += Mod(ParticleRandom_ReadDirectSample(gRandomTable), 500) - 250;
                velocity.world.x = 0;
                velocity.world.y = (ParticleRandom_ReadDirectSample(gRandomTable) & 31) + 16;
                velocity.world.z = 0;
                PileDriver_AddParticle(panel, &position, &velocity,
                                       (ParticleRandom_ReadDirectSample(gRandomTable) & 7) + 8, 1);
            }
            Bg_EnableDisplay(DISPCNT_BG1_ON);
            effectAlpha = panel->mode >> 2;
            {
                blend = ((16 - effectAlpha) >> 1) + 8;
                REG_BLDALPHA = BLDALPHA_BLEND(effectAlpha, blend);
            }
            if (!(panel->mode & 7) && panel->shakeOffset <= 6)
                panel->shakeOffset++;
            BgGfx_LoadTilemapSimple(1, tileX, tileY, screenX, screenY + panel->shakeOffset);
            if (--panel->mode == 0)
                PileDriver_CallPendingScript(gPileDriver, 9);
        }
    }
    return;
hide: {
    u16 *shadow = &gDispCntShadow;
    u32 mask = ~DISPCNT_BG1_ON;
    mask &= *shadow;
    *shadow = mask;
}
}
