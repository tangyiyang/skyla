
#pragma once

#include "skyla_common.h"

NS_SKYLA


class FPSCalculator {
public:
    FPSCalculator(float smoothing = 0.1f);

    void update(float dt);

    float get_fps() const;

    float get_instant_fps() const;

    void reset();

private:
    static const int SAMPLE_COUNT = 60;
    std::deque<float> _frame_times;
    float _frame_times_sum;
    float _smoothed_fps;
    float _alpha;

};

NS_SKYLA_END
