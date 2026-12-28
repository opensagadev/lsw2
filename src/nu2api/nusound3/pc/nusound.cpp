#include <windows.h>
#include <dsound.h>
#include <mmsystem.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern "C" {
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nusound3/nusound.h"
    extern NUVEC g_unk038985b0;
    extern float g_unk03898ce8;
    extern int pc_app_active;
}
#include "nu2api/nucore/pcdisplay.h"
#include "nu2api/nuwin32/wavefile.h"

/* The sound layer over DirectSound: the two streams the music plays on, the sound effects' samples and the voices that play them. */

extern HWND pc_hwnd;

void FUN_005a4c40(...);
void FUN_005af580(char *name, WAVEFORMATEX **format, DWORD *size);
void FUN_005af650(char *name, WAVEFORMATEX **format, DWORD *size, char *buffer, int buffer_size);
void FUN_005af720(IDirectSoundBuffer *buffer);
void FUN_005af7b0(void);

void SetBufferVolume(IDirectSoundBuffer *buffer, float volume);

CRITICAL_SECTION g_bgCritSec_sound;
DWORD dwThreadId;
float VolumeTable[0x4000];
char wavdata[2000000];
static NUSOUND_FILENAME_INFO *audio_nfi;
char thedatafile_String[0x804];
static int audio_numsamples;
static i16 *audio_bitflags;
int g_unk035b3728;
static int audio_numbitflags;
extern "C" int NUSOUND_STREAM_0 = 0;
static int audio_crit_section_init;
static int play3d_cnt;
static int play3dloop_cnt;
static int play3dloopupdate_cnt;
static int global_tod;
static int loops_alive;
static int spots_alive;
int g_unk035b3750;
int nusound_enabled;

extern "C" float nusound_fade_end = 15.0f;
extern "C" float nusound_fade_start = 2.0f;
extern "C" int NUSOUND_STREAM_1 = 1;
extern "C" int NUSOUND_STREAM_2 = 2;
int InstancePlayingAtSTREAM0 = -1;
int InstancePlayingAtSTREAM2 = -1;
float global_volume_adjust = 600.0f;
int dwThrdParam = 1;
int loop_hold_time = 133;

static const float section_seconds = 4.0f;

/* Two wave files that play through looping buffers of three sections of four seconds; the thread fills the section played last. */
class CNUAPIAudioStream {
  public:
    int section_size[2];           /* +0x000 */
    CWaveFile *wave[2];            /* +0x008 */
    IDirectSoundBuffer *buffer[2]; /* +0x010 */
    char name[2][0x400];           /* +0x018 */
    float length[2];               /* +0x818 seconds */
    DSBUFFERDESC desc[2];          /* +0x820 */
    DWORD write_pos[2];            /* +0x868 */
    int bytes_read[2];             /* +0x870 */
    DWORD last_pos[2];             /* +0x878 */
    unsigned char pad_880[3];      /* +0x880 */
    bool start[2];                 /* +0x883 play it at the next update */
    bool offset[2];                /* +0x885 */
    unsigned char pad_887;         /* +0x887 */
    LONG volume[2];                /* +0x888 */
    int cur_volume[2];             /* +0x890 */
    bool seeking[2];               /* +0x898 */
    unsigned char pad_89a[2];      /* +0x89a */
    float start_time[2];           /* +0x89c */
    bool loop[2];                  /* +0x8a4 */
    bool filled[2];                /* +0x8a6 */
    unsigned char pad_8a8[2];      /* +0x8a8 */
    bool first[2];                 /* +0x8aa */
    bool paused[2];                /* +0x8ac */
    unsigned char pad_8ae[2];      /* +0x8ae */

    CNUAPIAudioStream() {
        memset(this, 0, sizeof(*this));
    }

    ~CNUAPIAudioStream() {
        Release();
    }

    void Reset(int channel) {
        if (buffer[channel] != NULL) {
            buffer[channel]->Release();
            buffer[channel] = NULL;
        }
        section_size[channel] = 0;
        length[channel] = 0;
        name[channel][0] = '\0';
        memset(&desc[channel], 0, sizeof(desc[channel]));
        write_pos[channel] = 0;
        bytes_read[channel] = 0;
        last_pos[channel] = 0;
        start[channel] = false;
        volume[channel] = 0;
        cur_volume[channel] = -1;
        paused[channel] = false;
        first[channel] = true;
    }

