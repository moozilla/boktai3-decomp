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
