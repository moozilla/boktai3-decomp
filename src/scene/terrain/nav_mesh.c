#include "scene/terrain/terrain_cell_probe.h"
#include "global.h"
#include "engine/engine.h"
#include "scene/terrain/nav_mesh.h"
#include "engine/engine_globals.h"
#include "scene/motion/scene_actor_terrain.h"
#include "scene/terrain/terrain_sampling.h"
#include "scene/terrain/nav_steering.h"

void *ScriptProc_Start(u16, u16);

/* Install the requested navigation archive or clear the map slot if the resource is missing. */

u32 NavMesh_LoadResource(u16 id)
{
    void *navigation = ScriptProc_Start(0xF63B, id);
    if (navigation)
        gTerrainMap->navigation = navigation;
    else
        gTerrainMap->navigation = NULL;
    return 0;
}

void Terrain_SetNavMeshes(void *v)
{
    gTerrainMap->navigation = v;
}

u32 NavMesh_IsPointInsideRegion(struct NavMeshRegion *r, const struct ContactPosition *pt, u32 i)
{
    struct NavMeshRegion *e = r + i;
    s32 x = pt->x;
    if (x >= (e->x0 << 8) && x < (e->x1 << 8)) {
        s32 y = pt->z;
        if (y >= (e->z0 << 8) && y < (e->z1 << 8))
            return 1;
    }
    return 0;
}

u16 PairTable_Lookup(u16 *table, u16 stride, s32 a, s32 b)
{
    if (a == b)
        return 0;
    if (a > b)
        return table[b * stride + a - ((b + 2) * (b + 1) >> 1)];
    return table[a * stride + b - ((a + 2) * (a + 1) >> 1)];
}

static inline struct NavMeshGraph *GetMesh(struct NavMeshResource *res, u32 idx)
{
    u32 byteOffset = idx << 2;
    u32 *offset = res->offsets;
    offset = (u32 *)((u8 *)offset + byteOffset);
    return (void *)((u8 *)res + *offset);
}

u32 Nav_IsPositionInMesh(struct NavMeshQuery *q, void *unused, struct ContactPosition *pos)
{
    struct NavMeshResource *resource = gTerrainMap->navigation;
    struct TerrainCell *props = cellProps(Terrain_GetCellIndex(pos));
    u32 flags = props->flags;
    s32 meshIndex;
    if (flags & 2)
        return 0;
    for (meshIndex = 0; meshIndex < resource->count; meshIndex++) {
        struct NavMeshGraph *mesh = GetMesh(resource, meshIndex);
        struct NavMeshRegion *regions = (void *)((u8 *)mesh + mesh->regionOffset);
        s32 i;
        for (i = 0; i < mesh->count; i++) {
            if (NavMesh_IsPointInsideRegion(regions, pos, i)) {
                if (meshIndex == q->mesh)
                    return 1;
                return 0;
            }
        }
    }
    return 0;
}

struct NavMeshRoute {
    u16 status;
    u8 unk2[2];
    u16 mesh;
    u16 region;
    u16 targetNode;
    u16 waypointNode;
    struct ContactPosition destination;
    struct ContactPosition origin;
    struct ContactPosition waypoint;
};

#define NAV_MESH_GET_NODE(out, nodes, region, slot)                                                \
    do {                                                                                           \
        (out) = &(nodes)[(region)->nodes[(slot)]];                                                 \
    } while (0)

#define NAV_MESH_GATHER_LINK_MEMBERS(node, regionTable, position, found, count, j, t)              \
    for (j = 0; j <= 5 && node->regions[j] != 0xFF && count <= 5; j++) {                           \
        if (node->regions[j] != found[0] &&                                                        \
            NavMesh_IsPointInsideRegion(regionTable, position, node->regions[j])) {                \
            s32 isNew = 1;                                                                         \
            for (t = 0; t < count; t++) {                                                          \
                if (found[t] == node->regions[j])                                                  \
                    isNew = 0;                                                                     \
            }                                                                                      \
            if (isNew) {                                                                           \
                found[count] = node->regions[j];                                                   \
                count++;                                                                           \
            }                                                                                      \
        }                                                                                          \
    }