    void Play(char *filename, int channel, float seconds, IDirectSound8 *factory, LONG vol, bool pause, bool looping) {
        EnterCriticalSection(&g_bgCritSec_sound);
        loop[channel] = looping;
        seeking[channel] = true;
        start_time[channel] = pc_display.FUN_005a9c30();
        Reset(channel);
        if (wave[channel] == NULL) {
            wave[channel] = new CWaveFile;
        } else {
            wave[channel]->ResetFile();
        }
        memset(&desc[channel], 0, sizeof(desc[channel]));
        wave[channel]->Open(filename, NULL, WAVEFILE_READ);
        desc[channel].lpwfxFormat = wave[channel]->m_pwfx;
        if (desc[channel].lpwfxFormat != NULL) {
            length[channel] = (float)wave[channel]->GetSize() / (float)desc[channel].lpwfxFormat->nAvgBytesPerSec;
            sprintf(name[channel], "%s", filename);
            offset[channel] = seconds != 0.0f ? true : false;
            section_size[channel] = (int)((float)desc[channel].lpwfxFormat->nAvgBytesPerSec * section_seconds);
            desc[channel].dwBufferBytes = (int)((float)desc[channel].lpwfxFormat->nAvgBytesPerSec * 12.0f);
            desc[channel].dwSize = sizeof(desc[channel]);
            desc[channel].dwFlags = DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLVOLUME;
            desc[channel].guid3DAlgorithm = DS3DALG_DEFAULT;
            factory->CreateSoundBuffer(&desc[channel], &buffer[channel], NULL);
            if (pause) {
                start[channel] = false;
                paused[channel] = true;
            } else {
                start[channel] = true;
                paused[channel] = false;
            }
            filled[channel] = false;
            volume[channel] = vol;
        }
        LeaveCriticalSection(&g_bgCritSec_sound);
    }

    /* Whether a looping stream reached its end before the section was full. This helper is a guess. */
    bool IsShort(int channel, DWORD read) {
        if (bytes_read[channel] == 0) {
            if (read == section_size[channel] * 2) {
                return false;
            }
        } else if (read == section_size[channel]) {
            return false;
        }
        return loop[channel];
    }

    void WriteToBuffer(int channel) {
        DWORD read = 0;
        void *data1 = NULL;
        void *data2 = NULL;
        DWORD size1 = 0;
        DWORD size2 = 0;
        int size = section_size[channel];

        if (bytes_read[channel] == 0) {
            size *= 2;
        }
        if (buffer[channel]->Lock(write_pos[channel], size, &data1, &size1, &data2, &size2, 0) >= 0) {
            memset(data1, 0, size1);
            wave[channel]->Read((BYTE *)data1, size1, &read);
            if (data2 != NULL) {
                memset(data2, 0, size2);
                wave[channel]->Read((BYTE *)data2, size2, &read);
            }
            buffer[channel]->Unlock(data1, size1, data2, size2);
        }
        if (IsShort(channel, read)) {
            wave[channel]->ResetFile();
            if (buffer[channel]->Lock(write_pos[channel] + read, size - read, &data1, &size1, &data2, &size2, 0) >= 0) {
                memset(data1, 0, size1);
                wave[channel]->Read((BYTE *)data1, size1, &read);
                if (data2 != NULL) {
                    memset(data2, 0, size2);
                    wave[channel]->Read((BYTE *)data2, size2, &read);
                }
                buffer[channel]->Unlock(data1, size1, data2, size2);
            }
        }
        if (bytes_read[channel] == 0) {
            write_pos[channel] += section_size[channel] * 2;
        } else {
            write_pos[channel] += section_size[channel];
        }
        if (write_pos[channel] >= desc[channel].dwBufferBytes) {
            if (write_pos[channel] > desc[channel].dwBufferBytes) {
                write_pos[channel] -= desc[channel].dwBufferBytes;
            } else {
                write_pos[channel] = 0;
            }
        }
        bytes_read[channel] += read;
    }

    void SetStop(int channel) {
        EnterCriticalSection(&g_bgCritSec_sound);
        if (buffer[channel] != NULL) {
            buffer[channel]->Stop();
            Reset(channel);
        }
        LeaveCriticalSection(&g_bgCritSec_sound);
    }

    void SetResume(int channel) {
        EnterCriticalSection(&g_bgCritSec_sound);
        if (buffer[channel] != NULL) {
            buffer[channel]->Play(0, 0, DSBPLAY_LOOPING);
        }
        paused[channel] = false;
        LeaveCriticalSection(&g_bgCritSec_sound);
    }

    void SetPause(int channel) {
        EnterCriticalSection(&g_bgCritSec_sound);
        if (buffer[channel] != NULL) {
            buffer[channel]->Stop();
        }
        paused[channel] = true;
        LeaveCriticalSection(&g_bgCritSec_sound);
    }

    void Release(void) {
        if (wave[0] != NULL) {
            wave[0]->Close();
            delete wave[0];
            wave[0] = NULL;
        }
        if (wave[1] != NULL) {
            wave[1]->Close();
            delete wave[1];
            wave[1] = NULL;
        }
        if (buffer[0] != NULL) {
            buffer[0]->Release();
            buffer[0] = NULL;
        }
        if (buffer[1] != NULL) {
            buffer[1]->Release();
            buffer[1] = NULL;
        }
    }

