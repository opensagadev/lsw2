// from saga-pc src/legoapi/timing.cpp
#include "nu2api/numath/nufloat.h"

typedef struct TIMER_s {
    float time_elapsed;
    float last_time_elapsed;
    float time_elapsed_mod_seconds;
    unsigned int update_count;
} TIMER;

void ResetTimer(TIMER *timer, float reset_time) {
    timer->last_time_elapsed = reset_time;
    timer->time_elapsed = reset_time;
    timer->time_elapsed_mod_seconds = NuFmod(reset_time, 1.0f);
    timer->update_count = 0;
}
