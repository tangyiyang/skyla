
#include "skyla_fps_calculator.h"

NS_SKYLA

FPSCalculator::FPSCalculator(float smoothing /*= 0.1f*/) 
    : _frame_times_sum(0.0f)
    , _smoothed_fps(0.0f)
    , _alpha(smoothing)
{
}

void FPSCalculator::update(float dt)
{
    _frame_times.push_back(dt);
    _frame_times_sum += dt;
    
    if (_frame_times.size() > SAMPLE_COUNT) {
        _frame_times_sum -= _frame_times.front();
        _frame_times.pop_front();
    }
    
    float instant_fps = 0.0f;
    if (_frame_times.size() > 0 && _frame_times_sum > 0.0f) {
        instant_fps = _frame_times.size() / _frame_times_sum;
    }
    
    if (_smoothed_fps <= 0.0f) {
        _smoothed_fps = instant_fps;
    } else {
        _smoothed_fps = _smoothed_fps * (1.0f - _alpha) + instant_fps * _alpha;
    }
}

float FPSCalculator::get_fps() const
{
    return _smoothed_fps;
}

float FPSCalculator::get_instant_fps() const
{
    if (_frame_times.size() > 0 && _frame_times_sum > 0.0f) {
        return _frame_times.size() / _frame_times_sum;
    }
    return 0.0f;
}

void FPSCalculator::reset()
{
    _frame_times.clear();
    _frame_times_sum = 0.0f;
    _smoothed_fps = 0.0f;
}

NS_SKYLA_END