    void Update(void) {
        static int udc[2];
        DWORD play_pos;
        DWORD write_cursor;
        DWORD status;
        DWORD size;
        float seconds;
        bool written;
        int i;

        EnterCriticalSection(&g_bgCritSec_sound);
        for (i = 0; i < 2; i++) {
            if (buffer[i] == NULL) {
                seeking[i] = false;
            } else {
                written = false;
                seconds = offset[i];
                if (seconds != 0.0f) {
                    wave[i]->FUN_005b0430(seconds);
                    offset[i] = false;
                }
                buffer[i]->GetCurrentPosition(&play_pos, &write_cursor);
                if (first[i] || play_pos != 0) {
                    first[i] = false;
                    if (play_pos == 0 && last_pos[i] == 0) {
                        size = section_size[i] + 1;
                    } else if (play_pos > last_pos[i]) {
                        size = play_pos - last_pos[i];
                    } else if (play_pos == last_pos[i]) {
                        size = 0;
                    } else {
                        size = desc[i].dwBufferBytes - last_pos[i] + play_pos;
                    }
                    if (((buffer[i] != NULL && (buffer[i]->GetStatus(&status), (status & DSBSTATUS_PLAYING) != 0)) || !filled[i]) &&
                        size >= (DWORD)section_size[i]) {
                        udc[i]++;
                        last_pos[i] = filled[i] ? play_pos : 0;
                        WriteToBuffer(i);
                        written = true;
                        filled[i] = true;
                    }
                    if (cur_volume[i] != volume[i]) {
                        cur_volume[i] = volume[i];
                    }
                    SetBufferVolume(buffer[i], (float)cur_volume[i]);
                    if (start[i] && !paused[i]) {
                        start[i] = false;
                        pc_display.FUN_005a9c30();
                        buffer[i]->Play(0, 0, DSBPLAY_LOOPING);
                    }
                    if (written) {
                        seeking[i] = false;
                    }
                    start_time[i] = 0.0f;
                }
            }
        }
        LeaveCriticalSection(&g_bgCritSec_sound);
    }
};

/* One sound that plays: a copy of its sample's buffer. */
struct NUAPIAUDIOINSTANCE {
    IDirectSoundBuffer *buffer;     /* +0x00 */
    struct NUAPIAUDIOSOUND *sample; /* +0x04 */
    int looping;                    /* +0x08 */
    int sample_id;                  /* +0x0c */
    NUVEC *pos;                     /* +0x10 what a loop is known by */
    bool requested;                 /* +0x14 */
    bool fading;                    /* +0x15 nobody asked for the loop any more */
    float fade_start;               /* +0x18 */
    float fade_end;                 /* +0x1c */
    int volume;                     /* +0x20 */
    int tod;                        /* +0x24 */
    int hold_time;                  /* +0x28 */
};

struct NUAPIAUDIOSOUND {
    IDirectSoundBuffer *buffer; /* +0x000 */
    IUnknown *unk_004;          /* +0x004 */
    char name[0x400];           /* +0x008 */
    bool loaded;                /* +0x408 */
};

class NUAPIAudio {
  public:
    int total_bytes;                  /* +0x00000 */
    bool unk_004;                     /* +0x00004 */
    bool unk_005;                     /* +0x00005 */
    bool unk_006;                     /* +0x00006 */
    int unk_008;                      /* +0x00008 */
    NUAPIAUDIOINSTANCE instances[64]; /* +0x0000c one-shots, then loops */
    NUAPIAUDIOSOUND sounds[900];      /* +0x00b0c */
    CNUAPIAudioStream stream;         /* +0xe453c */
    int instance_count;               /* +0xe4dec */
    bool reverb;                      /* +0xe4df0 */
    HANDLE thread;                    /* +0xe4df4 */
    IDirectSound8 *factory;           /* +0xe4df8 */
    DSCAPS caps;                      /* +0xe4dfc */
    DWORD speaker_config;             /* +0xe4e5c */
    IDirectSoundBuffer *primary;      /* +0xe4e60 */
    DSBUFFERDESC primary_desc;        /* +0xe4e64 */
    IDirectSound3DListener *listener; /* +0xe4e88 */
    IUnknown *unk_e4e8c;              /* +0xe4e8c */
    IUnknown *unk_e4e90;              /* +0xe4e90 */
    IUnknown *unk_e4e94;              /* +0xe4e94 */

    NUAPIAudio();
    ~NUAPIAudio();
    void Release(void);
    void Initialize(bool unused, bool b, bool c);
    void LoadMusic(char *name, int index);
    void PlayMusic(int index, bool loop, int channel, float volume, float unused, float seconds, bool pause);
    void LoadSoundFX(char *name, int index);
    void Reset(void);
    int InstanceNew(int sample_id, int loop);
    void InstancePlay(int id, bool loop, float volume, float unused);
    void InstanceRelease(int id);
    void InstanceSetLoopInfo(int id, NUVEC *pos, int unused, float fade_start, float fade_end, int volume);
    bool InstanceGetLoopID(NUVEC *pos, int sample_id, int *id);
    void InstanceSetFrequency(int id, LONG pitch);
    void InstanceSetVolume(int id, LONG volume);
    void StopSoundFX(void);
    void Update(void);
};

