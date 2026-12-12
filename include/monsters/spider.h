#ifndef GUARD_SPIDER_H
#define GUARD_SPIDER_H

#include "monsters/chase_actor.h"

enum SpiderFlags {
    SPIDER_HIDDEN = 1,
    SPIDER_PURSUING_PLAYER = 2,
    SPIDER_TETHER_PENDING = 4,
    SPIDER_SLOWED = 8,
    SPIDER_SLOWDOWN_ENABLED = 16,
};

/* Spider's class fields past the chase actor (Spider_Create allocates 0x65C bytes; provisional). */
struct Spider {
    struct ChaseActor chase;
    struct SceneActorChaseTarget *windupTarget;
    s16 wanderTimer, recoveryDelay;
    u16 flags;
    u16 tetherTimer;
    struct ChaseRouteProbe routeProbe;
    struct ContactPosition destination;
};

#endif // GUARD_SPIDER_H
