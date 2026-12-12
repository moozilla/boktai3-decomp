#ifndef GUARD_ENGINE_EWRAM_LAYOUT_H
#define GUARD_ENGINE_EWRAM_LAYOUT_H

#include "engine/heap.h"
#include "engine/resource_registry.h"
#include "engine/video/obj_tile_upload.h"

/* The general heap starts at gHeapHead and fills the space below these
 * fixed areas. Each buffer includes any reserved space up to its neighbor. */
struct EwramWorkBuffers {
    u8 bgMapCache[0x10000];
    u8 terrain[0x6A00];
    u16 backgroundPalette[256];
    u8 bgMaps[4][0x800];
    struct ObjTileUploadRequest tileUploads[1024];
};

struct EwramTables {
    struct ResourceRegistryEntry resources[32];
    u8 reservedAfterResources[0x400 - sizeof(gResourceRegistryEntries)];
    u16 randomTable[1024];
    u8 reservedAfterRandom[0x800];
    u8 gameStateStorage[0x3C00]; /* active and backup states, script variables and reserved space */
};

typedef char EwramWorkBuffersSizeCheck[sizeof(struct EwramWorkBuffers) == 0x1AC00 ? 1 : -1];
typedef char EwramTablesSizeCheck
    [sizeof(struct EwramTables) == EWRAM_END - RESOURCE_REGISTRY_ENTRIES_ADDR ? 1 : -1];

/* The first two words survive the startup RAM reset. The first is the heap guard. */
#define EWRAM_SYSTEM_SIZE 0x1000
#define HEAP_CAPACITY                                                                              \
    (EWRAM_END - EWRAM_SYSTEM_SIZE - sizeof(struct EwramWorkBuffers) -                             \
     sizeof(struct EwramTables) - (unsigned long)&gHeapHead)

/* Heap_Initialize stores HEAP_CAPACITY as the initial block size. The ROM
 * locates these areas by stepping past that block. AgbMain still loads
 * the sum of the heap and guard addresses (0x0401FB14) before subtracting
 * the heap address to reach the guard. */
#define EWRAM_SYSTEM_ADDR ((unsigned long)&gHeapHead + HEAP_CAPACITY)
#define EWRAM_WORK_ADDR   (EWRAM_SYSTEM_ADDR + EWRAM_SYSTEM_SIZE)

#define EWRAM_SYSTEM_WORDS ((u32 *)EWRAM_SYSTEM_ADDR)
#define EWRAM_WORK         ((struct EwramWorkBuffers *)EWRAM_WORK_ADDR)
#define EWRAM_TABLES       ((struct EwramTables *)(EWRAM_WORK_ADDR + sizeof(struct EwramWorkBuffers)))

#endif
