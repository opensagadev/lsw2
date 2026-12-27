#ifndef NUTIME_H
#define NUTIME_H

typedef struct nutime_s {
    unsigned int low;
    int high;
} NUTIME;

typedef NUTIME NUTIME_T;

/* A performance counter stopwatch: the counter's frequency and its value at the start. */
typedef struct nupctimer_s {
    __int64 frequency;
    __int64 start;
} NUPCTIMER;

float NuTimeGetFrameTime(void);
void NuTimeGet(NUTIME *t);
void NuTimeSub(NUTIME *t, NUTIME *a, NUTIME *b);
float NuTimeSeconds(NUTIME *t);

void NuTimeInitPS(void);
unsigned int NuTimeGetTime(void);
void NuTimeGetTicksPS(unsigned int *low, unsigned int *high);
void NuTimeGetTicksPerSecondPS(unsigned int *low, unsigned int *high);

void FUN_00590440(NUPCTIMER *timer);
float FUN_00590460(NUPCTIMER *timer);

#endif
