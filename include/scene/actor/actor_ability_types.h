#ifndef GUARD_ACTOR_ABILITY_TYPES_H
#define GUARD_ACTOR_ABILITY_TYPES_H
#include "global.h"
struct ActorAbilityOwner;
/* Fourth-source configuration and runtime state. Configuration meanings vary by kind. */
struct ActorAbility {
    s32 (*callback)(struct ActorAbility *);
    s8 id;
    u8 kind;
    u16 interval, cost, parameter, duration;
    u8 unknownE[2];
    u8 enabled, request;
    u16 cooldown, remaining;
    u8 soundTimer, started;
    struct ActorAbilityOwner *owner;
};
struct ActorSecondaryAbility {
    s32 (*callback)(struct ActorSecondaryAbility *);
    u16 id;
    u16 factor;
    u16 config[2];
    s32 kind;
    u8 enabled;
    u8 unknown11[3];
    u32 argument;
};
struct ActorAbilitySourceInfo {
    u8 id, rate, factor;
    u8 unknown3[5];
    u32 argument;
};
#endif
