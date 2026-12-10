#ifndef GUARD_SESSION_SAVE_H
#define GUARD_SESSION_SAVE_H
#include "engine/runtime.h"
#define SESSION_SAVE_MAGIC 0x369F /* marks a written header */
#define SESSION_POINTS_MAX 9999
/* The 0x28-byte persistent header read by Save_ReadHeader. */
struct SessionSave {
    u32 playFrames;
    s32 solarBaseline;
    u8 selectedSlot, saveRequested, unknownA, daylightSaving;
    s32 points;
    u32 magic;
    u16 counterA, counterB;
    u32 region;
    u8 unknown1C[0xC];
};

extern struct SessionSave gSessionSaveStorage;

static inline void SessionSave_SetSolarBaseline(s32 baseline, struct SessionSave *session)
{
    session->solarBaseline = baseline;
}

typedef char SessionSaveSizeCheck[sizeof(struct SessionSave) == 0x28 ? 1 : -1];

#endif
