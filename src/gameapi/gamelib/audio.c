// from matohero src/gameapi/gamelib/audio.c
#include "gameapi/gamelib/audio.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/gcutscn.h"
#include <string.h>

static int NumSfxInst;

NUSOUND_FILENAME_INFO *g_music;

int NOSOUND;

int NOMUSIC;

static float MusicVolume = 1.0f;

static unsigned int seed = 0x20558057;

AUDIOMUSIC Music = {0, -1, 0, -1, 0, -1, 0, 0, 0, 0, {0, 0}, 0.0f, 0.0f, 0, -1, NULL};

SoundInfo g_soundInfo[930];

static char sfx_name[1021][32];

SoundInfo g_revertSoundInfo[930];

short *g_soundMap;

short g_groupBuffer[512];

GroupInfo g_groups[128];

unsigned int g_crc_table[256];

static const unsigned int g_crc_key = 0x04c11db7;

/* Fills g_crc_table (CRC-32, MPEG-2 polynomial). */
void CRC_Init(void) {
    unsigned int i;
    int j;
    unsigned int reg;
    int topBit;

    for (i = 0; i < 256; i++) {
        reg = i << 24;
        for (j = 0; j < 8; j++) {
            topBit = reg >> 31;
            reg <<= 1;
            if (topBit) {
                reg ^= g_crc_key;
            }
        }
        g_crc_table[i] = reg;
    }
}

/* CRC of a string, upper-casing as it goes. */
unsigned int CRC_ProcessStringIgnoreCase(char *ptr) {
    unsigned int reg = 0;
    unsigned int top;
    char c;

    while (*ptr != '\0') {
        top = reg >> 24;
        ptr++;
        c = ptr[-1];
        if (c >= 'a' && c <= 'z') {
            c -= 0x20;
        }
        reg = (reg << 8) ^ g_crc_table[c ^ top];
    }
    return reg;
}

/* Picks a sample of a group: the next in sequence, or at random. */
int GroupBuffer_GetSample(int group, int seqmode) {
    int gindex = g_groups[group].index;
    int gnum = g_groups[group].num;
    int r;

    if (seqmode) {
        r = g_groups[group].seq++;
        if (g_groups[group].seq >= gnum) {
            g_groups[group].seq = 0;
        }
    } else {
        seed = NuRandIntSeeded(&seed);
        if (gnum == 0) {
            gnum = 1;
        }
        r = (seed >> 16) % gnum;
    }
    return g_groupBuffer[gindex + r];
}

/* Looks a sound up by name in the hash table. */
int GetSfxId(char *name) {
    unsigned int hash;
    int index;

    if (name == NULL) {
        return -1;
    }
    if (g_soundMap == NULL) {
        return -1;
    }
    hash = CRC_ProcessStringIgnoreCase(name) & 0xff;
    index = g_soundMap[hash];
    while (index != -1) {
        if (NuStrNICmp(name, g_soundInfo[index].name, 32) == 0) {
            return index;
        }
        index = g_soundInfo[index].next;
    }
    return -1;
}

/* Whether a sound loops (-1 for no sound). */
int IsSfxLooping(int id) {
    if (id != -1) {
        return g_soundInfo[id].loop;
    }
    return -1;
}

void PlaySfxAndSetVolume(char *name, NUVEC *position, float volume) {
    int sfx_id = GetSfxId(name);
    if (sfx_id != -1) {
        PlaySfxByIdEx(sfx_id, position, volume, 1.0f);
    }
}

void PlaySfxAndSetPitch(char *name, NUVEC *position, float pitch) {
    int sfx_id = GetSfxId(name);
    if (sfx_id != -1) {
        PlaySfxByIdEx(sfx_id, position, 1.0f, pitch);
    }
}

/* Resets a sound table entry to its defaults, naming it from the name pool, and keeps a
 * copy to revert to. */
void InitSoundInfo(int index) {
    g_soundInfo[index].name = sfx_name[NumSfxInst];
    g_soundInfo[index].loop = 0;
    g_soundInfo[index].seq = 0;
    g_soundInfo[index].global = 0;
    g_soundInfo[index].disable = 0;
    g_soundInfo[index].dirty = 0;
    g_soundInfo[index].revertable = 0;
    g_soundInfo[index].priority = 0;
    g_soundInfo[index].pan = 0.0f;
    g_soundInfo[index].pitch_rnd = 0.0f;
    g_soundInfo[index].volume_rnd = 0.0f;
    g_soundInfo[index].fallOff_near = 0.0f;
    g_soundInfo[index].fallOff_far = 0.0f;
    g_soundInfo[index].buzzTimer = 0.0f;
    g_soundInfo[index].rumbleStrength = 0;
    g_soundInfo[index].rumbleSustain = 0.0f;
    g_soundInfo[index].rumbleRelease = 0.0f;
    g_soundInfo[index].category = 0;
    g_soundInfo[index].pitch = 22050;
    g_soundInfo[index].volume = 0x3fff;
    g_soundInfo[index].group = -1;
    g_soundInfo[index].index = -1;
    g_revertSoundInfo[index] = g_soundInfo[index];
}

