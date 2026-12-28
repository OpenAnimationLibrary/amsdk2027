#pragma once
#include <stdexcept>
#include <unordered_set>

namespace am_reports {
template<class ControlPoint, class Visit>
void walkSpline(ControlPoint *first, Visit visit) {
    std::unordered_set<ControlPoint *> onSpline;
    for (ControlPoint *cp = first; cp; ) {
        if (!onSpline.insert(cp).second)
            throw std::runtime_error("Unexpected cycle in a control-point list; report stopped.");
        visit(cp);

        // IsLoop belongs to the closing CP. SDK references describe both
        // a wrap to the first CP and a null successor at that boundary.
        ControlPoint *next = cp->GetNext();
        if (cp->IsLoop()) {
            if (next && next != first)
                throw std::runtime_error("Invalid spline closure; report stopped.");
            break;
        }
        cp = next;
    }
}
}  // namespace am_reports
