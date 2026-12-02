# Hresvelgr skylight

Tags: #port #hresvelgr #play #coverage

`Hresvelgr_GetEnvironmentalLevel` tests the boss's position against the
light rectangle at x3600–3824 and z3600–3824. At ten bars it takes 50 HP
off the boss when he enters, with a 60-frame timer before another hit.

After the first gust, keep Trinity where the pull left him and approach
the east rim at x4076, z3698. This leaves room for the boss's west-side
flight to carry him over the rectangle four times. Standing inside the
skylight gave the flight too little space to cross it.

The gust that follows pushes Django toward the south thorns. Let it
carry Django along the east side. Wait for the barrage to reach z2784
and then move west along the south rim to x3716, z4065. The returning
low flight takes the fifth daylight hit. Moving toward that point
during the ascent left Django on the line of a falling shot for 40
damage. The selected delay clears the barrage without damage to
Django or Trinity.

The ground slam that follows releases a projectile that turns and
accelerates as it ages. Moving only a few tiles before stopping
leaves it time to catch Django. After the fifth daylight hit, retreat
northwest past x3104, z3165 to x2872, z1841. Wait for the second slam
to aim north. Move south and then east via x3184, z3053 and
x3964, z3221. The new flight crosses the skylight while Django waits
at x4044, z3757. That daylight hit leaves Hresvelgr at 719 HP. Step
north before the following volley reaches the same lane.

Keep the north sidestep for another 39 polls while the trailing shot
passes the approach to Trinity. Grip from her east side and pull west
through the next wind. The south rim at x3570, z4057 keeps the next
low flights in skylight range. There are three hits at this position.
Leave it promptly after the third. A stationary trial there lost 20
life to the subsequent volley.

From the south rim, take the gap toward x3674, z3713. The northbound
flight can then cross daylight once more. Grip Trinity on the south
side and pull north during the third gust. Drop the tether when
`Hresvelgr_PlayTargetedTravel` begins and return to the east rim.
Two low passes bring Hresvelgr to 419 HP. Start a north move during
the volley windup, before the earlier straight shot reaches Django.

Pull north again for the fourth gust. The following charges run
south and east in alternation. `Hresvelgr_UpdateTurningCharge` moves
32 units per poll and tracks the other axis by up to ten. When it
approaches the near edge of the skylight, dash west across a southbound
charge or south across an eastbound one. A regular late sidestep loses
to the tracking. Shorten the west dash along the south rim and step
north before crossing east, where the thorns can catch the route.

After the fourth charge, return to the east rim around x4070, z3705.
Four low flights leave 19 HP. Move to the south rim at x3710, z4065
before the last barrage begins. The returning flight takes the final
daylight damage. Wait through the defeat sequence for story 83.
