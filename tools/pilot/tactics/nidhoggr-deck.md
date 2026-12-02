# Nidhoggr deck cannons

Tags: #port #play #coverage #nidhoggr

In scene 4906, wait on the starting tile until the cannons are armed.
`CallbackSlot_StartWhenTimerReady` accepts a hit only in state 0 after
250 frames of cooldown. From the deck side of a cannon, face west and
strike once. Its shell travels west while the boss's attack lanes run
across the deck. Cross just before those attacks arrive, and give the
shell time to travel before judging the result.

The middle, north, and south sequence from bank 0045 destroyed four of
the boss's attacking parts without damage to Django. The north shell
was still in flight 22 frames after the swing, and its part fell while
Django moved south. Leaving the south rail immediately after the third
shot let a sweep catch Django for 46 life in a trial. After twelve more
neutral polls on the rail, cross north via z2910 to the middle cannon.
The last part opens its collider and returns toward the middle at four
world units per poll. Fire the armed middle cannon about sixty polls
before that pass. The fourth shell drops the final part and starts the
retreat at full player life.

During the retreat, a new attack drops onto the position Django held
when it was aimed. Moving about 200 units east after the opening
kept Django clear in a trial. Staying behind the middle cannon or
moving one tile diagonally cost 46 life.

In the second wave, the first north, middle and south shots pick off
the first four parts. One blast can catch two targets across adjacent
lanes. The descending attacks fix their ground target at the top
of their arc. Leave the first target east and the next target north.
Returning to the first spot before impact costs 46 life.

Fire north and then middle again on the second pass. The open lane
near z2380 is a safe place to reload while sweeps oscillate around the
main deck. Two separate reload cycles are needed for the last two parts
in the recorded route. When the last part's seeking shot blocks the
middle cannon, wait up north near z2300 before returning to fire.
The cannon's shell passes clear and disables the last part.

After the second wave, leave the homing projectile on the main deck
and wait near z3070. The bridge drops across row 11. Wait at about
x4124, z2944 until after its impact, then walk west along the center.
Its temporary cells take shape before Django reaches the gap.

During the 600-poll vulnerability window, reach the gallery's north
edge and face each weak point once. Ten separate Saber hits at each
point are faster than using the full combo. Reusing the current facing
also avoids spending a poll to turn between hits. Once both groups are
empty, step south to z2890 before crossing east. The nominal row
boundary at z2816 is too close to the edge to cross. Reach x3840 before
retraction begins or the scripted defeat catches Django on the gallery.
