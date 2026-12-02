# Ghoul turning and disc throw

Tags: #port #play #ghoul

In White Forest scene 3917, the direct route from the west entrance meets a
wall. Take the south ramp to the lower corridor and approach on level ground.
The held-back start was bank 0029, sword 10, at 220 life. From just over
200 world units the Ghoul was turning with no hit lock. One three-part sword
combo hit before the Ghoul's disc release. The enemy dropped from 175 HP to
109, 40 and −32, and entered defeat. Three individual swings at the same
opening also connected but left enough time for the disc to take 14 life.

`Ghoul_UpdateAimedDiscThrow` starts the directional throw animation when
prepared. At animation index 5 and elapsed 0 it captures the target for the
throw or selects a forward-cell fallback if the bearing has moved too far.
`Ghoul_UpdateDyingState` begins the defeat sequence. The initial sort of
turning in the verified run is shown as `SceneActorReaction_PlayAnimationBUntilComplete`
in the observation and changes to the aimed throw during the first hit.
The fixed combination in the segment replays one authored attempt. A
second route approached from the east and won without damage in an
independent ROM replay. Its baseline also had three hits and zero damage,
so that comparison does not justify promoting a local combat tactic.