NUAPIAudio d3dAudio;

inline float ConvertVolume(int volume) {
    if (volume > 0x3fff) {
        volume = 0;
    }
    return VolumeTable[volume];
}

/* In hundredths of a decibel. */
void SetBufferVolume(IDirectSoundBuffer *buffer, float volume) {
    volume -= global_volume_adjust;
    volume = max(-10000.0f, min(0.0f, volume));
    buffer->SetVolume((LONG)volume);
}

void NuSoundExitThreads(void) {
    TerminateThread(d3dAudio.thread, 0);
}

void NUAPIAudio::LoadMusic(char *name, int index) {
    char path[0x400];
    int length;

    sounds[index].loaded = true;
    if (name != NULL) {
        length = NuStrLen(name);
        name[length - 3] = 'W';
        name[length - 2] = 'G';
        name[length - 1] = 'T';
    }
    sprintf(sounds[index].name, "%s", name);
}

void NUAPIAudio::PlayMusic(int index, bool loop, int channel, float volume, float unused, float seconds, bool pause) {
    if (factory != NULL) {
        stream.Play(sounds[index].name, channel, seconds, factory, (LONG)volume, pause, loop);
    }
}

void NUAPIAudio::LoadSoundFX(char *name, int index) {
    DSBUFFERDESC desc;
    char path[0x800];
    int size;

    sounds[index].loaded = true;
    memset(&desc, 0, sizeof(desc));
    if (NuDatGet() != NULL && (size = NuFileLoadBuffer(name, wavdata, sizeof(wavdata))) != 0) {
        FUN_005af650("", &desc.lpwfxFormat, &desc.dwBufferBytes, wavdata, size);
    } else {
        NuFileGetCurrentDirectory(path);
        strcat(path, name);
        FUN_005af580(path, &desc.lpwfxFormat, &desc.dwBufferBytes);
    }
    if (desc.lpwfxFormat != NULL) {
        if (factory == NULL) {
            return;
        }
        sprintf(sounds[index].name, "%s", name);
        total_bytes += desc.dwBufferBytes;
        desc.guid3DAlgorithm = DS3DALG_DEFAULT;
        desc.dwSize = sizeof(desc);
        desc.dwFlags = DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLVOLUME | DSBCAPS_LOCSOFTWARE;
        if (factory->CreateSoundBuffer(&desc, &sounds[index].buffer, NULL) >= 0) {
            FUN_005af720(sounds[index].buffer);
        }
    }
    FUN_005af7b0();
}

void NUAPIAudio::Reset(void) {
    int i;

    for (i = 0; i < 64; i++) {
        if (instances[i].buffer != NULL) {
            instances[i].buffer->Release();
            instances[i].buffer = NULL;
        }
    }
    for (i = 0; i < 900; i++) {
        if (sounds[i].buffer != NULL) {
            sounds[i].buffer->Release();
            sounds[i].buffer = NULL;
        }
        if (sounds[i].unk_004 != NULL) {
            sounds[i].unk_004->Release();
            sounds[i].unk_004 = NULL;
        }
        sounds[i].loaded = false;
    }
    instance_count = 0;
    total_bytes = 0;
}

/* A voice for a sample; -1 when all are in use. */
int NUAPIAudio::InstanceNew(int sample_id, int loop) {
    int first;
    int last;
    int i;
    NUAPIAUDIOSOUND *sound;
    HRESULT result;
    if (factory == NULL) {
        return -1;
    }
    if (!pc_app_active) {
        return -1;
    }
    if (loop != 0) {
        first = 32;
        last = 64;
    } else {
        first = 0;
        last = 32;
    }
    for (i = first; i < last; i++) {
        if (instances[i].buffer == NULL) {
            sound = &sounds[sample_id];
            if (sound->buffer == NULL) {
                return -1;
            }
            result = factory->DuplicateSoundBuffer(sound->buffer, &instances[i].buffer);
            if (result < 0) {
                DWORD status;
                sound->buffer->GetStatus(&status);
                FUN_005a4c40(result, "Failed to create duplicate buffer");
                return -1;
            }
            instances[i].sample_id = sample_id;
            instances[i].sample = sound;
            instance_count++;
            return i;
        }
    }
    return -1;
}

void NUAPIAudio::InstancePlay(int id, bool loop, float volume, float unused) {
    DWORD status;

    if (instances[id].buffer != NULL) {
        instances[id].looping = 0;
        if (loop) {
            instances[id].looping = 1;
        }
        SetBufferVolume(instances[id].buffer, (float)(LONG)volume);
        instances[id].buffer->GetStatus(&status);
        if ((status & DSBSTATUS_PLAYING) == 0) {
            instances[id].buffer->Play(0, 0, instances[id].looping);
        }
    }
}