#include "nu2api/nucore/nufpar.h"
extern float g_audioVersion;

void fnAudioAudio(NUFPAR *f) {
    g_audioVersion = NuFParGetFloat(f);
}

void NuSound3StopSFX(void);
void NuSound3SetSFXPitch(int pitch);

void PauseGameAudio(int ignored) {
    if (NOSOUND == 0) {
        NuSound3StopSFX();
        NuSound3SetSFXPitch(0);
    }
}

/* Where in the next music track to start. */
void SetPreSeekStartPoint(float offset) {
    Music.PreSeekStartPoint = offset;
}

/* Sets the music volume and applies it to the playing stream. */
void SetMusicVolume(float MusicVol) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        MusicVolume = MusicVol;
        if (Music.CurMode == MUSIC_ACTIVE) {
            NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[Music.CurSfx].ID * MusicVol));
        }
    }
}

/* Forgets the pre-seeked track. */
void ResetPreSeek(void) {
    if (Music.CurMode == MUSIC_CUT) {
        Music.CurSfx = -1;
        Music.PreSeekStartPoint = 0.0f;
    } else {
        Music.OppSfx = -1;
        Music.CurPreSeek = -1;
        Music.SeekNotDone = 0;
        Music.PreSeekStartPoint = 0.0f;
    }
}

/* Stops both music streams and clears the music state. */
void SoundStopMusic(void) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        NuSoundStopStereoStream(0);
        NuSoundStopStereoStream(1);
        Music.CurMode = MUSIC_NONE;
        Music.CurPreSeek = -1;
        Music.CurSfx = -1;
        Music.OppSfx = -1;
        Music.CurVol = 0.0f;
        Music.CurStream = 0;
        Music.CurPlayCnt = 0;
        Music.SeekNotDone = 0;
        Music.CutSceneWaitCnt = 0;
        Music.CutSound[0] = 0;
        Music.CutSound[1] = 0;
        Music.AltActive = 0;
        Music.UnpaseMusic = 0;
        Music.AltSfx = -1;
    }
}

/* Forgets the cutscene whose music is playing (any cutscene, if inst is NULL). */
void ClearLinkedCutSceneMusic(instNUGCUTSCENE *inst) {
    if (inst == NULL || inst == Music.CutInst) {
        Music.CutInst = NULL;
    }
}

/* Swaps the two streams: the pre-seeked track becomes the current one, fading in (Mode) or
 * at once (MUSIC_INSTANT). */
void SwapMusic(int Mode) {
    int Sfx;
    int ssfx;

    if (NOSOUND == 0 && NOMUSIC == 0) {
        Sfx = Music.CurSfx;
        Music.CurStream = 1 - Music.CurStream;
        Music.CurSfx = Music.OppSfx;
        Music.OppSfx = Sfx;
        ssfx = Music.CurSfx;
        NuSoundResumeStereoStream(Music.CurStream);
        if (Mode == MUSIC_INSTANT) {
            NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[ssfx].ID * MusicVolume));
            NuSoundPauseStereoStream(1 - Music.CurStream);
            NuSoundSetStereoStreamVolume(1 - Music.CurStream, 0);
            Music.CurMode = MUSIC_ACTIVE;
            Music.CurVol = 1.0f;
            NuSoundUpdate();
            return;
        }
        if (Music.CurMode == MUSIC_SWAPFADE || Music.CurMode == MUSIC_SWAPQUICKFADE) {
            Music.CurVol = 1.0f - Music.CurVol;
        } else {
            Music.CurVol = 0.0f;
        }
        NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[ssfx].ID * Music.CurVol));
        Music.CurMode = (Mode == MUSIC_QUICKFADE) + MUSIC_SWAPFADE;
        NuSoundUpdate();
    }
}

/* Plays a sound at full volume and normal pitch. */
void PlaySfxById(int id, NUVEC *pos) {
    PlaySfxByIdEx(id, pos, 1.0f, 1.0f);
}

void PlaySfxByIdAndSetVolume(int id, NUVEC *pos, float volume) {
    PlaySfxByIdEx(id, pos, volume, 1.0f);
}

/* Plays a sound by name, if there is one. */
void PlaySfx(char *name, NUVEC *pos) {
    int id = GetSfxId(name);

    if (id != -1) {
        PlaySfxByIdEx(id, pos, 1.0f, 1.0f);
    }
}
