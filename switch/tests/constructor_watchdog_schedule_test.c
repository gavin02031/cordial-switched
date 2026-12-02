#include "constructor_watchdog_schedule.h"

#include <assert.h>
#include <stdio.h>

int main(void)
{
    assert(morrow_watchdog_delay_ms(0) == 20);
    assert(morrow_watchdog_delay_ms(80) == 20);
    assert(morrow_watchdog_delay_ms(100) == 50);
    assert(morrow_watchdog_delay_ms(950) == 50);
    assert(morrow_watchdog_delay_ms(1000) == 1000);

    assert(morrow_watchdog_advance_elapsed(0, 20, true) == 20);
    assert(morrow_watchdog_sample_crossed(0, 20, true));
    assert(morrow_watchdog_advance_elapsed(200, 50, true) == 50);
    assert(morrow_watchdog_advance_elapsed(UINT_MAX - 5, 20, false) == UINT_MAX);

    unsigned elapsed = 0;
    unsigned found = 0;
    const unsigned expected[] = {20, 100, 300, 1000, 3000,
                                 10000, 30000, 60000};
    while (elapsed < 60000) {
        const unsigned previous = elapsed;
        elapsed = morrow_watchdog_advance_elapsed(
            elapsed, morrow_watchdog_delay_ms(elapsed), false);
        if (morrow_watchdog_sample_crossed(previous, elapsed, false)) {
            assert(found < sizeof(expected) / sizeof(expected[0]));
            assert(elapsed == expected[found++]);
        }
    }
    assert(found == sizeof(expected) / sizeof(expected[0]));
    // Reproduce the phase shift when another constructor starts during a
    // 50 ms poll. Exact equality would miss every subsequent deadline.
    elapsed = morrow_watchdog_advance_elapsed(200, 50, true);
    assert(morrow_watchdog_sample_crossed(200, elapsed, true));
    found = 1;
    while (elapsed < 60000) {
        const unsigned previous = elapsed;
        elapsed = morrow_watchdog_advance_elapsed(
            elapsed, morrow_watchdog_delay_ms(elapsed), false);
        if (morrow_watchdog_sample_crossed(previous, elapsed, false))
            ++found;
    }
    assert(found == sizeof(expected) / sizeof(expected[0]));
    elapsed = morrow_watchdog_advance_elapsed(4500, 1000, true);
    assert(elapsed == 1000);
    assert(morrow_watchdog_sample_crossed(4500, elapsed, true));
    assert(!morrow_watchdog_sample_crossed(1000, 2000, false));
    assert(morrow_watchdog_sample_crossed(2000, 3000, false));
    assert(morrow_watchdog_sample_crossed(100, 50, true));
    assert(!morrow_watchdog_sample_crossed(100, 150, false));
    assert(morrow_watchdog_sample_crossed(29000, 61000, false));
    assert(!morrow_watchdog_sample_crossed(UINT_MAX, UINT_MAX, false));
    puts("Short-interval constructor watchdog schedule: pass");
    return 0;
}
