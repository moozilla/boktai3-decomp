#ifndef GUARD_INCLUDE_SCENE_CAMERA_SCENE_CAMERA_VECTOR_LAYOUT_H
#define GUARD_INCLUDE_SCENE_CAMERA_SCENE_CAMERA_VECTOR_LAYOUT_H

#include "global.h"
#include "engine/video/render.h"

struct SceneCameraVector {
    u16 x;
    u16 y; /* confidence=low */
    u16 z; /* confidence=low */
    u16 w; /* confidence=low */
} __attribute__((aligned(4)));

typedef char SceneCameraVectorSizeCheck[sizeof(struct SceneCameraVector) == 0x8 ? 1 : -1];

static inline s32 SceneCamera_ScaleAxis(s32 input)
{
    s32 value = input * 3;
    return value >= 0 ? value >> 5 : -(-value >> 5);
}

/* The isometric projection of a world position: the scroll origin that centers it. */
static inline void SceneCamera_Project(struct SceneCameraVector *out,
                                       const struct CameraPosition *in)
{
    s32 x = in->x;
    s32 z = in->z;
    s32 depth, height;
    out->x = SceneCamera_ScaleAxis(x - z);
    depth = SceneCamera_ScaleAxis(x + z);
    height = SceneCamera_ScaleAxis(in->y);
    out->y = depth - height;
    out->z = depth + height;
}

#endif