/* Advance from the slot that supplied the current destination node. */

static inline s32 NavMesh_NextNodeSlot(s32 *currentSlot, s32 slot)
{
    *currentSlot = slot;
    return *currentSlot + 1;
}

/* Returns 2 for the cached endpoints, 1 for a route, or 0 if no route exists. */

u32 NavMesh_FindRoute(struct NavMeshRoute *route, const struct ContactPosition *from,
                      const struct ContactPosition *to)
{
    s32 i;
    struct NavMeshResource *table;
    struct NavMeshGraph *mesh;
    struct NavMeshRegion *regions;
    struct NavMeshRegion *destinationRegion;
    struct NavMeshNode *nodes;
    u16 *dist;
    struct NavMeshRegion *originRegion;
    u16 destinationRegions[6];
    u16 originRegions[6];
    u32 shortest, waypointNode, targetNode;
    u16 destinationCount;
    u16 originCount;
    s32 meshId;
    s32 regionId;
    s32 j, k, t, u, v;

    if (route->destination.x == to->x && route->destination.z == to->z &&
        route->origin.x == from->x && route->origin.z == from->z)
        return 2;
    table = gTerrainMap->navigation;
    route->destination.x = to->x;
    route->destination.z = to->z;

    meshId = 0xFF;
    regionId = 0xFF;
    mesh = 0;
    regions = 0;

    for (i = 0; i < table->count; i++) {
        mesh = GetMesh(table, i);
        regions = (void *)((u8 *)mesh + mesh->regionOffset);
        for (k = 0; k < mesh->count; k++) {
            if (NavMesh_IsPointInsideRegion(regions, to, k)) {
                meshId = i;
                regionId = k;
                /* Stop at the first region containing the destination. */
                i = table->count;
                k = mesh->count;
            }
        }
    }

    if (regionId == 0xFF) {
        route->status = 0;
        return 0;
    }
    if (route->mesh != meshId) {
        route->status = 0;
        return 0;
    }
    if (route->region == regionId) {
        route->waypoint = route->destination = *to;
        route->origin = *from;
        route->status = 6;
        return 1;
    }
    if (mesh == 0 || regions == 0)
        return 0;

    nodes = (void *)((u8 *)mesh + mesh->nodeOffset);
    dist = (void *)((u8 *)mesh + mesh->distanceOffset);
    for (t = 0; t < 6; t++)
        destinationRegions[t] = 0xFF;

    destinationRegion = &regions[regionId];
    destinationRegions[0] = regionId;
    destinationCount = 1;
    {
        s32 currentSlot;
        for (i = 0; i <= 11 && destinationRegion->nodes[i] != 0xFF && destinationCount <= 5;
             i = NavMesh_NextNodeSlot(&currentSlot, i)) {
            struct NavMeshNode *node;
            NAV_MESH_GET_NODE(node, nodes, destinationRegion, i);
            NAV_MESH_GATHER_LINK_MEMBERS(node, regions, to, destinationRegions, destinationCount, j,
                                         t);
        }
    }

    for (t = 0; t < 6; t++)
        originRegions[t] = 0xFF;
    originRegion = &regions[route->region];
    originRegions[0] = route->region;
    originCount = 1;
    for (i = 0; i <= 11 && originRegion->nodes[i] != 0xFF && originCount <= 5; i++) {
        struct NavMeshNode *node;
        NAV_MESH_GET_NODE(node, nodes, originRegion, i);
        NAV_MESH_GATHER_LINK_MEMBERS(node, regions, from, originRegions, originCount, j, t);
    }
    for (i = 0; i < originCount; i++) {
        for (j = 0; j < destinationCount; j++) {
            if (originRegions[i] == destinationRegions[j]) {
                route->waypoint = route->destination = *to;
                route->origin = *from;
                route->status = 6;
                return 1;
            }
        }
    }

    shortest = 0xFFFF;
    waypointNode = 0xFF;
    targetNode = 0xFF;
    for (i = 0; i < originCount; i++) {
        originRegion = &regions[originRegions[i]];
        for (j = 0; j < destinationCount; j++) {
            destinationRegion = &regions[destinationRegions[j]];
            for (u = 0; u <= 11 && destinationRegion->nodes[u] != 0xFF; u++) {
                for (v = 0; v <= 11 && originRegion->nodes[v] != 0xFF; v++) {
                    u32 d = PairTable_Lookup(dist, mesh->nodeCount, destinationRegion->nodes[u],
                                             originRegion->nodes[v]);
                    if (d < shortest) {
                        shortest = d;
                        waypointNode = originRegion->nodes[v];
                        targetNode = destinationRegion->nodes[u];
                    } else if (d == shortest && shortest != 0xFFFF) {
                        s32 dx, dz, candidateDistance, previousDistance;
                        dx = from->x - nodes[originRegion->nodes[v]].x;
                        dz = from->z - nodes[originRegion->nodes[v]].z;
                        candidateDistance = dx * dx + dz * dz;
                        dx = from->x - nodes[waypointNode].x;
                        dz = from->z - nodes[waypointNode].z;
                        previousDistance = dx * dx + dz * dz;
                        if (candidateDistance < previousDistance) {
                            waypointNode = originRegion->nodes[v];
                            targetNode = destinationRegion->nodes[u];
                        }
                    }
                }
            }
        }
    }

    if (shortest <= 0xFFFE) {
        route->targetNode = targetNode;
        route->destination = *to;
        route->origin = *from;
        route->waypointNode = waypointNode;
        route->waypoint.x = nodes[waypointNode].x;
        route->waypoint.y = 0;
        route->waypoint.z = nodes[waypointNode].z;
        route->status = 3;
        return 1;
    }
    route->status = 0;
    return 0;
}