void NUAPIAudio::InstanceRelease(int id) {
    if (instances[id].buffer != NULL) {
        instances[id].buffer->Stop();
        instances[id].buffer->Release();
        instances[id].buffer = NULL;
        instance_count--;
    }
    memset(&instances[id], 0, sizeof(instances[id]));
}

/* Finds the loop that plays for this position (true), or gets a new voice for it. */
bool NUAPIAudio::InstanceGetLoopID(NUVEC *pos, int sample_id, int *id) {
    int i;

    if (pc_app_active == 0) {
        *id = -1;
        return false;
    }
    for (i = 0; i < 64; i++) {
        if (instances[i].sample_id == sample_id && instances[i].pos == pos && !instances[i].fading) {
            *id = i;
            return true;
        }
    }
    *id = InstanceNew(sample_id, 1);
    return false;
}

void NUAPIAudio::InstanceSetFrequency(int id, LONG pitch) {
    if (instances[id].buffer != NULL) {
        if (pitch < 0) {
            pitch = -pitch;
        }
        instances[id].buffer->SetFrequency((DWORD)((float)(pitch * 44100.0f) * 0.00026574542f));
    }
}

inline void NUAPIAudio::InstanceSetVolume(int id, LONG volume) {
    instances[id].volume = volume;
    if (instances[id].buffer != NULL) {
        SetBufferVolume(instances[id].buffer, ConvertVolume(volume));
    }
}

inline void NUAPIAudio::InstanceSetLoopInfo(int id, NUVEC *pos, int unused, float fade_start, float fade_end, int volume) {
    instances[id].pos = pos;
    instances[id].requested = true;
    instances[id].fade_start = fade_start;
    instances[id].fade_end = fade_end;
    instances[id].volume = volume;
    instances[id].tod = global_tod;
    instances[id].hold_time = loop_hold_time;
}

IDirectSound8 *NuSoundGetGetDS(void) {
    return d3dAudio.factory;
}

extern "C" int NuSoundSetReverb(int mode) {
    d3dAudio.reverb = mode != 0;
    return 1;
}

extern "C" void NuSoundPlayPri(int SSample, int VolL, int VolR, int Pitch, int BuzzTimer, int RumbleStrength, int Sustain, int Release,
                               int pri) {
    int id;

    id = d3dAudio.InstanceNew(SSample, 0);
    if (id > -1) {
        d3dAudio.InstancePlay(id, false, ConvertVolume(VolL), 0.0f);
    }
}

extern "C" void NuSoundPlay3dPri(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, int BuzzTimer, int RumbleStrength,
                                 int RumbleSustain, int RumbleRelease, int pri) {
    NUVEC listener;
    NUVEC source;
    NUVEC diff;
    float dist;
    float full;
    int volume;
    int id;

    id = d3dAudio.InstanceNew(SSample, 0);
    listener.x = g_unk038985b0.x;
    listener.y = g_unk038985b0.y;
    listener.z = g_unk038985b0.z;
    source.x = pos->x;
    source.y = pos->y;
    source.z = pos->z;
    dist = NuVecDist(&listener, &source, &diff);
    volume = VolL;
    full = (float)VolL;
    if (dist >= nusound_fade_end) {
        return;
    }
    if (dist > nusound_fade_start && dist < nusound_fade_end) {
        volume = VolL - (int)((dist - nusound_fade_start) * full / (nusound_fade_end - nusound_fade_start));
        volume = max(0, min(0x3fff, volume));
    }
    if (id > -1) {
        d3dAudio.InstancePlay(id, false, ConvertVolume(volume), 0.0f);
        play3d_cnt++;
    }
}

extern "C" void NuSoundPlay3dLoopSfx(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, int BuzzTimer, int RumbleStrength,
                                     int RumbleSustain, int RumbleRelease) {
    NUVEC listener;
    NUVEC source;
    NUVEC diff;
    float dist;
    float full;
    int volume;
    int id;
    bool playing;

    playing = d3dAudio.InstanceGetLoopID(pos, SSample, &id);
    listener.x = g_unk038985b0.x;
    listener.y = g_unk038985b0.y;
    listener.z = g_unk038985b0.z;
    source.x = pos->x;
    source.y = pos->y;
    source.z = pos->z;
    dist = NuVecDist(&listener, &source, &diff);
    volume = VolL;
    full = (float)VolL;
    if (dist > nusound_fade_start && dist < nusound_fade_end) {
        volume = VolL - (int)((dist - nusound_fade_start) * full / (nusound_fade_end - nusound_fade_start));
        volume = max(0, min(0x3fff, volume));
    }
    if (id > -1) {
        d3dAudio.InstanceSetLoopInfo(id, pos, 0, nusound_fade_start, nusound_fade_end, VolL);
        if (!playing) {
            d3dAudio.InstancePlay(id, true, ConvertVolume(volume), 0.0f);
            d3dAudio.InstanceSetFrequency(id, Pitch);
            play3dloop_cnt++;
        } else {
            d3dAudio.InstanceSetVolume(id, volume);
            if (Pitch > 0) {
                d3dAudio.InstanceSetFrequency(id, Pitch);
            }
            play3dloopupdate_cnt++;
        }
    }
}

