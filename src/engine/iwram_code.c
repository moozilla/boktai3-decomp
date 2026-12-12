/* ARM C copied to IWRAM 0x03000000 by AgbMain (ROM 08000350-0800145C). */
// COMPILER: agbcc_arm
// CFLAGS: -O2 -mthumb-interwork
#include "global.h"
#include "engine/ram.h"
#include "engine/runtime.h"
#include "engine/video/render.h"
#include "engine/ewram_layout.h"

/* Same cache as Palette_CacheObjectBank, with a word copy instead of CpuFastSet. */
u32 Palette_CacheObjectBankArm(u32 key, u32 *src)
{
    s32 i, n;
    u32 *dst;

    for (i = 0; i < gObjPaletteBankCount; i++) {
        if (gObjPaletteKeys[i] == key)
            return i;
    }
    if (gObjPaletteBankCount > 15)
        return 0;
    n = gObjPaletteBankCount;
    dst = (u32 *)gObjPaletteBuffer[n];
    dst[0] = src[0];
    gObjPaletteKeys[n] = key;
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    dst[4] = src[4];
    dst[5] = src[5];
    dst[6] = src[6];
    dst[7] = src[7];
    return gObjPaletteBankCount++;
}

struct IwVec {
    s16 x, y, z;
};

struct IwSpr;

struct IwObj {
    u8 pad0[8];
    u32 flags;
    u8 padC[0xE];
    u8 priority;
    u8 pad1B[5];
    struct IwVec pos;
    u16 dx;
    u16 dy;
    s16 right;
    s16 bottom;
    s16 left;
    s16 top;
    u8 scaleX;
    u8 scaleY;
    u16 angle;
    u16 count;
    u16 palBase;
    u32 attr;
    u8 pad40[8];
    u8 *palSrc;
    struct IwSpr *spr;
    u8 *tiles;
    u8 pad54[8];
    struct IwObj *next;
};

void AnimSprite_QueuePiecesArm(struct IwObj *, s32, s32, s32);

static inline s32 IwProjectScale(s32 value)
{
    if (value >= 0)
        return value >> 5;
    return -((-value) >> 5);
}

static inline void IwProject(struct IwVec *screen, struct IwVec *world)
{
    s32 x = world->x;
    s32 z = world->z;
    s32 sum, vertical, scaledSum;
    screen->x = IwProjectScale(3 * (x - z));
    scaledSum = IwProjectScale(3 * (x + z));
    sum = scaledSum;
    vertical = IwProjectScale(3 * world->y);
    screen->x = (u16)screen->x - gCameraOrigin[0] + 120;
    screen->y = sum - vertical - gCameraOrigin[1] + 80;
    screen->z = sum + vertical - gCameraOrigin[2];
}

struct IwSpr {
    u8 flags;
    u8 size;
    s16 dx;
    s16 dy;
    u16 tile;
};

extern s16 gSineTable[];
u32 Palette_CacheObjectBankArm(u32 key, u32 *src);

static inline s32 IwScale6(s32 v)
{
    return v >= 0 ? v >> 6 : -((-v) >> 6);
}

static inline s32 IwScale12(s32 v)
{
    if (v >= 0)
        return v >> 12;
    return -((-v) >> 12);
}

static inline s32 IwAddAffine(u8 angle, s32 a, s32 b)
{
    s32 n = gAffineRequestCount;
    if (n > 0x1f)
        return 0;
    gAffineRequestCount = n + 1;
    gSpriteAffineParams[n].angle = angle;
    gSpriteAffineParams[n].scaleX = a;
    gSpriteAffineParams[n].scaleY = b;
    return n;
}

static inline s32 IwAllocTiles(struct IwObj *obj, u32 tile, u8 tileCount, u8 width, u8 height)
{
    struct ObjTileUploadRequest *request;

    if (gObjTileCursor + tileCount >= 0x400)
        return -1;

    request = &EWRAM_WORK->tileUploads[gArmTileUploadCount];
    request->src = (u32)(obj->tiles + (tile << 5));
    request->transfer.desc = (width << 5) | (height << 16);
    gArmTileUploadCount++;
    return 0;
}

