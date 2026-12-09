#include "global.h"
#include "engine/video/display_keyframe.h"
#include "scene/actor/scene_actor_components.h"
#include "engine/video/sprite.h"
#include "scene/terrain/terrain_collision.h"
#include "scene/terrain/terrain_overlay.h"

int abs(int);

struct SceneActorBody *SceneBody_GetById(u16);

void TerrainOverlay_AddActor(struct TerrainOverlay *overlay, u16 id)
{
    struct TerrainOverlayEntry *entry = overlay->entries;
    s32 i;
    for (i = 0; i < overlay->actorCount; entry++, i++) {
        if (!entry->used)
            break;
    }
    if (i != overlay->actorCount) {
        entry->actor = SceneBody_GetById(id);
        if (entry->actor != 0) {
            entry->used = 1;
            entry->id = id;
        }
    }
}

void TerrainOverlay_RemoveActor(struct TerrainOverlay *s, u16 id)
{
    struct TerrainOverlayEntry *e = s->entries;
    s32 i;
    for (i = 0; i < s->actorCount; e++, i++) {
        if (e->id == id) {
            e->used = 0;
            e->actor = 0;
            e->id = 0;
            return;
        }
    }
}

struct TerrainOverlay *ResourceRegistry_GetResource(u16);

s32 TerrainOverlay_QueueCommand(u32 type, u32 id)
{
    struct TerrainOverlay *p = ResourceRegistry_GetResource(0x7BE3);
    if (!p)
        return -1;
    if (p->count > 15)
        return -1;
    p->commands[p->count][0] = type;
    p->commands[p->count][1] = id;
    p->count++;
    return 0;
}

u32 TerrainOverlay_QueueAddActor(u32 *p)
{
    return TerrainOverlay_QueueCommand(0, *p);
}

u32 TerrainOverlay_QueueRemoveActor(u32 *p)
{
    return TerrainOverlay_QueueCommand(1, *p);
}

u8 *TerrainModifiers_FindCellOverride(s32, s32);

s32 Sprite_LinkToList(struct DisplaySequenceSprite *, u32);

static inline struct TerrainCell *baseCell(s32 index)
{
    struct TerrainCell *cell;
    if (!gTerrainMap->cells)
        return 0;
    cell = &((struct TerrainGrid *)gTerrainMap->cells)->cells[index];
    return cell;
}

static inline u16 rowOffset(s32 row)
{
    return gTerrainMap->rows[row];
}

static inline s32 SceneBody_TestFlags(const struct SceneActorBody *body, u32 mask)
{
    if (body->flags & mask)
        return 1;
    return 0;
}

s32 TerrainOverlay_Update(struct TerrainOverlay *overlay)
{
    s32 heights[4], tiles[4], xs[3], zs[3], indices[3];
    s32 i, j, used;
    struct DisplaySequenceSprite *drawable;
    struct TerrainOverlayEntry *entry;
    if (!overlay->initialized) {
        overlay->initialized = 1;
        for (i = 0; i < overlay->drawableCount; i++) {
            if (!overlay->drawables[i].active)
                Sprite_LinkToList(&overlay->drawables[i], 0);
        }
    }
    for (i = 0; i < overlay->count; i++) {
        switch (overlay->commands[i][0]) {
            case 0:
                TerrainOverlay_AddActor(overlay, overlay->commands[i][1]);
                break;
            case 1:
                TerrainOverlay_RemoveActor(overlay, overlay->commands[i][1]);
                break;
        }
    }
    overlay->count = 0;
    used = 0;
    drawable = overlay->drawables;
    entry = overlay->entries;
    for (j = 0; j < overlay->actorCount; j++, entry++) {
        const struct SceneActorBody *actor = entry->actor;
        s32 quadrant, yFixed, y, x, z;
        if (!entry->used)
            continue;
#ifdef UBFIX
        /* SceneBody_Unregister can leave the overlay holding a recycled body. */
        if (SceneBody_GetById(entry->id) != actor) {
            entry->used = 0;
            entry->id = 0;
            entry->actor = 0;
            continue;
        }
#endif
        if (actor->keyframeDisplay && (actor->keyframeDisplay->flags & 1))
            continue;
        {
            const struct DisplaySequenceSprite *sprite = actor->sprite;
            if (sprite && (sprite->flags & 1))
                continue;
        }
        if (SceneBody_TestFlags(actor, 1))
            continue;
        yFixed = actor->position.y & 0xFF00;
        x = actor->position.x >> 8;
        z = actor->position.z >> 8;
        y = yFixed >> 8;
        heights[0] = y;
        tiles[0] = 255;
        if ((actor->position.x & 255) <= 63) {
            if ((actor->position.z & 255) <= 63) {
                xs[0] = x + 1;
                zs[0] = z;
                xs[1] = x + 1;
                zs[1] = z + 1;
                xs[2] = x;
                zs[2] = z + 1;
                quadrant = 0;
            } else {
                xs[0] = x - 1;
                zs[0] = z + 1;
                xs[1] = x;
                zs[1] = z + 1;
                xs[2] = x + 1;
                zs[2] = z + 1;
                quadrant = 1;
            }
        } else {
            if ((actor->position.z & 255) <= 63) {
                xs[0] = x + 1;
                zs[0] = z - 1;
                xs[1] = x + 1;
                zs[1] = z;
                xs[2] = x + 1;
                zs[2] = z + 1;
                quadrant = 2;
            } else {
                xs[0] = x + 1;
                zs[0] = z;
                xs[1] = x + 1;
                zs[1] = z + 1;
                xs[2] = x;
                zs[2] = z + 1;
                quadrant = 3;
            }
        }
        for (i = 0; i < 3; i++) {
            struct TerrainCell *cell;
            u8 *dynamic;
            s32 index = rowOffset(zs[i]) + xs[i];
            indices[i] = index;
            dynamic = TerrainModifiers_FindCellOverride(index, 1);
            if (dynamic)
                cell = &((struct TerrainCellOverride *)dynamic)->cell;
            else
                cell = &((struct TerrainGrid *)gTerrainMap->cells)->cells[index];
            if (!cell || (cell->flags & 16)) {
                heights[i + 1] = 0;
                tiles[i + 1] = 255;
            } else {
                s32 height = cell->shapeAndHeight & 15;
                s32 delta;
                heights[i + 1] = height;
                delta = abs(height - heights[0]);
                if (delta > 1) {
                    struct TerrainCell *base = baseCell(indices[i]);
                    if (!base || (base->flags & 16))
                        tiles[i + 1] = 255;
                    else if ((base->shapeAndHeight & 15) <= heights[0])
                        tiles[i + 1] = cell->attribute;
                    else
                        tiles[i + 1] = base->attribute;
                } else
                    tiles[i + 1] = cell->attribute;
            }
        }
        for (i = 0; i < 3; i++) {
            u32 key, *slot;
            s32 k;
            if (heights[0] >= heights[i + 1] || tiles[i + 1] == 255)
                continue;
            if (quadrant == 1 && heights[0] >= heights[2])
                continue;
            if (quadrant == 2 && heights[0] >= heights[2])
                continue;
            key = indices[i] | (y << 16);
            slot = overlay->keys;
            for (k = 0; k < used; k++, slot++)
                if (*slot == key)
                    break;
            if (k != used)
                continue;
            drawable->frame = tiles[i + 1];
            drawable->position.x = (xs[i] << 8) + 128;
            drawable->position.y = yFixed;
            drawable->position.z = (zs[i] << 8) + 128;
            drawable->flags &= ~1;
            *slot = key;
            used++;
            drawable++;
        }
    }
    for (; used < overlay->drawableCount; drawable++, used++)
        drawable->flags |= 1;
    return 0;
}