extern "C" void NuSoundStopStereoStream(int stereostream) {
    d3dAudio.stream.SetStop(stereostream);
}

extern "C" void NuSoundResumeStereoStream(int stereostream) {
    d3dAudio.stream.SetResume(stereostream);
}

extern "C" void NuSoundPauseStereoStream(int stereostream) {
    d3dAudio.stream.SetPause(stereostream);
}

extern "C" void NuSoundSetStereoStreamVolume(int stereostream, int vol) {
    d3dAudio.stream.volume[stereostream] = (LONG)ConvertVolume(vol);
}

extern "C" NUSOUNDSTREAMSTATUS NuSoundGetStereoStreamStatus(int stereostream) {
    DWORD status;

    if (d3dAudio.stream.seeking[stereostream]) {
        return NUSOUNDSTREAMSTATUS_BUSY;
    }
    if (d3dAudio.stream.buffer[stereostream] != NULL) {
        d3dAudio.stream.buffer[stereostream]->GetStatus(&status);
        if ((status & DSBSTATUS_PLAYING) != 0) {
            return NUSOUNDSTREAMSTATUS_PLAYING;
        }
    }
    return NUSOUNDSTREAMSTATUS_IDLE;
}

extern "C" void NuSoundPlayStereoV(NUSOUNDPLAYTOK tok, ...) {
    va_list args;
    int left = NUSOUND_STREAM_0;
    int right = NUSOUND_STREAM_1;
    int stereostream = 0;
    int sample = -1;
    int volume = 0x3fff;
    float offset = 0.0f;
    bool pause = false;

    va_start(args, tok);
    while (tok != NUSOUNDPLAYTOK_END) {
        switch (tok) { // NOLINT(clang-diagnostic-switch)
            case NUSOUNDPLAYTOK_NULL:
            case NUSOUNDPLAYTOK_END:
                goto next;
            case NUSOUNDPLAYTOK_STEREOSTREAM:
                stereostream = va_arg(args, int);
                break;
            case NUSOUNDPLAYTOK_SAMPLE:
            case NUSOUNDPLAYTOK_SAMPLEL:
                sample = va_arg(args, int);
                break;
            case NUSOUNDPLAYTOK_SAMPLER:
            case NUSOUNDPLAYTOK_VOLR:
            case NUSOUNDPLAYTOK_PITCH:
            case NUSOUNDPLAYTOK_LOOPTYPE:
                va_arg(args, int);
                break;
            case NUSOUNDPLAYTOK_VOL:
            case NUSOUNDPLAYTOK_VOLL:
                volume = va_arg(args, int);
                break;
            case NUSOUNDPLAYTOK_STARTOFFSET:
                offset = (float)va_arg(args, double);
                break;
            case NUSOUNDPLAYTOK_PAUSED:
                pause = true;
                break;
        }
    next:
        tok = va_arg(args, NUSOUNDPLAYTOK);
    }
    if (stereostream != 0) {
        left = NUSOUND_STREAM_2;
        right = 3;
    }
    if (left != -1 && right != -1) {
        bool loop = false;

        if (audio_nfi[sample].LoopInfo == 0) {
            loop = true;
        }
        d3dAudio.PlayMusic(sample, loop, stereostream, ConvertVolume(volume), 0.0f, offset, pause);
    }
}

extern "C" void NuSoundSetRequestTable(i16 *tab, int shortcount) {
    audio_bitflags = tab;
    audio_numbitflags = shortcount;
}

extern "C" int NuSoundLoadingSfx(void) {
    return nusound_enabled != 0;
}

extern "C" void NuSoundSetLoopHoldTime(float seconds) {
    loop_hold_time = (int)(seconds * 1000.0f);
}

DWORD WINAPI ThreadFunc(void *param) {
    while (true) {
        d3dAudio.stream.Update();
        Sleep(10);
    }
}

void NUAPIAudio::Release(void) {
    int i;

    for (i = 0; i < 64; i++) {
        if (instances[i].buffer != NULL) {
            instances[i].buffer->Release();
            instances[i].buffer = NULL;
        }
    }
    for (i = 0; i < 900; i++) {
        if (sounds[i].buffer != NULL) {
            sounds[i].buffer->Release();
            sounds[i].buffer = NULL;
        }
        if (sounds[i].unk_004 != NULL) {
            sounds[i].unk_004->Release();
            sounds[i].unk_004 = NULL;
        }
    }
    stream.Release();
    if (unk_e4e8c != NULL) {
        unk_e4e8c->Release();
        unk_e4e8c = NULL;
    }
    if (listener != NULL) {
        listener->Release();
        listener = NULL;
    }
    if (primary != NULL) {
        primary->Release();
        primary = NULL;
    }
    if (factory != NULL) {
        factory->Release();
        factory = NULL;
    }
    if (unk_e4e90 != NULL) {
        unk_e4e90->Release();
        unk_e4e90 = NULL;
    }
    if (unk_e4e94 != NULL) {
        unk_e4e94->Release();
        unk_e4e94 = NULL;
    }
}

