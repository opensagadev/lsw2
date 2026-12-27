// from saga-pc src/legoapi/core/input/timer.h
#pragma once

typedef struct TIMER_s {
    float time_elapsed;
    float last_time_elapsed;
    float time_elapsed_mod_seconds;
    unsigned int update_count;
} TIMER;

/* Things that happen only every second, third or fourth frame. */
typedef struct FRAMECOUNTERS {
    signed char warmup_frame;
    signed char every_frame;
    signed char alternate_frame;
    signed char third_frame;
    signed char fourth_frame;
} FRAMECOUNTERS;

#ifdef __cplusplus
extern "C" {
#endif
    extern float FRAMETIME;
    extern FRAMECOUNTERS MainFrameCounters;
    extern TIMER AreaTimer;
    extern TIMER GamePlayTimer;
    extern TIMER GameTimer;
    extern TIMER GlobalTimer;
    extern TIMER BonusTimer;
    extern TIMER SuperStoryTimer; /* how long the player takes for an episode */
    extern TIMER PauseTimer;
    extern TIMER g_unk036f6070;
    extern TIMER g_unk036f6100;
    extern TIMER g_unk0370b0b0;
    extern TIMER LevelTimer;

    void ResetTimer(TIMER *timer, float reset_time);
    void UpdateTimer(TIMER *timer);
    void GameTiming(void);
#ifdef __cplusplus
}
#endif
