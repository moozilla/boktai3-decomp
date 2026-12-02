# Strict source port coverage

Tags: #port #coverage #tooling #scripts #actors

The build emits a SHA-256-bound map from coverage ID to source unit,
definition, debugger address, ROM mode, and provenance. This caught two
definitions using debugger address 08248930. The original EEPROM body and
the port shim now have independent coverage IDs. Only original bodies
contribute to the two headline counts.

Each recipe has one strict interval from boot to its closing input poll.
The ROM harness compares the projection online and stops at the first
difference or closing observation. The verified union intersects original
entry addresses and execution modes before that observation. The report picks
the shortest passing witness by poll count for each contribution. Identical
movie inputs and batteries share one replay.

The versioned projection covers scene, story, saved life, player-slot-0 life
and position, controller bits and the live room actor registry. Linked room
actors are serialized oldest surviving spawn first, with category, ID,
position and HP. Task-only actors outside that registry do not have a
projected row in this version.

The movie recipe format preserves the existing input, save and solar fields.
The optional declarative command invokes an original GCL procedure at the
next scheduler entry after the named poll. Both executors must apply the
command and complete the sampled interval. Testbench host game calls and
port-only state changes provide original-entry evidence.

## Verification

Short play and staged probes compared equal through poll 1,841. Bank 0044
produced samples containing three live actors. The harness rejected a
missing closing poll, a changed key mask at the first poll, and an HP change
at poll 1,399. Unit tests also exercise these failure modes, duplicate movie
and witness handling, and the shared debugger address. The staged smoke probe
fell from 5.83 to 3.57 seconds after moving the comparison into the traced ROM
pass. The updated hook compiles as an individual wasm unit.

The 320-recipe baseline reports remain the published measurement while the
strict corpus run is pending. The workspace denied both the requested
`nice` priority and the macOS background policy. The full rebuild and replay
require a permitted low-priority runner or explicit approval for a serial run.

[Recipe documentation](../tools/portcov/README.md)
