// from saga-pc src/legoapi/core/input/timer.h
#pragma once

typedef struct TIMER_s {
    float time_elapsed;
    float last_time_elapsed;
    float time_elapsed_mod_seconds;
    unsigned int update_count;
} TIMER;

#ifdef __cplusplus
extern "C" {
#endif
    extern float FRAMETIME;
    extern TIMER AreaTimer;
    extern TIMER GamePlayTimer;
    extern TIMER GameTimer;
    extern TIMER GlobalTimer;
    extern TIMER LevelTimer;

    void ResetTimer(TIMER *timer, float reset_time);
    void UpdateTimer(TIMER *timer);
#ifdef __cplusplus
}
#endif