void NUAPIAudio::Initialize(bool unused, bool b, bool c) {
    unk_005 = b;
    unk_006 = c;
    if (DirectSoundCreate8(NULL, &factory, NULL) >= 0) {
        factory->SetCooperativeLevel(pc_hwnd, DSSCL_PRIORITY);
        caps.dwSize = sizeof(caps);
        factory->GetCaps(&caps);
        factory->GetSpeakerConfig(&speaker_config);
        memset(&primary_desc, 0, sizeof(primary_desc));
        primary_desc.dwSize = sizeof(primary_desc);
        primary_desc.dwBufferBytes = 0;
        primary_desc.lpwfxFormat = NULL;
        primary_desc.dwFlags = DSBCAPS_PRIMARYBUFFER | DSBCAPS_CTRL3D;
        factory->CreateSoundBuffer(&primary_desc, &primary, NULL);
        if (primary != NULL) {
            WAVEFORMATEX format;

            format.wFormatTag = WAVE_FORMAT_PCM;
            format.nChannels = 2;
            format.wBitsPerSample = 16;
            format.nSamplesPerSec = 44100;
            format.nBlockAlign = 4;
            format.nAvgBytesPerSec = 176400;
            format.cbSize = 0;
            primary->SetFormat(&format);
        }
        primary->QueryInterface(IID_IDirectSound3DListener, (void **)&listener);
        thread = CreateThread(NULL, 0, ThreadFunc, &dwThrdParam, 0, &dwThreadId);
    }
}

void NUAPIAudio::StopSoundFX(void) {
    int i;

    for (i = 0; i < 64; i++) {
        InstanceRelease(i);
    }
}

/* Lets loops that nobody asked for any more fade out, and frees the voices that are done. */
void NUAPIAudio::Update(void) {
    int i;
    DWORD status;
    int elapsed;

    loops_alive = 0;
    spots_alive = 0;
    global_tod = timeGetTime() & 0x7fffffff;
    for (i = 32; i < 64; i++) {
        if (instances[i].buffer != NULL) {
            loops_alive++;
            instances[i].buffer->GetStatus(&status);
            if (instances[i].pos != NULL && (status & DSBSTATUS_LOOPING) != 0) {
                elapsed = global_tod - instances[i].tod;
                if (elapsed < 0) {
                    elapsed -= 0x80000000;
                }
                if ((DWORD)elapsed > (DWORD)instances[i].hold_time) {
                    instances[i].fading = true;
                } else {
                    instances[i].fading = false;
                }
                if (instances[i].fading) {
                    LONG level = 0;
                    instances[i].buffer->GetVolume(&level);
                    level += (int)(g_unk03898ce8 * -3500.0f);
                    if (level < -7000) {
                        InstanceRelease(i);
                    } else {
                        SetBufferVolume(instances[i].buffer, (float)level);
                    }
                } else {
                    float dist;
                    float volume;
                    NUVEC listener_pos;
                    NUVEC source;
                    NUVEC diff;

                    listener_pos.x = g_unk038985b0.x;
                    listener_pos.y = g_unk038985b0.y;
                    listener_pos.z = g_unk038985b0.z;
                    source.x = instances[i].pos->x;
                    source.y = instances[i].pos->y;
                    source.z = instances[i].pos->z;
                    dist = NuVecDist(&listener_pos, &source, &diff);
                    if (dist > instances[i].fade_start && dist < instances[i].fade_end) {
                        volume = (float)instances[i].volume;
                        SetBufferVolume(instances[i].buffer,
                                        ConvertVolume((int)(volume - (dist - instances[i].fade_start) /
                                                                         (instances[i].fade_end - instances[i].fade_start) * volume)));
                    }
                }
                instances[i].requested = false;
            }
        }
    }
    for (i = 0; i < 32; i++) {
        if (instances[i].buffer != NULL) {
            spots_alive++;
            instances[i].buffer->GetStatus(&status);
            if ((status & DSBSTATUS_PLAYING) == 0) {
                InstanceRelease(i);
            }
        }
    }
}

