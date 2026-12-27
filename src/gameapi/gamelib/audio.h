#ifndef AUDIO_H
#define AUDIO_H

#include "nu2api/nucore/nufpar.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nusound3/nusound.h"
#include "nu2api/gamelib/gcutscn.h"

/* One sound as the audio script describes it. */
typedef struct {
    char *name;
    int index : 15;
    unsigned int loop : 1;
    unsigned int seq : 1;
    unsigned int global : 1;
    unsigned int disable : 1;
    unsigned int comment : 1;
    unsigned int dirty : 1;
    unsigned int revertable : 1;
    int pitch;
    char priority;
    unsigned char pad1;
    unsigned short pad2;
    short next;
    short volume;
    short group;
    unsigned short category;
    float pan;
    float pitch_rnd;
    float volume_rnd;
    float fallOff_near;
    float fallOff_far;
    float buzzTimer;
    int rumbleStrength;
    float rumbleSustain;
    float rumbleRelease;
    char *fname;
} SoundInfo;

typedef struct {
    short index;
    short num;
    short seq;
    short reserved1;
} GroupInfo;

enum {
    MUSIC_NONE = 0,
    MUSIC_INSTANT = 1,
    MUSIC_FADE = 2,
    MUSIC_QUICKFADE = 3,
    MUSIC_ACTIVE = 4,
    MUSIC_SWAPFADE = 5,
    MUSIC_SWAPQUICKFADE = 6,
    MUSIC_ACTIVEFADE = 7,
    MUSIC_ACTIVEFADEWAIT = 8,
    MUSIC_ACTIVEQUICKFADE = 9,
    MUSIC_ACTIVEQUICKFADEWAIT = 10,
    MUSIC_CUT = 11,
    MUSIC_CUTNONE = 12,
    MUSIC_CUTHOLDSOUND = 13
};

typedef struct {
    short CurMode;
    short CurPreSeek;
    short CurStream;
    short CurSfx;
    short CurPlayCnt;
    short OppSfx;
    short CurSeekChan;
    short CutSceneWaitCnt;
    unsigned char SeekNotDone;
    unsigned char UnpaseMusic;
    unsigned char CutSound[2];
    float PreSeekStartPoint;
    float CurVol;
    short AltActive;
    short AltSfx;
    instNUGCUTSCENE *CutInst;
} AUDIOMUSIC;

/* A table of sound names plus the bits saying which are in use. */
typedef struct {
    unsigned short bits[59];
    char **names;
} SoundTable;

typedef struct {
    unsigned short bits[59];
    short *id;
} SoundTableById;

typedef void SetSfxBit_Fn(int sfx);

extern int NOSOUND;
extern int NOMUSIC;
extern float MASTERVOLUME;
extern AUDIOMUSIC Music;
extern unsigned short SfxBits[59];
extern unsigned short GlobalSfxBits[59];
extern SoundInfo g_soundInfo[930];

unsigned int CRC_ProcessStringIgnoreCase(char *ptr);
void SetSfxBit_On(int sfx);
int SfxBit(int sfx);
void ResetSounds(void);
int GroupBuffer_GetSample(int group, int seqmode);
int GetSfxId(char *name);
int GetSfxIdN(char *name, unsigned int size);
char *GetSfxName(int id);
void SetSoundVolume(float vol);
float GetSoundVolume(void);
int IsSfxLooping(int id);
void PlaySfxByIdEx(int id, NUVEC *pos, float volume_override, float pitch_override);
void InitSoundInfo(int index);
void LoadSfx(char *filename, VARIPTR *ptr, VARIPTR endMem);
void InitSfx(VARIPTR *ptr, VARIPTR endMem, char *filename);
int GetLogicalSfxCount(void);
void RegisterMusic(NUSOUND_FILENAME_INFO *music);
void PlayAMusic(int stereostream, int sfx, int vol, int paused);
void SetPreSeekStartPoint(float offset);
void SetMusicVolume(float MusicVol);
void ResetPreSeek(void);
void MusicPreSeek(int Sfx);
void SoundStopMusic(void);
void SoundKillAll(void);
void ClearLinkedCutSceneMusic(instNUGCUTSCENE *inst);
void PlayCutMusic(int Sfx, int Mode, instNUGCUTSCENE *inst);
void RestoreGameMusic(void);
void PlayMusic(int Sfx, int Mode);
void SwapMusic(int Mode);
void SoundUpdate(float frametime);
int MusicState(void);
void SfxBitsSetAll(unsigned short *bits);
void SfxBitsStore(unsigned short *bits);
void SfxBitsRestore(unsigned short *bits);
void SfxBitMaskTable(unsigned short *bits, unsigned short *mask);
int GetCurrentMusicId(void);
int GetOppMusicId(void);
void SetCutVolume(float CutVol);
void MusicSeekOffset(int Sfx, float Offset);
int PlayingCutMusic(void);
void SetLinkedCutSceneMusic(instNUGCUTSCENE *inst, int Mode);
void PauseGameMusic(void);
void PauseGameCut(void);
void RestoreGameCut(void);
void SetSoundBitsById(int *id, SetSfxBit_Fn *SetFn);
void PlaySfxByIdAndSetVolumeAndPitch(int id, NUVEC *pos, float volume, float pitch);
int MusicSeeking(void);
void SetSoundBitsBySingleId(int id, SetSfxBit_Fn *SetFn);
void PlaySfxById(int id, NUVEC *pos);
void PlaySfxByIdAndSetVolume(int id, NUVEC *pos, float volume);
void PlaySfxByIdAndSetPitch(int id, NUVEC *pos, float pitch);
void PlaySfx(char *name, NUVEC *pos);

#endif
