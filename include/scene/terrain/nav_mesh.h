#ifndef GUARD_NAV_MESH_H
#define GUARD_NAV_MESH_H

#include "scene/collision/contact_position.h"

struct NavMeshResource {
    u16 count, unknown2;
    u32 offsets[1];
};
struct NavMeshGraph {
    u16 count, nodeCount;
    u32 unknown4;
    u32 regionOffset, nodeOffset, distanceOffset;
};
struct NavMeshRegion {
    u8 minCellX, minCellZ, endCellX, endCellZ; /* cell rectangle, end exclusive */
    u8 nodes[12];
};
struct NavMeshNode {
    u16 x, z, unknown4;
    u8 regions[6];
};

/* A route advances through nodes until the waypoint becomes the destination.
 * The changed bit signals a fresh waypoint or steering correction. */
enum NavMeshRouteFlag { NAV_ROUTE_VIA_NODE = 1, NAV_ROUTE_CHANGED = 2, NAV_ROUTE_DIRECT = 4 };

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

s32 Terrain_ApplyBlocked(struct NavMeshRoute *, const struct ContactPosition *,
                         struct ContactPosition *);
u32 NavMesh_ConsumeProbeEvent(u16 *);
s32 NavMesh_SteerCardinal(struct NavMeshRoute *, struct ContactPosition *, s32, s32);
u32 ProximityVolume_TranslateBounds(struct NavMeshRoute *, const struct ContactPosition *);

u32 NavMesh_IsPointInsideRegion(struct NavMeshRegion *, const struct ContactPosition *, u32);
u16 PairTable_Lookup(u16 *, u16, s32, s32);

#endif
