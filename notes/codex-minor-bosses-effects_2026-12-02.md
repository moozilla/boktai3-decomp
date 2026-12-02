# Boss and effect minor review pass

Tags: #matching #process #bosses #effects #particles #animation

The review covered 595 rows in ROM order, starting with the 338 boss rows and then the 257 effect rows. It produced 50 exact rewrites, including 19 in bosses and 31 in effects. The [row log](naturalize/codex-minor.tsv) records the candidate results and the reason each of the other 545 rows stayed as it was. The changed rows are ready for independent review.

The stock ROM check matched each changed translation unit and the affected callers of renamed functions. Every changed header passed its dependent-unit checks. Lint across the 41 primary units went from 127 warnings to 120, with zero errors throughout and no added warning sites.

## Changes

- The shadow registry at 08013E88 tests the stored mode byte directly. The scope log had a byte-identical candidate that the first pass marked left. The full unit and linter checks passed on follow-up.
- Count's variant playback now reads the typed action-state byte at 08023EC0 and in the related recovery routines. The Count recovery state labels reflect the observed handler behavior.
- The Ratatosk particle initializers at 081FB82C and 081FBEB8, the sprite pool initializer at 081FEDA0, and three later projectile and orbit initializers use the existing eight-byte fill for their vectors. Their private CpuSet wrappers accounted for most of the removed warnings.
- The rising linked effect at 0812AA0C reads its random sample through the typed table. The scatter effects at 08138B18 and 081395E0 share their graphics, sequence, palette, and lifetime names.
- The three queued scene requests at 08199790, 081998B0, and 081999CC fill a ContactPosition directly. The burst emitter at 0819AA64 now calls the two manager constructors with their actual pointer-returning signatures.
- The renamed enemy-attack initializer at 0820D258 sets up a particle slot. Both the initializer and its pool caller match. The icon names at 082359CC follow the health-burst recovery and attack paths.

## Close attempts

- In the impact burst offset at 08015CF0, typed table addressing matches the ROM instruction shape and changes two register operands around the byte load. The typed candidate was left out and its unused constant was removed.
- At 08113644, combining the world Y and effect height into one expression changes the load order or the registers assigned to the two operands. Reordering the operands and using a local height both left this difference.
- The raw signed scale bytes at 08054D38 belong to a shared sprite type. Splitting the assignment matched in isolation. Fully typing the fields would require a shared layout change or migration to a track-specific sprite type.
- Adding a null-task return at 081DB390 changes the ROM branch and store. The original allocation path remains in the row log.