s32 TerrainOverlay_DestroyDrawables(struct TerrainOverlay *overlay)
{
    s32 i;
    for (i = 0; i < overlay->drawableCount; i++) {
        if (overlay->drawables[i].active)
            Sprite_Remove(&overlay->drawables[i]);
    }
    return 0;
}

static const u8 sTerrainOverlayDefaultModelName[] = {0x6D, 0x61, 0x73, 0x6B, 0x5F, 0x74, 0x65, 0x73,
                                                     0x74, 0x5F, 0x30, 0x30, 0x0,  0x0,  0x0,  0x0};

u16 String_Hash(const u8 *);

void Sprite_InitUnlinked(struct DisplaySequenceSprite *, const u8 *, u32);

void Video_SetBlendControl(s32, s32, s32);

void Video_SetBlendAlpha(s32, s32);

void ResourceRegistry_RegisterResource(u16, void *, s32);

s32 TerrainOverlay_Initialize(struct TerrainOverlay *p, u32 id, u32 resource)
{
    s32 i;
    s32 result;
    p->id = id;
    p->resource = resource;
    p->initialized = 0;
    p->count = 0;
    if (Script_SeekToKeyword('m')) {
        s32 key = Script_GetValue();
        result = AnimData_Load(p->model, key);
    } else
        result = AnimData_Load(p->model, String_Hash(sTerrainOverlayDefaultModelName));
    if (!result)
        return -1;
    for (i = 0; i < p->drawableCount; i++) {
        struct DisplaySequenceSprite *d = &p->drawables[i];
        Sprite_InitUnlinked(d, p->model, 1);
        d->attributes |= 0x400;
    }
    Video_SetBlendControl(2, 12, 44);
    Video_SetBlendAlpha(0, 16);
    ResourceRegistry_RegisterResource(0x7BE3, p, 0);
    return 0;
}

void *TerrainOverlay_CreateFromScript(u16 id, u16 resource)
{
    struct TerrainOverlay *overlay;
    s32 actorCount;
    s32 drawablesSize;
    s32 drawablesOffset;
    if (Script_SeekToKeyword('n'))
        actorCount = Script_GetValue();
    else
        actorCount = 8;
    drawablesSize = actorCount * 3 * sizeof(struct DisplaySequenceSprite);
    drawablesOffset = sizeof(*overlay) + (actorCount - 1) * sizeof(struct TerrainOverlayEntry);
    overlay = Task_Create(9, drawablesSize + drawablesOffset + actorCount * 3 * sizeof(u32));
    if (overlay != 0) {
        Task_SetCallbacks(overlay, TerrainOverlay_Update, TerrainOverlay_DestroyDrawables);
        overlay->drawables = (struct DisplaySequenceSprite *)((u8 *)overlay + drawablesOffset);
        overlay->keys = (u32 *)((u8 *)overlay->drawables + drawablesSize);
        overlay->actorCount = actorCount;
        overlay->drawableCount = actorCount * 3;
        if (TerrainOverlay_Initialize(overlay, id, resource) < 0) {
            Task_Kill(overlay);
            return 0;
        }
    }
    return overlay;
}

s32 CentipedeOverlay_Create(void)
{
    s32 type = Script_GetKeywordValue('m', 0);
    s32 id = Script_GetKeywordValue('n', 0);
    if (id == 0)
        return -1;
    return TerrainOverlay_QueueCommand(type, id);
}