static inline void IwPushOam(u32 attr01, u32 attr2)
{
    s32 c = gOamCount;
    if (c <= 0x7f) {
        gOamCount = c + 1;
        gOamBuffer[c].attributes = attr01;
        gOamBuffer[c].tile = attr2;
        gVideoUploadFlags |= 1;
    }
}

static inline void IwPushOamZ(u32 attr01, u32 attr2, s32 z, u32 prio)
{
    s32 c = gPendingOamCount;
    if (c <= 0x7f) {
        struct OamEntry *o = &gPendingOamBuffer[c];
        gPendingOamCount = c + 1;
        o->attributes = attr01;
        o->tile = attr2;
        o->depth = (z + 0x80) << 8;
        gOamPriorityCounts[prio]++;
    }
}

// Cull the pieces and share one palette lookup between all pieces with the same key.
void AnimSprite_QueuePiecesArm(struct IwObj *obj, s32 x, s32 y, s32 z)
{
    u32 attributes[64];
    u8 shapeIds[64];
    u16 tiles[64];
    u8 paletteIndex[64];
    u32 paletteKeys[16];
    u8 affineMatrices[4];
    u32 paletteBanks[16];
    s32 i;
    s32 visibleCount = 0;
    s32 paletteCount = 0;
    s32 sine, cosine;
    u32 objectFlags;
    u32 flipX, flipY;
    struct IwSpr *piece;
    s32 j;
    s32 tileCount;

    flipX = obj->flags & 4;
    flipY = obj->flags & 8;
    z = z >= 0 ? z >> 1 : -((-z) >> 1);
    if (z < -0x80)
        z = -0x80;
    else if (z > 0x7f)
        z = 0x7f;

    objectFlags = 0;
    if (((gSpriteMosaicAttr & 1) && obj->priority != 0 && !(obj->flags & 0x10000)) ||
        (obj->flags & 0x800))
        objectFlags |= 0x1000;
    if (gSpriteAttrFlags != 0) {
        if (obj->flags & 0x4000)
            objectFlags |= 0x400;
    }
    if (obj->flags & 0x100)
        objectFlags |= 0x800;

    if (!(obj->flags & 2)) {
        sine = cosine = 0;
    } else {
        s32 scaleX = obj->scaleX;
        s32 scaleY = obj->scaleY;
        s32 idx;

        if (flipX)
            scaleX = -scaleX;
        if (flipY)
            scaleY = -scaleY;
        if (obj->flags & 0x20000) {
            objectFlags |= 0x100;
        } else {
            if ((scaleX < 0 ? -scaleX : scaleX) > 0x3c || (scaleY < 0 ? -scaleY : scaleY) > 0x3c ||
                obj->angle != 0)
                objectFlags |= 0x300;
            else
                objectFlags |= 0x100;
        }
        affineMatrices[0] = IwAddAffine(obj->angle, (s8)scaleX, (s8)scaleY);
        if (obj->flags & 0x8000) {
            affineMatrices[1] = IwAddAffine(obj->angle, (s8)-scaleX, (s8)scaleY);
            affineMatrices[2] = IwAddAffine(obj->angle, (s8)scaleX, (s8)-scaleY);
            affineMatrices[3] = IwAddAffine(obj->angle, (s8)-scaleX, (s8)-scaleY);
        } else {
            affineMatrices[1] = affineMatrices[0];
            affineMatrices[2] = affineMatrices[0];
            affineMatrices[3] = affineMatrices[0];
        }
        idx = (u16)obj->angle;
        sine = gSineTable[(-idx) & 0xff];
        cosine = gSineTable[(-idx + 0x40) & 0xff];
    }

    piece = obj->spr;
    for (i = 0; i < obj->count; i++, piece++) {
        u32 shape = piece->size;
        s32 width = gSpriteWidthPixels[shape];
        s32 height = gSpriteHeightPixels[shape];
        u32 pieceFlags = objectFlags;
        s32 px, py;

        if (!(obj->flags & 2)) {
            s32 right, bottom;
            px = piece->dx;
            py = piece->dy;
            right = px + width;
            bottom = py + height;
            if (flipX) {
                s32 t = px;
                px = -right;
                right = -t;
            }
            if (flipY) {
                s32 t = py;
                py = -bottom;
                bottom = -t;
            }
            px += x;
            py += y;
            if (flipX != (piece->flags & 4))
                pieceFlags |= 0x10000000;
            if (flipY != (piece->flags & 8))
                pieceFlags |= 0x20000000;
            if (!(obj->flags & 0x40)) {
                right += x;
                bottom += y;
                if (right < 0)
                    continue;
                if (px > 0xF0)
                    continue;
                if (bottom < 0)
                    continue;
                if (py > 0xA0)
                    continue;
            }
        } else {
            s32 halfWidth = width >> 1;
            s32 halfHeight = height >> 1;
            s32 sx = IwScale6((piece->dx + halfWidth) * obj->scaleX);
            s32 sy = IwScale6((piece->dy + halfHeight) * obj->scaleY);
            s32 ey, rx, ry;
            u32 idx;

            if (flipX)
                sx = -sx;
            ey = sy;
            if (flipY)
                ey = -sy;
            if (piece->flags & 4)
                idx = 1;
            else
                idx = 0;
            if (piece->flags & 8)
                idx |= 2;
            pieceFlags |= (u32)affineMatrices[idx] << 25;
            rx = IwScale12(sx * cosine - ey * sine);
            px = rx - halfWidth;
            ry = IwScale12(sx * sine + ey * cosine);
            py = ry - halfHeight;
            if ((pieceFlags & 0x300) == 0x300) {
                s32 doubleHeight = height * 2;
                px = px - halfWidth;
                py = py - halfHeight;
                px += x;
                py += y;
                if (px + width * 2 < 0)
                    continue;
                if (px > 0xF0)
                    continue;
                if (py + doubleHeight < 0)
                    continue;
                if (py > 0xA0)
                    continue;
            } else {
                px += x;
                py += y;
                if (px + width < 0)
                    continue;
                if (px > 0xF0)
                    continue;
                if (py + height < 0)
                    continue;
                if (py > 0xA0)
                    continue;
            }
        }

        {
            u32 key;
            tiles[visibleCount] = piece->tile & 0xfff;
            key = piece->tile >> 12;
            for (j = 0; j < paletteCount && paletteKeys[j] != key; j++)
                ;
            paletteIndex[visibleCount] = j;
            if (j == paletteCount) {
                paletteCount = j + 1;
                paletteKeys[j] = key;
            }
            shapeIds[visibleCount] = shape;
            attributes[visibleCount] =
                (gSpriteShapeAttr[shape] | obj->attr) | ((py & 0xff) | ((px & 0x1ff) << 16));
            attributes[visibleCount] |= pieceFlags;
            visibleCount++;
        }
    }

    if (visibleCount <= 0)
        return;

    {
        u8 *palettes = obj->palSrc;
        for (j = 0; j < paletteCount; j++) {
            paletteBanks[j] = Palette_CacheObjectBankArm(obj->palBase + paletteKeys[j],
                                                         (u32 *)(palettes + (paletteKeys[j] << 5)));
        }
    }

    if (obj->flags & 0x20) {
        for (j = 0; j < visibleCount; j++) {
            u32 shape = shapeIds[j];
            u32 firstTile = tiles[j];
            u8 width = gSpriteWidthTiles[shape];
            u8 height = gSpriteHeightTiles[shape];
            tileCount = gSpriteTileArea[shape];
            if (IwAllocTiles(obj, firstTile, tileCount, width, height) < 0)
                return;
            IwPushOam(attributes[j], (u32)gObjTileCursor | (obj->priority << 10) |
                                         (paletteBanks[paletteIndex[j]] << 12));
            gMainSpriteTileSum += tileCount;
            gObjTileCursor += tileCount;
        }
    } else {
        for (j = 0; j < visibleCount; j++) {
            u32 shape = shapeIds[j];
            u32 firstTile = tiles[j];
            u8 width = gSpriteWidthTiles[shape];
            u8 height = gSpriteHeightTiles[shape];
            tileCount = gSpriteTileArea[shape];
            if (IwAllocTiles(obj, firstTile, tileCount, width, height) < 0)
                return;
            IwPushOamZ(attributes[j],
                       (u32)gObjTileCursor | (obj->priority << 10) |
                           (paletteBanks[paletteIndex[j]] << 12),
                       z, obj->priority);
            gMainSpriteTileSum += tileCount;
            gObjTileCursor += tileCount;
        }
    }
}

