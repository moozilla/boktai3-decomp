# The active motion target list

Tags: #player #matching #compiler #concessions 02000598 0815F6A8 0815F6F0 0815F738 0815F770 0815F77C TargetRegistry_RegisterActor TargetRegistry_RegisterSceneActor SceneLink_RemoveNode gSceneLinkList gMotionTargetRegistry

## What owns the list

The word at `02000598`, formerly `gSceneLinkList`, holds the active task.
[Create](../src/player/target_registry/TargetRegistry_Create.c) reuses it
or asks the scheduler for a task in list 2. [Init](../src/player/target_registry/TargetRegistry_Init.c)
clears its head and the word at +0x1C before publishing it.
[Destroy](../src/player/target_registry/TargetRegistry_Destroy.c) clears
the global. The singleton registry lives across these task changes.

The active task can have no targets. This matters to
[Player_SelectNearestMotionTarget](../src/player/attack/Player_SelectNearestMotionTarget.c).
With no task it returns immediately. With an empty list it still
computes the player's movement duration from the input distance and cue
speed. Both return a null target. Four search routines now use the same
`TargetRegistry_GetHead` query, which reports an inactive registry
separately from an empty head.

The [header](../include/player/target_registry/target_registry.h) uses
one link type at two positions. The head at task +0x18 and the successor
at target +0xC each hold one target pointer. Inserting a target copies
the head into its successor link and makes that target the new head.
[Removal](../src/player/target_registry/SceneLink_RemoveNode.c) reverses
that operation, copying the outgoing link into the head or the previous
target's successor. The original removal assumes a nonempty list once
the task exists. It dereferences the first node before checking any
successor.

Both registrations refresh the object and callback before checking
membership. A duplicate returns success with the same list position
and kind. Only a new node changes its collider bit. The two public entry
points keep their distinct object types and flag operations.

## Why two ordinary stores recover the reload

The key sequence starts at `0815F6D4` for actors and `0815F71C` for
colliders. The CPU loads the task through the address in r5, reads the
head, stores it as the new target's successor, **loads the task through
r5 again**, then replaces the head. A cached task pointer omits the
second load. Old matches declared the global volatile in just these two
units. The [earlier audit](round14-volatile-view-audit.md) found no
interrupt writer.

There are two separate reasons agbcc can reuse the first load. It can
recognize the two addresses as belonging to different objects. It can
also recognize accesses of different types that cannot overlap under
its alias rules. If either test succeeds, the load is redundant. The
following controls isolate the tests in the new code.

| Source at insertion | Compiler decision |
| --- | --- |
| Pass the address of the active task's head directly | Reuses the task address already computed for that link |
| Spell both references as `gMotionTargetRegistry.active` inside the caller | A `REG_EQUAL` note identifies the global. The target still has its incoming r0 base. `base_alias_check` separates them. |
| Keep the registry parameter but assign `entry->link.next = registry->active->head.next` | The member assignment stores a target pointer. Its alias set differs from the active task pointer's set. |
| Pass the registry to `TargetRegistry_Prepend` and copy its head link as a record | The argument's address lacks the direct global's `REG_EQUAL` note. The record store has alias set zero. No rule proves the cached task pointer can survive the store. |

The old scalar global had another obstacle. Even with the target base
unknown, `fixed_scalar_and_varying_struct_p` could distinguish a scalar
at a fixed address from a member of an arbitrary target. Both current
operations access members, and the public functions can keep a normal
early return when the registry is inactive.

At revision `6b77cb134e` the following prints the cache decision for the
actor registration. Look for the store to target +12 in `stderr.txt`
under `build/scope/TargetRegistry_RegisterActor/`. The compiler says
`CONFLICT` because neither test proved the two memory accesses separate.
This is an optimizer decision, not evidence that the registry and a
target actually overlap.

```sh
build/venv/bin/python tools/scope/scope.py \
    src/player/target_registry/TargetRegistry_RegisterActor.c \
    TargetRegistry_RegisterActor AGBCC_ALIAS_TRACE=gMotionTargetRegistry
```

Using the original compiler independently, both registrations match
all 72 bytes. Direct compound assignment to the flag field still loads
the flags before forming the mask in both cases. The existing
`WordFlags_And` and `WordFlags_Set` operations preserve the order in the
ROM and account for one constant-argument warning each.

## Checks

The 32-bit offsets and sizes agree for Thumb, wasm32 and i386. A native
sanitizer test exercised 128 combinations of insertion kinds, duplicate
positions and refresh kinds. It also checked an inactive registry, an
empty task, missing targets, removal at the head and interior links,
and teardown. The single-word active task pointer and the node offsets
used by the runtime observers are unchanged.