int Terrain_ApplyBlocked(struct NavMeshRoute *route, void *origin, struct ContactPosition *pos)
{
    u8 *props = SceneActorTerrain_GetCell(Terrain_GetCellIndex(pos));
    u32 flags = ((struct TerrainCell *)props)->flags;
    if (flags & 2) {
        route->status = 0;
        return 0;
    }
    return NavMesh_FindRoute(route, origin, pos);
}

/* NavMesh_ClearProbeFlags: Clears the navigation probe's flag word */

void NavMesh_ClearProbeFlags(u16 *p)
{
    *p = 0;
}

u32 NavMesh_ConsumeProbeEvent(u16 *p)
{
    if (*p & 2) {
        *p &= ~2;
        return 1;
    }
    return 0;
}

void NavMesh_UpdateContainingRegion(struct NavMeshResource *resource, struct NavMeshQuery *query,
                                    struct ContactPosition *position)
{
    struct NavMeshGraph *mesh = GetMesh(resource, query->mesh);
    struct NavMeshRegion *regions = (void *)((u8 *)mesh + mesh->regionOffset);
    struct NavMeshNode *links;
    struct NavMeshRegion *region;
    s32 i, j;

    if (NavMesh_IsPointInsideRegion(regions, position, query->region))
        return;
    links = (void *)((u8 *)mesh + mesh->nodeOffset);
    region = &regions[query->region];
    for (i = 0; i < 12 && region->nodes[i] != 0xff; i++) {
        struct NavMeshNode *link;
        link = &links[region->nodes[i]];
        for (j = 0; j < 6; j++) {
            if (link->regions[j] == 0xff)
                j = 6;
            else if (link->regions[j] != query->region &&
                     NavMesh_IsPointInsideRegion(regions, position, link->regions[j])) {
                query->region = link->regions[j];
                return;
            }
        }
    }
    for (i = 0; i < mesh->count; i++) {
        if (i != query->region && NavMesh_IsPointInsideRegion(regions, position, i)) {
            query->region = i;
            return;
        }
    }
    for (i = 0; i < resource->count; i++) {
        if (i == query->mesh)
            continue;
        mesh = GetMesh(resource, i);
        regions = (void *)((u8 *)mesh + mesh->regionOffset);
        for (j = 0; j < mesh->count; j++) {
            if (NavMesh_IsPointInsideRegion(regions, position, j)) {
                query->mesh = i;
                query->region = j;
                return;
            }
        }
    }
}

