#pragma once
#include <stdexcept>
#include <utility>

namespace sb {
// A confirmation dialog pumps messages. Keep the original binding alive and
// pass its pre-dialog values to Binding::commit for a fresh comparison.
template<class State, class Confirm>
bool prepareReset(State &state, Confirm confirm) {
    const auto binding = state.binding;
    const auto window = state.window;
    const bool entire = state.entire;
    auto baseline = binding->read(entire);
    if (baseline.samples.empty())
        throw std::runtime_error("No eligible control points to reset.");
    if (!confirm(entire)) return false;
    if (!window || window != state.window || state.closing ||
        binding != state.binding || entire != state.entire)
        throw std::runtime_error("The reset target changed. Review the selection and try again.");
    state.baseline = std::move(baseline);
    return true;
}

// The closing CP can link to the first CP or have a null successor.
// An unmarked wrap must not authorize a model edit.
inline bool endOfSpline(bool closing, const void *next, const void *first) {
    if (next && closing != (next == first))
        throw std::runtime_error("Invalid spline closure. No values were changed.");
    return !next || closing;
}
} // namespace sb
