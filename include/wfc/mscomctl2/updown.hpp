// The behaviour of the UpDown control, apart from any window: the range, the
// steps of the arrows and the rules for the properties. Header only, with no
// dependency on the WFC evaluator or on Windows; the evaluator, the COM objects
// of the library and the tests all use it. Internal to the WFC libraries.
//
// The rules are those of MSCOMCT2.OCX under Visual Basic 6 (control-probe-8 of
// the WFC repository).

#ifndef WFC_MSCOMCTL2_UPDOWN_HPP
#define WFC_MSCOMCTL2_UPDOWN_HPP

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace wfc::mscomctl2 {

class UpDownModel final {
public:
    // The result of an operation that can change Value.
    struct Outcome {
        // False when the property value is invalid (error 380); nothing
        // changed.
        bool valid = true;
        // Change is raised: a Value that is set or stepped raises it even when
        // it is the same, Min and Max only when they move Value.
        bool changed = false;
    };

    UpDownModel() = default;

    // A control that holds these properties already.
    UpDownModel(const long minimum, const long maximum, const long value,
                const long increment, const bool wrap)
        : min_(minimum),
          max_(maximum),
          value_(value),
          increment_(increment),
          wrap_(wrap) {}

    [[nodiscard]] long min() const { return min_; }
    [[nodiscard]] long max() const { return max_; }
    [[nodiscard]] long value() const { return value_; }
    [[nodiscard]] long increment() const { return increment_; }
    [[nodiscard]] bool wrap() const { return wrap_; }

    void set_wrap(const bool wrap) { wrap_ = wrap; }

    // With an Increment of 0 the arrows do nothing.
    void set_increment(const long increment) { increment_ = increment; }

    // Min and Max take any number: with Max below Min the up arrow counts
    // down. Value is brought inside the range.
    [[nodiscard]] Outcome set_min(const long minimum) {
        min_ = minimum;
        return clamp();
    }

    [[nodiscard]] Outcome set_max(const long maximum) {
        max_ = maximum;
        return clamp();
    }

    // Value outside the range is an invalid property value.
    [[nodiscard]] Outcome set_value(const long wanted) {
        if (wanted < low() || wanted > high()) {
            return {false, false};
        }
        value_ = wanted;
        return {true, true};
    }

    // The number the buddy holds: the nearest value of the range.
    void take(const long number) {
        value_ = std::min(std::max(number, low()), high());
    }

    // The user clicks an arrow: the up arrow steps by Increment towards Max,
    // the down arrow towards Min. From a Value that is no multiple of
    // Increment the step goes on by what the multiple lacks, as the control
    // does it. A step past the end stops there; from the end itself, Wrap goes
    // round to the other one.
    [[nodiscard]] Outcome click(const bool up) {
        if (increment_ <= 0 || min_ == max_) {
            return {true, false};
        }
        const long end = up ? max_ : min_;
        if (value_ == end) {
            if (wrap_) {
                value_ = up ? min_ : max_;
            }
            return {true, true};
        }
        const bool rising = end > value_;
        const std::int64_t rest = std::abs(std::int64_t{value_} % increment_);
        std::int64_t step = increment_;
        if (rest != 0) {
            step += rising ? increment_ - rest : rest;
        }
        const std::int64_t wanted = value_ + (rising ? step : -step);
        value_ =
            static_cast<long>(rising ? std::min<std::int64_t>(wanted, end)
                                     : std::max<std::int64_t>(wanted, end));
        return {true, true};
    }

private:
    [[nodiscard]] long low() const { return std::min(min_, max_); }
    [[nodiscard]] long high() const { return std::max(min_, max_); }

    [[nodiscard]] Outcome clamp() {
        const long before = value_;
        take(value_);
        return {true, value_ != before};
    }

    long min_ = 0;
    long max_ = 10;
    long value_ = 0;
    long increment_ = 1;
    bool wrap_ = false;
};

}  // namespace wfc::mscomctl2

#endif  // WFC_MSCOMCTL2_UPDOWN_HPP