/* NavMesh_StepTowardTarget: once the probe reaches its current waypoint node,
 * picks the neighbouring node with the smallest pair-table distance to the
 * target node and makes it the next waypoint (tentative). */

void NavMesh_StepTowardTarget(struct NavMeshResource *resource, struct NavMeshRoute *route,
                              struct ContactPosition *position)
{
    struct NavMeshGraph *mesh = GetMesh(resource, route->mesh);
    struct NavMeshRegion *regions = (void *)((u8 *)mesh + mesh->regionOffset);
    struct NavMeshNode *nodes = (void *)((u8 *)mesh + mesh->nodeOffset);
    u16 *dist = (void *)((u8 *)mesh + mesh->distanceOffset);
    struct NavMeshNode *node = &nodes[route->waypointNode];
    s32 dx = position->x - node->x;
    s32 dz = position->z - node->z;
    s32 best;
    s32 bestNode;
    s32 i, j;

    if (dx * dx + dz * dz <= 0xE10) {
        if (route->waypointNode == route->targetNode) {
            route->waypoint = route->destination;
            route->status = 6;
        } else {
            best = 0xFFFF;
            bestNode = 0xFF;
            for (i = 0; i < 6 && node->regions[i] != 0xFF; i++) {
                struct NavMeshRegion *region = &regions[node->regions[i]];
                for (j = 0; j < 12 && region->nodes[j] != 0xFF; j++) {
                    if (region->nodes[j] != bestNode) {
                        u16 d = PairTable_Lookup(dist, mesh->nodeCount, route->targetNode,
                                                 region->nodes[j]);
                        if (d < best) {
                            best = d;
                            bestNode = region->nodes[j];
                        }
                    }
                }
            }
            if (best > 0xFFFE) {
                route->status = 0;
            } else {
                route->waypointNode = bestNode;
                route->waypoint.x = nodes[bestNode].x;
                route->waypoint.y = 0;
                route->waypoint.z = nodes[bestNode].z;
                route->status |= 2;
            }
        }
    }
}

void NavMesh_UpdateProbe(struct NavSteeringProbe *probe, struct NavSteeringPosition *position)
{
    void *navigation = gTerrainMap->navigation;
    NavMesh_UpdateContainingRegion(navigation, probe, position);
    if (probe->flags & 1)
        NavMesh_StepTowardTarget(navigation, probe, position);
}

extern const s16 gUnk_086149C4[];

s32 Terrain_AreCellsConnected(s16 *, s16 *, s32);

static inline s32 Mul12(s32 a, s32 b)
{
    s32 t = a * b;
    if (t >= 0)
        return t >> 12;
    return -(-t >> 12);
}

s32 Actor_MoveAlongAngle(struct NavSteeringPosition *pos, u32 angle, s32 dist)
{
    struct NavSteeringPosition d;
    struct NavSteeringPosition *p = &d;
    struct NavSteeringPosition *q;
    p->x = Mul12(dist, gUnk_086149C4[(angle + 64) & 255]);
    p->y = 0;
    p->z = Mul12(dist, gUnk_086149C4[angle & 255]);
    q = &d;
    d.x = d.x + pos->x;
    q->y = pos->y + q->y;
    q->z = q->z + pos->z;
    return Terrain_AreCellsConnected((s16 *)pos, (s16 *)&d, 4);
}

// Steers a nav probe: when the probe lies to the side of `angle` (relative to `target`),

// or `target` cannot move along `angle`, snaps to a 4-way direction and sets flag 2.

/* Binary angles: 256 to the turn. Cardinal steering snaps to quarter turns. */
#define NAV_FULL_TURN     0x100
#define NAV_ANGLE_MASK    (NAV_FULL_TURN - 1)
#define NAV_QUARTER_TURN  (NAV_FULL_TURN / 4)
#define NAV_EIGHTH_TURN   (NAV_FULL_TURN / 8)
#define NAV_CARDINAL_MASK 0xC0
/* A target at least this far off the heading is turned toward at once. */
#define NAV_AHEAD_ANGLE 0x30

