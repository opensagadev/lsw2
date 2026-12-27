#ifndef NUSOUND_H
#define NUSOUND_H

#include "nu2api/nucore/folded.h"
#include "nu2api/numath/numath.h"
#include "nu2api/nucore/nutypes.h"

typedef struct nusound_filename_info_s {
    char *Filename;
    int Pitch;
    int LoopInfo;
    int ID;
    int endoffset;
} NUSOUND_FILENAME_INFO;

typedef enum {
    NUSOUNDPLAYTOK_NULL = 0,
    NUSOUNDPLAYTOK_END = 1,
    NUSOUNDPLAYTOK_STEREOSTREAM = 2,
    NUSOUNDPLAYTOK_SAMPLE = 3,
    NUSOUNDPLAYTOK_SAMPLEL = 4,
    NUSOUNDPLAYTOK_SAMPLER = 5,
    NUSOUNDPLAYTOK_VOL = 6,
    NUSOUNDPLAYTOK_VOLL = 7,
    NUSOUNDPLAYTOK_VOLR = 8,
    NUSOUNDPLAYTOK_PITCH = 9,
    NUSOUNDPLAYTOK_STARTOFFSET = 10,
    NUSOUNDPLAYTOK_LOOPTYPE = 11,
    NUSOUNDPLAYTOK_PAUSED = 12,
    NUSOUNDPLAYTOK_CNT = 13
} NUSOUNDPLAYTOK;

typedef enum {
    NUSOUNDSTREAMSTATUS_IDLE = 0,
    NUSOUNDSTREAMSTATUS_PLAYING = 1,
    NUSOUNDSTREAMSTATUS_BUSY = 2,
    NUSOUNDSTREAMSTATUS_CNT = 3
} NUSOUNDSTREAMSTATUS;

/* The stereo streams' volume/fade state. */
extern float nusound_fade_start;
extern float nusound_fade_end;
/* The stereo stream ids (-1: none); the music code checks the last one. */
extern int NUSOUND_STREAM_3;

void NuSoundPlay3dLoopSfx(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, float BuzzTimer, int RumbleStrength, float RumbleSustain,
                          float RumbleRelease);
void NuSoundPlay3dPri(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, float BuzzTimer, int RumbleStrength, float RumbleSustain,
                      float RumbleRelease, int pri);
void NuSoundPlay3d(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, float BuzzTimer, int RumbleStrength, float RumbleSustain,
                   float RumbleRelease);
void NuSoundPlayPri(int SSample, int VolL, int VolR, int Pitch, float BuzzTimer, int RumbleStrength, float Sustain, float Release, int pri);

void NuSoundPlay(int SSample, int VolL, int VolR, int Pitch, float BuzzTimer, int RumbleStrength, float Sustain, float Release);
void NuSoundStopStereoStream(int stereostream);
void NuSoundStopSFX(void);
void NuSoundResumeStereoStream(int stereostream);
void NuSoundPauseStereoStream(int stereostream);
void NuSoundSetStereoStreamVolume(int stereostream, int vol);
NUSOUNDSTREAMSTATUS NuSoundGetStereoStreamStatus(int stereostream);
void NuSoundPlayStereoV(NUSOUNDPLAYTOK tok, ...);
void NuSoundKillAllAudio(void);
void NuSoundUpdate(void);
int NuSoundInitV(VARIPTR *buff, VARIPTR buffend, int StreamChannels, int tokid, ...);
void NuSoundSetSampleTable(NUSOUND_FILENAME_INFO *nfi, VARIPTR *buff, VARIPTR end);
void NuSoundSetRequestTable(short *tab, int shortcount);

void NuSoundFlushLoops();
void NuSoundCancelCheckStereo();

#endif
