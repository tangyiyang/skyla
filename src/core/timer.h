#ifndef skyla_timer_h
#define skyla_timer_h

#include "skyla_common.h"

NS_SKYLA

typedef std::function<void(void*)> timer_callback_t;
typedef uint32_t    timer_id_t;

class timer {
public:
    void init(float interval, timer_callback_t callback, void* userdata);
    void start();
    void stop();

public:
    timer_id_t       _id;
    float            _remain;
    float            _interval;
    timer_callback_t _callback;
    void*            _user_data;
};

struct timer_compare {
    bool operator() (timer* const a, timer* const b)
    {
        return a->_remain > b->_remain;
    }
};

class timer_mgr {
public:
    void init();
    void shutdown();
    void update(float dt);

    inline int next_timer_counter()
    {
        return _timer_id_counter++;
    }
public:
    void add(timer* t);

private:
    uint32_t    _timer_id_counter;
    std::priority_queue<timer*, std::vector<timer*>, timer_compare> _timers;
    float       _time_elapsed;
};

class time_ms_counter {
public:
    time_ms_counter();
    void reset();
    uint64_t elapsed_ms();
private:
    std::chrono::high_resolution_clock::time_point _start_time;
};

NS_SKYLA_END

#endif
