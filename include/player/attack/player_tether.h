#ifndef GUARD_PLAYER_TETHER_H
#define GUARD_PLAYER_TETHER_H

#include "engine/math/scene_vec_polar.h"
#include "player/player.h"

void Sound_PlaySong(u32);

enum PlayerTetherStyle { PLAYER_TETHER_DASH, PLAYER_TETHER_GRAB };

/* At frame five the orbit pivots by a quarter turn, then expands. */
enum { PLAYER_TETHER_PIVOT_FRAME = 5 };

static inline s32 PlayerTether_RoundToQuarter(u8 direction)
{
    return ((direction - 0x20) & ~0x3F) + 0x40;
}

static inline u16 PlayerTether_BeginOrbit(struct Player *p, enum PlayerTetherStyle style)
{
    if (p->tetherFrame == 0) {
        if (style == PLAYER_TETHER_GRAB) {
            p->targetOrbitAngle = p->body.direction;
            Sound_PlaySong(0x4F6);
            Sound_PlaySong(0x576);
        } else {
            p->targetOrbitAngle = PlayerTether_RoundToQuarter(p->body.direction);
            Sound_PlaySong(0x4FC);
            Sound_PlaySong(0x4FA);
        }
    }
    return p->tetherFrame;
}

static inline s32 PlayerTether_ExtendedRadius(const struct Player *p)
{
    return (p->tetherFrame + 75) * 2;
}

static inline s32 PlayerTether_PivotRadius(const struct Player *p)
{
    return (p->tetherFrame >> 1) + 20;
}

#endif
