# UI and scene minor review pass

Tags: #scene #menu #actors #matching #process

The worker checked all 503 `minor` rows in `src/ui` and `src/scene`. It accepted
29 of 304 UI rows and 15 of 199 scene rows. Each accepted function has its own
commit. The [row log](naturalize/codex-minor.tsv) records the original names and
the reason each candidate changed or stayed. The final combined check matched
all 59 edited C units. Every changed header's dependents matched, including
all 300 units that depend on the modifier menu layout. The concession audit
found zero errors and no new warnings across the edited C and header files.
The independent re-review is pending.

Shared layouts removed byte offsets and casts in the shop, storage, palette,
and nearby actor code. `ScriptObjectPool_CreateFromScript` (0811B848) now writes
the same script coordinates through `ContactPosition` fields. Both navigation
flag checks use the existing typed cell lookup, including its override path.
The address 030025C0 now has a named, sized session-save object. The three
stimulus names at 0822B5FC, 0822B640, and 0822B7E4 identify exclusion-box
testing, slot aging, and matching-slot selection.

The facing rewrite at 0812E058 reads the actor's current X halfword and
subtracts it from the narrowed target X before doing the same for Z. Keeping
that order matched the ROM without the subtraction helper. The new name,
`SceneActor_FacePositionXZ`, describes the write to the facing byte.

At 0816C9F8, `MapMenu_DrawLocationIcons` now initializes the first iterator
once and computes the stamp tile in the loop's scope. Initializing the
iterator before the bounds arithmetic preserved the ROM's instruction order.

At 08041458, `ModifierMenu_DestroyTextWindows` walks a declared eight-element
window ID array. A pointer to the array's first element preserves the original
loop setup. The creators and label routines use named indices for the two
individual windows and the start of the list windows. At 0807CDC4,
`SceneActorAttachment_FindReachableNeighbor` reads both flag tests through
the same typed terrain lookup used by navigation.

Applying flag masks or consolidating loops often changed immediate load order,
branch targets, or register lifetimes with the stock compiler. Searches for a
more direct terrain-grid layout also found callers that still do byte-offset
arithmetic on the shared field. Five emitter rows quoted calls that already
have matching prototypes in their own unit.

`MessageWindow_SetBounds` calls the text setter through its actual prototype.
Its successful path falls through the non-void function, matching the ROM's
return sequence. The check measures ROM bytes. Two UI rows,
`SceneInputPanel_ShowAttributeComparison` and `sub_0805F904`, were checked
after their places in the running queue. Their records are in ROM order.

The sandbox rejects resident Scope socket binding. Moving cache warmup after
socket acquisition reduced the median rejected startup from 260 ms to 161 ms
over three runs per version. Two focused tests cover a denied bind and cleanup
after a cache startup failure.
