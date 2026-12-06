#include "global.h"
#include "engine/video/sprite_drawable_api.h"
// Links the sprite into the first or second effect list (flag 0x80) if not already linked

// Re-queues an idle particle; flag 0x80 picks the second list.
void Effect_EnsureLinked(struct SpriteDrawable *sprite, u32 flags)
{
    if (!sprite->linked) {
        u32 secondList = flags & 0x80;
        Effect_LinkToList(sprite, secondList != 0);
    }
}