s32 NavMesh_SteerCardinal(struct NavSteeringProbe *probe, struct NavSteeringPosition *target,
                          s32 angle, s32 dist)
{
    struct NavSteeringPosition d;
    s32 a, diff;

    NavMesh_UpdateProbe(probe, target);
    probe->flags &= ~2;
    NavSteering_Subtract(&d, &probe->pos, target);
    a = Math_Atan2(d.x, d.z);
    diff = (a - angle) & NAV_ANGLE_MASK;
    if ((u32)(diff - NAV_AHEAD_ANGLE) <= NAV_FULL_TURN - 2 * NAV_AHEAD_ANGLE) {
        a = (a + NAV_EIGHTH_TURN) & NAV_CARDINAL_MASK;
        probe->flags |= 2;
        return a;
    }
    if (Actor_MoveAlongAngle(target, angle, dist) == 0) {
        if (diff < NAV_QUARTER_TURN)
            a = (a + NAV_QUARTER_TURN) & NAV_CARDINAL_MASK;
        else
            a &= NAV_CARDINAL_MASK;
        probe->flags |= 2;
        return a;
    }
    return angle;
}

// 8-direction variant of NavMesh_SteerCardinal: steers a nav probe; when the probe lies to the side of `angle`

// (relative to `target`), or `target` cannot move along `angle`, snaps to an 8-way direction and sets flag 2.

#define NAV_SIXTEENTH_TURN     (NAV_FULL_TURN / 16)
#define NAV_OCTANT_MASK        0xE0
#define NAV_OCTANT_AHEAD_ANGLE 0x18

s32 NavMesh_SteerOctant(struct NavSteeringProbe *probe, struct NavSteeringPosition *target,
                        s32 angle, s32 dist)
{
    struct NavSteeringPosition d;
    s32 a, diff;

    NavMesh_UpdateProbe(probe, target);
    probe->flags &= ~2;
    NavSteering_Subtract(&d, &probe->pos, target);
    a = Math_Atan2(d.x, d.z);
    diff = (a - angle) & NAV_ANGLE_MASK;
    if ((u32)(diff - NAV_OCTANT_AHEAD_ANGLE) <= NAV_FULL_TURN - 2 * NAV_OCTANT_AHEAD_ANGLE) {
        a = (a + NAV_SIXTEENTH_TURN) & NAV_OCTANT_MASK;
        probe->flags |= 2;
        return a;
    }
    if (Actor_MoveAlongAngle(target, angle, dist) == 0) {
        if (diff < NAV_EIGHTH_TURN)
            a = (a + NAV_EIGHTH_TURN) & NAV_OCTANT_MASK;
        else
            a &= NAV_OCTANT_MASK;
        probe->flags |= 2;
        return a;
    }
    return angle;
}

u32 Navigation_FindContainingRegion(const struct ContactPosition *position)
{
    struct NavMeshResource *resource = gTerrainMap->navigation;
    s32 meshIndex, i;
    for (meshIndex = 0; meshIndex < resource->count; meshIndex++) {
        struct NavMeshGraph *mesh = GetMesh(resource, meshIndex);
        struct NavMeshRegion *regions = (void *)((u8 *)mesh + mesh->regionOffset);
        for (i = 0; i < mesh->count; i++) {
            if (NavMesh_IsPointInsideRegion(regions, position, i))
                return i;
        }
    }
    return 255;
}

// Declared non-void without a return statement: r0 is left unset.

u32 ProximityVolume_TranslateBounds(struct NavMeshRoute *route,
                                    const struct ContactPosition *position)
{
    struct NavMeshResource *resource = gTerrainMap->navigation;
    s32 i, j;

    route->mesh = 0xff;
    route->region = 0xff;
    for (i = 0; i < resource->count; i++) {
        struct NavMeshGraph *mesh = GetMesh(resource, i);
        struct NavMeshRegion *regions = (void *)((u8 *)mesh + mesh->regionOffset);
        for (j = 0; j < mesh->count; j++) {
            if (NavMesh_IsPointInsideRegion(regions, position, j)) {
                route->mesh = i;
                route->region = j;
            }
        }
    }
    route->status = 0;
    route->destination = *position;
    route->waypoint = *position;
    route->origin = *position;
}