void AnimSprite_RenderProjectedListArm(void)
{
    struct IwObj *o;
    u32 mask;
    s32 x, y, z;
    struct IwVec s;

    mask = ((gSceneEffectPalettePhase & 1) ? 0x200 : 0x400) + 1;
    for (o = gMainSpriteListHeads[gRenderListIndex]; o != 0; o = o->next) {
        if (o->flags & mask)
            continue;
        if (!(o->flags & 0x10)) {
            IwProject(&s, &o->pos);
            x = s.x + o->dx;
            y = s.y + o->dy;
            z = s.z;
        } else {
            x = o->pos.x + o->dx;
            y = o->pos.y + o->dy;
            z = o->pos.z;
        }
        if (o->flags & 0x40) {
            if (x + o->left < 0)
                continue;
            if (y + o->top < 0)
                continue;
            if (x + o->right > 0xF0)
                continue;
            if (y + o->bottom > 0xA0)
                continue;
        }
        AnimSprite_QueuePiecesArm(o, x, y, z);
    }
}

void AnimSprite_RenderCameraRelativeListArm(void)
{
    struct IwObj *o;
    u32 mask;
    s32 x, y, z;

    mask = ((gSceneEffectPalettePhase & 1) ? 0x200 : 0x400) + 1;
    for (o = gMainSpriteListHeads[gRenderListIndex]; o != 0; o = o->next) {
        if (o->flags & mask)
            continue;
        x = (s16)(o->pos.x + o->dx);
        y = (s16)(o->pos.y + o->dy);
        z = o->pos.z;
        if (!(o->flags & 0x40)) {
            if (x + o->left < 0)
                continue;
            if (y + o->top < 0)
                continue;
            if (x + o->right > 0xF0)
                continue;
            if (y + o->bottom > 0xA0)
                continue;
        }
        AnimSprite_QueuePiecesArm(o, x, y, z);
    }
}

