/* Run-time stub switch for mutation tests (port/build_game.py --stub,
 * tools/portcov/stubtest.py). Never linked into the ordinary build.
 *
 * In the stub build every hooked game function is a wrapper that asks
 * port_stub_enter whether it is armed before calling the original body. The
 * host arms one function (its GBA address, Thumb bit clear, as in the trace
 * manifest's `rom`) after instantiating the module:
 *   mode 0: off; 1: return at once with zero; 2: return the first argument
 *   when its type is the return type, else 1 (zero for pointers and floats);
 *   3: count the entries only and run the original (to find when a function runs).
 * port_stub_hits counts the stubbed entries, so a run can tell an armed
 * function that never ran from one whose absence changed nothing. */
#include <stdint.h>

static uint32_t stub_address;
static uint32_t stub_mode;
static uint32_t stub_hits;

void port_stub_arm(uint32_t address, uint32_t mode)
{
    stub_address = address & ~1u;
    stub_mode = mode;
    stub_hits = 0;
}

uint32_t port_stub_hits(void) { return stub_hits; }

uint32_t port_stub_enter(uint32_t address)
{
    if (!stub_mode || address != stub_address)
        return 0;
    stub_hits++;
    return stub_mode == 3 ? 0 : stub_mode;
}
