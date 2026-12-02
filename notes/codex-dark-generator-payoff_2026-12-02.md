# Dark Loans collection and Dark Generator RTC replay

Tags: #port #coverage #darkgenerator #rtc #verification

The [collection movie](../tools/portcov/recipes/dark-loan-2391-overdue-balance.json)
continues checkpoint 0017 at noon on its saved bank date, August 6,
2007. Using the stored date preserves the balance of 1,221 at startup.

1. Select the bank from San Miguel and approach the left counter in scene
   2146 from the east. Borrow 141 energy at rate nine in scene 2148,
   incurring a debt of 1,269.
2. Leave, select the weapon shop and buy five swords for 200 each. The
   bank balance goes from 1,221 to 221.
3. Visit Ennio and choose to fix the clock. Move the cursor from year to
   day and advance four days. Both engines set August 10 and call the
   cartridge date writer at poll 4578. After interest and collection of
   both balances, poll 4595 shows an overdue balance of 350 and loan
   status 64. The movie closes at 4596.

The [observer](../tools/portcov/conformance/dark-loan.mjs) compares the
controller polls, scene, loan state, both collected balances and clock
calls. Omitting the final Up press selects August 9 and fails the
expected debt and status. Both engines then have a debt of 412
and loan status 8.

Run `node tools/portcov/conformance/verify.mjs '^dark-loan-2391-'`.

## RTC control and work assignment

The [longer diagnostic](../tools/portcov/conformance/controls/dark-generator-rtc/movie.json)
leaves town through the world map, selects the first eradication trial
and crosses scene 2823 through door CD23. Port scene 2814 dispatches
procedure 1003 through the overdue-debt check. Left taps every fourth
poll bring up the ×2, ×5 and ×10 markers at polls 8284, 8404 and 8704.
The port clears the remaining debt at 8746 and runs the payoff callback
at 8835. This movie is kept outside the ordinary recipe directory.

The first observed clock difference is poll 4655. At that poll the
port's RTC resynchronization supplies August 10 and the ROM harness
supplies August 6. By the door into scene 2814 at poll 6691, the ROM
runs the debt check with loan status 2 and skips the work assignment.
The local mGBA `src/gba/cart/gpio.c` discards `RTC_DATETIME` and
`RTC_TIME` write bytes in `_rtcProcessByte`. The port applies date
writes to its emulated RTC offset. A native ROM replay of the payoff
needs a cartridge model that preserves the date written by the game.

```sh
node tools/portcov/conformance/controls/dark-generator-rtc/observer.mjs \
    tools/portcov/conformance/controls/dark-generator-rtc/movie.json \
    build/portcov/conformance/dark-generator-rtc
```

With the current harness the diagnostic fails at the date comparison,
reporting `[4655,2007,8,10,12]` for the port and `[4655,2007,8,6,12]` for
mGBA. The remaining checks record the port's expected gauge visibility,
multiplier digits and payoff for a replay with RTC writes supported.