void AnimSprite_RenderFlaggedListArm(void)
{
    struct IwObj *o;
    u32 mask;
    s32 x, y, z;
    struct IwVec s;

    mask = ((gSceneEffectPalettePhase & 1) ? 0x200 : 0x400) + 1;
    for (o = gMainSpriteListHeads[gRenderListIndex]; o != 0; o = o->next) {
        if (o->flags & mask)
            continue;
        if (!(o->flags & 0x1000))
            continue;
        if (!(o->flags & 0x10)) {
            IwProject(&s, &o->pos);
            x = (s16)(s.x + o->dx);
            y = (s16)(s.y + o->dy);
            z = s.z;
        } else {
            x = (s16)(o->pos.x + o->dx);
            y = (s16)(o->pos.y + o->dy);
            z = o->pos.z;
        }
        if (!(o->flags & 0x40)) {
            if (x + o->left < 0)
                continue;
            if (y + o->top < 0)
                continue;
            if (x + o->right > 0xF0)
                continue;
            if (y + o->bottom > 0xA0)
                continue;
        }
        AnimSprite_QueuePiecesArm(o, x, y, z);
    }
}

void AnimSprite_RenderOverlayListArm(void)
{
    struct IwObj *o;
    u32 mask;
    s32 x, y, z;
    struct IwVec s;

    mask = ((gSceneEffectPalettePhase & 1) ? 0x200 : 0x400) + 1;
    for (o = gMainSpriteListHeads[gRenderListIndex]; o != 0; o = o->next) {
        if (o->flags & mask)
            continue;
        if (!(o->flags & 0x2000))
            continue;
        if (!(o->flags & 0x10)) {
            IwProject(&s, &o->pos);
            x = (s16)(s.x + o->dx);
            y = (s16)(s.y + o->dy);
            z = s.z;
        } else {
            x = (s16)(o->pos.x + o->dx);
            y = (s16)(o->pos.y + o->dy);
            z = o->pos.z;
        }
        AnimSprite_QueuePiecesArm(o, x, y, z);
    }
}
