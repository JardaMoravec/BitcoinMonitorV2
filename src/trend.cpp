#include "trend.h"
#include <math.h>

ValueHistory::ValueHistory() : _count(0) {
    for (int i = 0; i < SIZE; i++) {
        _values[i] = NAN;
    }
}

void ValueHistory::push(float value) {
    for (int i = SIZE - 1; i > 0; i--) {
        _values[i] = _values[i - 1];
    }
    _values[0] = value;
    if (_count < SIZE) {
        _count++;
    }
}

Trend ValueHistory::getTrend(float current) const {
    if (_count < 2 || isnan(current)) {
        return TREND_NONE;
    }

    float oldest = _values[_count - 1];
    if (isnan(oldest)) {
        return TREND_NONE;
    }

    if (fabsf(current - oldest) < 0.0001f) {
        return TREND_FLAT;
    }
    if (current < oldest) {
        return TREND_DOWN;
    }
    return TREND_UP;
}