extern "C" void NuSoundSetSampleTable(NUSOUND_FILENAME_INFO *nfi, VARIPTR *buff, VARIPTR end) {
    char filename[0x800];
    char dir[0x800];
    int i;
    int length;

    if (audio_nfi == NULL) {
        d3dAudio.Initialize(false, false, true);
    } else {
        d3dAudio.Reset();
    }
    audio_nfi = nfi;
    audio_numsamples = 0;
    while (nfi[audio_numsamples].ID != -1) {
        audio_numsamples++;
    }
    for (i = 0; i <= 0x3fff; i++) {
        if (i == 0) {
            VolumeTable[i] = -10000.0f;
        } else {
            VolumeTable[i] = (float)log10((float)i / 16383.0f) * 2000.0f;
        }
    }
    for (i = 0; i < audio_numsamples; i++) {
        length = NuStrLen(audio_nfi[i].Filename);
        audio_nfi[i].Filename[length - 3] = 'W';
        audio_nfi[i].Filename[length - 2] = 'A';
        audio_nfi[i].Filename[length - 1] = 'V';
        if (NuStrIStr(audio_nfi[i].Filename, "WindLoop1_L") == NULL && audio_nfi[i].Filename[length - 4] == '.' &&
            (audio_nfi[i].Filename[length - 5] == 'L' || audio_nfi[i].Filename[length - 5] == 'l') &&
            audio_nfi[i].Filename[length - 6] == '_') {
            audio_nfi[i].Filename[length - 6] = '.';
            audio_nfi[i].Filename[length - 5] = 'W';
            audio_nfi[i].Filename[length - 4] = 'A';
            audio_nfi[i].Filename[length - 3] = 'V';
            audio_nfi[i].Filename[length - 2] = '\0';
        }
        if (audio_nfi[i].Filename[17] == 'P' && audio_nfi[i].Filename[18] == 'L' && audio_nfi[i].Filename[19] == '2' &&
            audio_nfi[i].Filename[20] == '_' && audio_nfi[i].Filename[21] == 'P' && audio_nfi[i].Filename[22] == 'S' &&
            audio_nfi[i].Filename[23] == '2') {
            audio_nfi[i].Filename[21] = 'P';
            audio_nfi[i].Filename[22] = 'C';
            audio_nfi[i].Filename[23] = '\\';
        }
        NuFileGetCurrentDirectory(dir);
        sprintf(filename, "%s%s", dir, audio_nfi[i].Filename);
        if (audio_nfi[i].ID < 0x1000) {
            d3dAudio.LoadMusic(filename, i);
        }
    }
}

extern "C" int NuSoundInitEx(void *sfxfileinfo, int sfxfilemax) {
    if (sfxfileinfo != NULL) {
        VARIPTR end; /* not set: without a buffer it is not used */

        NuSoundSetSampleTable((NUSOUND_FILENAME_INFO *)sfxfileinfo, NULL, end);
    }
    return 1;
}

/* Loads the sounds that the game asked for. */
extern "C" void NuSoundUpdateEx(int unused) {
    char dir[0x800];
    char filename[0x800];
    int i;

    if (audio_bitflags != NULL) {
        for (i = 0; i < audio_numsamples; i++) {
            if ((audio_bitflags[i / 16] & (u16)(1 << (i & 15))) != 0 && !d3dAudio.sounds[i].loaded) {
                NuFileGetCurrentDirectory(dir);
                sprintf(filename, "%s%s", dir, audio_nfi[i].Filename);
                if (audio_nfi[i].ID < 0x1000) {
                    d3dAudio.LoadMusic(filename, i);
                } else {
                    d3dAudio.LoadSoundFX(audio_nfi[i].Filename, i);
                }
            }
        }
        d3dAudio.Update();
    }
}

extern "C" void NuSoundUpdate(void) {
    NuSoundUpdateEx(0);
}

extern "C" void NuSoundKillAllAudio(void) {
    d3dAudio.stream.SetStop(0);
    d3dAudio.stream.SetStop(1);
    d3dAudio.StopSoundFX();
}

extern "C" void NuSoundPlay(int SSample, int VolL, int VolR, int Pitch, int BuzzTimer, int RumbleStrength, int Sustain, int Release) {
    NuSoundPlayPri(SSample, VolL, VolR, Pitch, BuzzTimer, RumbleStrength, Sustain, Release, 0);
}

extern "C" void NuSoundPlay3d(NUVEC *pos, int SSample, int VolL, int VolR, int Pitch, int BuzzTimer, int RumbleStrength, int RumbleSustain,
                              int RumbleRelease) {
    NuSoundPlay3dPri(pos, SSample, VolL, VolR, Pitch, BuzzTimer, RumbleStrength, RumbleSustain, RumbleRelease, 0);
}

extern "C" void NuSoundStopSFX(void) {
    d3dAudio.StopSoundFX();
}

extern "C" void NuSoundKillAllAudioWaitEx(int stopstreams) {
    d3dAudio.StopSoundFX();
    if (stopstreams != 0) {
        d3dAudio.stream.SetStop(0);
        d3dAudio.stream.SetStop(1);
    }
}

NUAPIAudio::NUAPIAudio() {
    memset(this, 0, sizeof(*this));
    if (audio_crit_section_init == 0) {
        InitializeCriticalSection(&g_bgCritSec_sound);
        audio_crit_section_init = 1;
    }
}

NUAPIAudio::~NUAPIAudio() {
    Release();
}
