// Checks the behaviour of the UpDown model (wfc/mscomctl2/updown.hpp): the
// steps of the arrows, Wrap, a range that counts down, and the rules for Min,
// Max and Value. The expectations are the answers of Visual Basic 6
// (control-probe-8 of the WFC repository).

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
    expect(outcome.valid && outcome.changed && model.value() == 1,
           "an up click steps by Increment");
    model.set_increment(4);
    outcome = model.click(true);
    expect(model.value() == 8, "Increment 4 from 1, no multiple of it");
    model.set_increment(0);
    outcome = model.click(false);
    expect(model.value() == 8 && !outcome.changed, "Increment 0 does nothing");

    // Increment 5 from -12 to 2, up and down.
    const long ups[] = {-4, -2, -5, -3, -1, 1, 3, 0, 2, 4, 6, 8, 5, 10, 10};
    const long downs[] = {-19, -17, -15, -18, -16, -14, -12, -10,
                          -13, -11, -9,  -7,  -5,  -5,  -5};
    for (long from = -12; from <= 2; ++from) {
        model = UpDownModel{-50, 50, from, 5, false};
        static_cast<void>(model.click(true));
        expect(model.value() == ups[from + 12], "up by 5");
        model = UpDownModel{-50, 50, from, 5, false};
        static_cast<void>(model.click(false));
        expect(model.value() == downs[from + 12], "down by 5");
    }
    model = UpDownModel{0, 0, 0, 1, false};
    expect(!model.click(true).changed, "an empty range raises no Change");

    model = UpDownModel{0, 10, 9, 3, false};
    outcome = model.click(true);
    expect(outcome.changed && model.value() == 10, "a step stops at Max");
    outcome = model.click(true);
    expect(outcome.changed && model.value() == 10,
           "the up arrow raises Change at Max");
    model = UpDownModel{0, 10, 1, 3, false};
    outcome = model.click(false);
    outcome = model.click(false);
    expect(outcome.changed && model.value() == 0,
           "the down arrow stops at Min");

    model = UpDownModel{0, 10, 8, 4, true};
    outcome = model.click(true);
    expect(model.value() == 10, "Wrap stops at Max on the way");
    outcome = model.click(true);
    expect(outcome.changed && model.value() == 0, "Wrap goes round to Min");
    outcome = model.click(false);
    expect(outcome.changed && model.value() == 10, "Wrap goes round to Max");

    model = UpDownModel{10, 0, 5, 1, false};
    outcome = model.click(true);
    expect(model.value() == 4, "the up arrow goes to a Max below Min");
    outcome = model.click(false);
    expect(model.value() == 5, "the down arrow goes to a Min above Max");
    expect(model.set_value(10).valid && model.set_value(0).valid &&
               !model.set_value(11).valid && !model.set_value(-1).valid,
           "the range of a Max below Min");

    model = UpDownModel{LONG_MIN, LONG_MAX, LONG_MAX - 1, LONG_MAX, true};
    outcome = model.click(true);
    expect(model.value() == LONG_MAX, "a step above Long Max stops at Max");
    outcome = model.click(true);
    expect(model.value() == LONG_MIN, "and goes round to Long Min");
    outcome = model.click(false);
    expect(model.value() == LONG_MAX, "and back");
    outcome = model.click(false);
    expect(model.value() == 0, "a large step inside the range is preserved");

    model = UpDownModel{0, 10, 3, 1, false};
    model.take(7);
    expect(model.value() == 7, "the number of the buddy");
    model.take(99);
    expect(model.value() == 10, "the number of the buddy above Max");
    model.take(-5);
    expect(model.value() == 0, "the number of the buddy below Min");

    model = UpDownModel{};
    expect(!model.set_value(11).valid && model.value() == 0,
           "Value above Max is invalid");
    expect(!model.set_value(-1).valid, "Value below Min is invalid");
    expect(model.set_value(5).changed && model.value() == 5, "Value 5");
    expect(model.set_value(5).changed, "the same Value raises Change again");
    outcome = model.set_min(10);
    expect(outcome.valid && outcome.changed && model.value() == 10,
           "Min above Value moves it");
    outcome = model.set_max(0);
    expect(outcome.valid && !outcome.changed && model.value() == 10,
           "Max below Min is accepted");
    outcome = model.set_min(3);
    expect(outcome.valid && outcome.changed && model.value() == 3,
           "a narrower range brings Value inside");

    if (failures == 0) {
        std::printf("updown: the model behaves\n");
    }
    return failures == 0 ? 0 : 1;
}
