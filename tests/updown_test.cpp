// Checks the behaviour of the UpDown model (wfc/mscomctl2/updown.hpp): the
// steps of the arrows, Wrap, the position the window reports, and the rules
// for Min, Max and Value.

#include <wfc/mscomctl2/updown.hpp>

#include <climits>
#include <cstdio>

namespace {

int failures = 0;

void expect(const bool condition, const char* what) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

}  // namespace

int main() {
    using wfc::mscomctl2::UpDownModel;

    UpDownModel model;
    expect(model.min() == 0 && model.max() == 10 && model.value() == 0 &&
               model.increment() == 1 && !model.wrap(),
           "the defaults");

    auto outcome = model.click(true);
    expect(outcome.valid && outcome.changed && outcome.up && model.value() == 1,
           "an up click steps by Increment");
    model.set_increment(4);
    outcome = model.click(true);
    expect(model.value() == 5, "Increment 4");
    model.set_increment(0);
    outcome = model.click(false);
    expect(model.value() == 4 && !outcome.up, "Increment below 1 acts as 1");

    model = UpDownModel{0, 10, 10, 1, false};
    outcome = model.click(true);
    expect(!outcome.changed && outcome.up && model.value() == 10,
           "the up arrow stops at Max");
    model = UpDownModel{0, 10, 10, 1, true};
    outcome = model.click(true);
    expect(outcome.changed && model.value() == 0, "Wrap goes round to Min");
    outcome = model.click(false);
    expect(outcome.changed && !outcome.up && model.value() == 10,
           "Wrap goes round to Max");
    model = UpDownModel{0, 10, 0, 1, false};
    outcome = model.click(false);
    expect(!outcome.changed && model.value() == 0,
           "the down arrow stops at Min");

    model = UpDownModel{LONG_MIN, LONG_MAX, LONG_MAX, LONG_MAX, false};
    outcome = model.click(true);
    expect(!outcome.changed && model.value() == LONG_MAX,
           "a step above Long Max stops at Max");
    model = UpDownModel{LONG_MIN, LONG_MAX, LONG_MIN, LONG_MAX, false};
    outcome = model.click(false);
    expect(!outcome.changed && model.value() == LONG_MIN,
           "a step below Long Min stops at Min");
    model = UpDownModel{LONG_MIN, LONG_MAX, LONG_MAX - 1, LONG_MAX, true};
    outcome = model.click(true);
    expect(outcome.changed && model.value() == LONG_MIN,
           "a step above Long Max wraps to Min");
    outcome = model.click(false);
    expect(outcome.changed && model.value() == LONG_MAX,
           "a step below Long Min wraps to Max");
    outcome = model.click(false);
    expect(outcome.changed && model.value() == 0,
           "a large step inside the range is preserved");

    model = UpDownModel{0, 10, 3, 1, false};
    outcome = model.position(7);
    expect(outcome.changed && outcome.up && model.value() == 7,
           "a position above Value is the up arrow");
    outcome = model.position(2);
    expect(outcome.changed && !outcome.up && model.value() == 2,
           "a position below Value is the down arrow");
    outcome = model.position(99);
    expect(model.value() == 10, "a position is kept inside the range");

    model = UpDownModel{};
    expect(!model.set_value(11).valid && model.value() == 0,
           "Value above Max is invalid");
    expect(!model.set_value(-1).valid, "Value below Min is invalid");
    expect(model.set_value(5).changed && model.value() == 5, "Value 5");
    expect(!model.set_value(5).changed, "the same Value is no change");
    // VB6 takes a Max below Min (measured, control-probe-2).
    expect(model.set_max(-1).valid && model.max() == -1,
           "Max below Min is accepted");
    outcome = model.set_max(3);
    expect(outcome.valid && model.max() == 3, "Max 3");
    expect(model.set_value(3).valid, "Value 3");
    outcome = model.set_max(2);
    expect(outcome.valid && outcome.changed && model.value() == 2,
           "a narrower range brings Value inside");
    outcome = model.set_min(2);
    expect(outcome.valid && !outcome.changed && model.min() == 2,
           "Min up to Value leaves it");
    expect(model.set_min(4).valid, "Min above Max is accepted");

    if (failures == 0) {
        std::printf("updown: the model behaves\n");
    }
    return failures == 0 ? 0 : 1;
}
