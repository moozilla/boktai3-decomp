#ifndef GUARD_GBA_OFFSETOF_H
#define GUARD_GBA_OFFSETOF_H

/* The freestanding agbcc build has no standard headers or __builtin_offsetof. */
#ifndef offsetof
#define offsetof(type, member) ((unsigned long)&((type *)0)->member)
#endif

#endif
