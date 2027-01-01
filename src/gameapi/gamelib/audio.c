// from matohero src/gameapi/gamelib/audio.c
#include "gameapi/gamelib/audio.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/gamelib/gcutscn.h"
#include <string.h>

static int NumSfx;

static int NumSfxNames;

static int NumSfxInst;

int g_lenGroupBuffer;

int g_numGroups;

NUSOUND_FILENAME_INFO *g_music;

int SFX_MUSIC_COUNT;

static float g_audioVersion;

int NOSOUND;

int NOMUSIC;

int fnt_scalex = 10;
int fnt_scaley = 10;
static float MusicVolume = 1.0f;

static float CutVolume = 0.8f;

float MASTERVOLUME = 1.0f;

static unsigned int seed = 0x20558057;

AUDIOMUSIC Music = {0, -1, 0, -1, 0, -1, 0, 0, 0, 0, {0, 0}, 0.0f, 0.0f, 0, -1, NULL};

NUSOUND_FILENAME_INFO SfxInfo[931];

SoundInfo g_soundInfo[930];

unsigned short SfxBits[59];

unsigned short GlobalSfxBits[59];

static char sfx_filename[1021][64];

static int sfx_refcount[1021];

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

static __inline void SetSfxBit_OnEx(int i) {
    if (i >= 0 && i < 930 && i / 16 < 59) {
        SfxBits[i / 16] |= 1 << (i & 15);
    }
}

/* Marks a sound as used in SfxBits. */
void SetSfxBit_On(int sfx) {
    if (sfx >= 0) {
        SetSfxBit_OnEx(g_soundInfo[sfx].index);
    }
}

static __inline void SetSfxBitTab_OffEx(SoundTable *table, int i) {
    if (i >= 0 && i < 930 && i / 16 < 59) {
        table->bits[i / 16] &= 0xffff - (1 << (i & 15));
    }
}

void SetSfxBitTab_Off(SoundTable *table, int sfx) {
    if (sfx >= 0) {
        SetSfxBitTab_OffEx(table, g_soundInfo[sfx].index);
    }
}

void SfxBitsSetAll(unsigned short *bits) {
    memset(bits, -1, sizeof(SfxBits));
}

void SfxBitsStore(unsigned short *bits) {
    NuMemMove(bits, SfxBits, sizeof(SfxBits));
}

void SfxBitsRestore(unsigned short *bits) {
    NuMemMove(SfxBits, bits, sizeof(SfxBits));
}

void SfxBitMaskTable(unsigned short *bits, unsigned short *mask) {
    int i;

    for (i = 0; i < 59; i++) {
        bits[i] &= mask[i];
    }
}

/* Reverts SfxBits to the global set. */
void ResetSounds(void) {
    NuMemMove(SfxBits, GlobalSfxBits, sizeof(SfxBits));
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

/* Looks a sound up by the first size characters of its name. */
int GetSfxIdN(char *name, unsigned int size) {
    int i;

    if (*name == '\0') {
        return -1;
    }
    for (i = 0; i < 930; i++) {
        if (NuStrNICmp(name, g_soundInfo[i].name, size) == 0) {
            return i;
        }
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

/* Plays a sound by id: picks a sample from its group, applies the random pitch/volume
 * and the overrides, and starts it positioned (pos), looping, or plain. */
void PlaySfxByIdEx(int id, NUVEC *pos, float volume_override, float pitch_override) {
    float oldnear;
    int sfx;
    int pitch;
    int vol;
    int loop;
    int pri;
    float pan;
    float oldfar;
    int rumbleStr = 0;
    float buzzTimer;
    float rumbleSustain;
    float rumbleRelease;
    int lvol;
    int rvol;
    buzzTimer = 0.0f;
    oldnear = 0.0f;
    oldfar = 0.0f;

    if (id == -1) {
        return;
    }
    if (g_soundInfo[id].disable || g_soundInfo[id].comment) {
        return;
    }
    pri = g_soundInfo[id].priority;
    if (g_soundInfo[id].group != -1) {
        id = GroupBuffer_GetSample(g_soundInfo[id].group, g_soundInfo[id].seq);
    }
    sfx = g_soundInfo[id].index;
    pitch = (int)((float)g_soundInfo[id].pitch * 3763.0f / 44100.0f);
    pan = g_soundInfo[id].pan;
    loop = g_soundInfo[id].loop;
    buzzTimer = g_soundInfo[id].buzzTimer;
    rumbleStr = g_soundInfo[id].rumbleStrength;
    rumbleSustain = g_soundInfo[id].rumbleSustain;
    rumbleRelease = g_soundInfo[id].rumbleRelease;
    if (g_soundInfo[id].fallOff_near != 0.0f || g_soundInfo[id].fallOff_far != 0.0f) {
        oldnear = nusound_fade_start;
        oldfar = nusound_fade_end;
        nusound_fade_start = g_soundInfo[id].fallOff_near * oldnear / 2.0f;
        nusound_fade_end = g_soundInfo[id].fallOff_far * oldfar / 15.0f;
    }
    if (pos != NULL) {
        if ((pos->x - global_camera.mtx._30) * (pos->x - global_camera.mtx._30) +
                (pos->y - global_camera.mtx._31) * (pos->y - global_camera.mtx._31) +
                (pos->z - global_camera.mtx._32) * (pos->z - global_camera.mtx._32) >
            nusound_fade_end * nusound_fade_end) {
            if (g_soundInfo[id].fallOff_near != 0.0f || g_soundInfo[id].fallOff_far != 0.0f) {
                nusound_fade_start = oldnear;
                nusound_fade_end = oldfar;
            }
            return;
        }
    }
    if (pitch_override != 1.0f) {
        pitch = (int)((float)g_soundInfo[id].pitch * pitch_override * 3763.0f / 44100.0f);
    }
    if (volume_override != 1.0f) {
        if (volume_override > 1.0f) {
            volume_override = 1.0f;
        }
        vol = (int)((float)g_soundInfo[id].volume * volume_override);
    } else {
        vol = g_soundInfo[id].volume;
    }
    vol = (int)((float)vol * MASTERVOLUME);
    if (g_soundInfo[id].pitch_rnd != 0.0f) {
        float r = NuRandFloatSeeded(&seed) * g_soundInfo[id].pitch_rnd;
        if (NuRandIntSeeded(&seed) & 1) {
            r += 1.0f;
        } else {
            r = 1.0f - 0.5f * r;
        }
        pitch = (int)((float)pitch * r);
        if (g_soundInfo[id].loop) {
            pitch = -pitch;
        }
    }
    if (g_soundInfo[id].volume_rnd != 0.0f) {
        float r = NuRandFloatSeeded(&seed) * g_soundInfo[id].volume_rnd + 1.0f;
        vol = (int)((float)vol * r);
    }
    if (sfx >= 0 && sfx < 930) {
        if (pos != NULL) {
            if (loop) {
                NuSoundPlay3dLoopSfx(pos, sfx, vol, vol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease);
            } else if (pri != 0) {
                NuSoundPlay3dPri(pos, sfx, vol, vol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease, pri);
            } else {
                NuSoundPlay3d(pos, sfx, vol, vol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease);
            }
        } else {
            static NUVEC pos;

            lvol = pan < 0.0f ? vol : (int)((1.0f - pan) * (float)vol);
            if (pan > 0.0f) {
                rvol = vol;
            } else {
                rvol = (int)((pan + 1.0f) * (float)vol);
            }
            if (!loop) {
                if (pri != 0) {
                    NuSoundPlayPri(sfx, lvol, rvol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease, pri);
                } else {
                    NuSoundPlay(sfx, lvol, rvol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease);
                }
            } else {
                pos = *(NUVEC *)&global_camera.mtx._30;
                NuVecAdd(&pos, &pos, (NUVEC *)&global_camera.mtx._20);
                NuSoundPlay3dLoopSfx(&pos, sfx, lvol, rvol, pitch, buzzTimer, rumbleStr, rumbleSustain, rumbleRelease);
            }
        }
    }
    if (!(g_soundInfo[id].fallOff_near != 0.0f || g_soundInfo[id].fallOff_far != 0.0f)) {
        return;
    }
    nusound_fade_start = oldnear;
    nusound_fade_end = oldfar;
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

static void fnAudioAudio(NUFPAR *f) {
    g_audioVersion = NuFParGetFloat(f);
}

void NuSoundStopSFX(void);
void NuSound3SetSFXPitch(int pitch);

/* Audio script command: one sample, "Sample name fname ... {options}" (the parser's words
 * are read until the line ends). Fills the next sound table entry and registers its file
 * in SfxInfo. */
static void fnAudioSample(NUFPAR *f) {
    int i;
    unsigned int hash;
    float pan;
    int pri;
    float v;

    InitSoundInfo(NumSfxInst);
    while (NuFParGetWord(f)) {
        if (NuStrICmp(f->wbuff, "disable") == 0) {
            g_soundInfo[NumSfxInst].disable = 1;
        } else {
            if (NuStrICmp(f->wbuff, "comment") == 0) {
                g_soundInfo[NumSfxInst].comment = 1;
            } else if (NuStrICmp(f->wbuff, "name") == 0) {
                NuFParGetWord(f);
                NuStrNCpy(sfx_name[NumSfxInst], f->wbuff, 32);
                g_soundInfo[NumSfxInst].name = sfx_name[NumSfxInst];
                hash = CRC_ProcessStringIgnoreCase(g_soundInfo[NumSfxInst].name) & 0xff;
                if (g_soundMap[hash] != -1) {
                    g_soundInfo[NumSfxInst].next = g_soundMap[hash];
                    g_soundMap[hash] = NumSfxInst;
                } else {
                    g_soundMap[hash] = NumSfxInst;
                    g_soundInfo[NumSfxInst].next = -1;
                }
            } else {
                if (NuStrICmp(f->wbuff, "fname") == 0) {
                    NuFParGetWord(f);
                    NuStrCat(f->wbuff, ".wav");
                    i = 0;
                    if (!(g_soundInfo[NumSfxInst].disable || g_soundInfo[NumSfxInst].comment)) {
                        for (i = 0; i < NumSfx; i++) {
                            if (NuStrICmp(SfxInfo[i].Filename, f->wbuff) == 0) {
                                g_soundInfo[NumSfxInst].index = i;
                                g_soundInfo[NumSfxInst].fname = SfxInfo[i].Filename;
                                sfx_refcount[i]++;
                                break;
                            }
                        }
                        if (i == NumSfx) {
                            SfxInfo[NumSfx].Filename = sfx_filename[NumSfxNames];
                            SfxInfo[NumSfx].Pitch = 0x75a;
                            SfxInfo[NumSfx].ID = i - SFX_MUSIC_COUNT + 0x1000;
                            SfxInfo[NumSfx].LoopInfo = 0;
                            NuStrNCpy(sfx_filename[NumSfxNames++], f->wbuff, 64);
                            g_soundInfo[NumSfxInst].fname = SfxInfo[NumSfx].Filename;
                            g_soundInfo[NumSfxInst].index = NumSfx;
                            sfx_refcount[NumSfx] = 1;
                            NumSfx++;
                        }
                    } else {
                        g_soundInfo[NumSfxInst].index = -1;
                        for (i = 0; i < NumSfx; i++) {
                            if (NuStrICmp(SfxInfo[i].Filename, f->wbuff) == 0) {
                                g_soundInfo[NumSfxInst].fname = SfxInfo[i].Filename;
                                sfx_refcount[i]++;
                                break;
                            }
                        }
                        if (i == NumSfx) {
                            NuStrNCpy(sfx_filename[NumSfxNames++], f->wbuff, 64);
                            g_soundInfo[NumSfxInst].fname = sfx_filename[NumSfxNames - 1];
                        }
                    }
                } else {
                    if (NuStrICmp(f->wbuff, "pitch") == 0) {
                        g_soundInfo[NumSfxInst].pitch = NuFParGetInt(f);
                    } else {
                        if (NuStrICmp(f->wbuff, "pan") == 0) {
                            pan = NuFParGetFloat(f);
                            g_soundInfo[NumSfxInst].pan = pan < -1.0f ? -1.0f : (pan > 1.0f ? 1.0f : pan);
                        } else {
                            if (NuStrICmp(f->wbuff, "pri") == 0) {
                                pri = NuFParGetInt(f);
                                g_soundInfo[NumSfxInst].priority = pri < -128 ? -128 : (pri > 127 ? 127 : pri);
                            } else {
                                if (NuStrICmp(f->wbuff, "loop") == 0) {
                                    g_soundInfo[NumSfxInst].loop = 1;
                                } else {
                                    if (NuStrICmp(f->wbuff, "pitch_rnd") == 0) {
                                        v = NuFParGetFloat(f);
                                        g_soundInfo[NumSfxInst].pitch_rnd = v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
                                    } else {
                                        if (NuStrICmp(f->wbuff, "volume") == 0) {
                                            pri = NuFParGetInt(f);
                                            g_soundInfo[NumSfxInst].volume = pri < 0 ? 0 : (pri > 0x3fff ? 0x3fff : pri);
                                        } else {
                                            if (NuStrICmp(f->wbuff, "volume_rnd") == 0) {
                                                v = NuFParGetFloat(f);
                                                g_soundInfo[NumSfxInst].volume_rnd = v < -1.0f ? -1.0f : (v > 0.0f ? 0.0f : v);
                                            } else {
                                                if (NuStrICmp(f->wbuff, "near") == 0) {
                                                    v = NuFParGetFloat(f);
                                                    g_soundInfo[NumSfxInst].fallOff_near = v < 0.0f ? 0.0f : (v > 250.0f ? 250.0f : v);
                                                } else {
                                                    if (NuStrICmp(f->wbuff, "far") == 0) {
                                                        v = NuFParGetFloat(f);
                                                        g_soundInfo[NumSfxInst].fallOff_far = v < 0.0f ? 0.0f : (v > 250.0f ? 250.0f : v);
                                                    } else {
                                                        if (NuStrICmp(f->wbuff, "global") == 0) {
                                                            g_soundInfo[NumSfxInst].global = 1;
                                                        } else {
                                                            if (NuStrICmp(f->wbuff, "rumble") == 0) {
                                                                v = NuFParGetFloat(f);
                                                                pri = NuFParGetInt(f);
                                                                g_soundInfo[NumSfxInst].buzzTimer = v < 0.0f ? 0.0f : (v > 5.0f ? 5.0f : v);
                                                                g_soundInfo[NumSfxInst].rumbleStrength =
                                                                    pri < 0 ? 0 : (pri > 255 ? 255 : pri);
                                                                v = NuFParGetFloat(f);
                                                                g_soundInfo[NumSfxInst].rumbleSustain =
                                                                    v < 0.0f ? 0.0f : (v > 5.0f ? 5.0f : v);
                                                                v = NuFParGetFloat(f);
                                                                g_soundInfo[NumSfxInst].rumbleRelease =
                                                                    v < 0.0f ? 0.0f : (v > 5.0f ? 5.0f : v);
                                                            } else {
                                                                if (NuStrICmp(f->wbuff, "fcat") == 0) {
                                                                    pri = NuFParGetInt(f);
                                                                    g_soundInfo[NumSfxInst].category =
                                                                        pri < 0 ? 0 : (pri > 0xffff ? 0xffff : pri);
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    g_soundInfo[NumSfxInst].dirty = 0;
    g_soundInfo[NumSfxInst].revertable = 1;
    NuMemMove(&g_revertSoundInfo[NumSfxInst], &g_soundInfo[NumSfxInst], 0x40);
    NumSfxInst++;
}

/* Starts a new group holding one sample (GroupBuffer_MakeGroup on the PS2). */
static __inline int GroupBuffer_MakeGroup(int sample) {
    if (g_numGroups == 128) {
        return -1;
    }
    if (g_lenGroupBuffer == 512) {
        return -1;
    }
    g_groups[g_numGroups].index = g_lenGroupBuffer;
    g_groups[g_numGroups].num = 1;
    g_soundInfo[sample].group = g_numGroups;
    g_groupBuffer[g_lenGroupBuffer++] = sample;
    g_groups[g_numGroups].seq = 0;
    return g_numGroups++;
}

static __inline void GroupBuffer_AddToGroup(int group, int sample) {
    if (sample != -1 && g_lenGroupBuffer != 512) {
        g_groupBuffer[g_lenGroupBuffer++] = sample;
        g_groups[group].num++;
        g_groups[group].seq = 0;
    }
}

/* Audio script command: a group of sounds, the first word starting the group. */
static void fnAudioGroup(NUFPAR *f) {
    int first = 1;
    int group = -1;
    int id;

    while (NuFParGetWord(f)) {
        id = GetSfxId(f->wbuff);
        if (first) {
            if (id == -1) {
                return;
            }
            group = GroupBuffer_MakeGroup(id);
            first = 0;
        } else {
            id = GetSfxId(f->wbuff);
            GroupBuffer_AddToGroup(group, id);
        }
    }
}

/* The audio script's commands. */
static NUFPCOMJMP audioCom[] = {{"Audio", fnAudioAudio}, {"Sample", fnAudioSample}, {"Group", fnAudioGroup}, {NULL, NULL}};

/* Reads the audio script and registers its samples with the sound system. */
void LoadSfx(char *filename, VARIPTR *ptr, VARIPTR endMem) {
    NUFPAR *f;

    f = NuFParCreate(filename);
    if (f != NULL) {
        NuFParPushCom(f, audioCom);
        while (NuFParGetLine(f)) {
            NuFParGetWord(f);
            if (*f->wbuff != '\0') {
                NuFParInterpretWord(f);
            }
        }
        NuFParDestroy(f);
    }
    SfxInfo[NumSfx].Filename = NULL;
    SfxInfo[NumSfx].Pitch = 0;
    SfxInfo[NumSfx].LoopInfo = 0;
    SfxInfo[NumSfx].ID = -1;
    NuSoundSetSampleTable(SfxInfo, ptr, endMem);
    memset(SfxBits, 0, sizeof(SfxBits));
    if (NOSOUND == 0) {
        NuSoundSetRequestTable(SfxBits, 59);
    }
    NuSoundUpdate();
}

/* Sets up the sound tables: the name hash, the music files, the script, and the global
 * sound bits. */
void InitSfx(VARIPTR *ptr, VARIPTR endMem, char *filename) {
    int i;
    int j;

    ptr->intaddr = (ptr->intaddr + 3) & ~3;
    g_soundMap = ptr->s16;
    ptr->intaddr += 0x200;
    CRC_Init();
    for (i = 0; i < 256; i++) {
        g_soundMap[i] = -1;
    }
    NumSfx = 0;
    NumSfxInst = 0;
    for (i = 0; i < SFX_MUSIC_COUNT; i++) {
        SfxInfo[i] = g_music[i];
        SfxInfo[i].ID = i;
        NuStrCpy(sfx_filename[i], SfxInfo[i].Filename);
        NuStrCat(sfx_filename[i], ".wav");
        SfxInfo[i].Filename = sfx_filename[i];
        NumSfx++;
        NumSfxNames++;
    }
    SfxInfo[i].Filename = NULL;
    SfxInfo[i].Pitch = 0;
    SfxInfo[i].LoopInfo = 0;
    SfxInfo[i].ID = -1;
    LoadSfx(filename, ptr, endMem);
    memset(GlobalSfxBits, 0, sizeof(GlobalSfxBits));
    for (i = 0; i < NumSfxInst; i++) {
        if (g_soundInfo[i].global) {
            j = g_soundInfo[i].index;
            GlobalSfxBits[j >> 4] |= 1 << (j & 15);
        }
    }
    NuMemMove(SfxBits, GlobalSfxBits, sizeof(SfxBits));
}

void PauseGameAudio(int ignored) {
    if (NOSOUND == 0) {
        NuSoundStopSFX();
        NuSound3SetSFXPitch(0);
    }
}

/* Records the music table and counts its entries. */
void RegisterMusic(NUSOUND_FILENAME_INFO *music) {
    int i;

    g_music = music;
    SFX_MUSIC_COUNT = 0;
    if (music != NULL) {
        for (i = 0; music[i].Filename != NULL; i++) {
            SFX_MUSIC_COUNT++;
        }
    }
}

/* Starts a music track on a stereo stream from an offset (name ours; inline on the PS2, in
 * MusicPreSeek and MusicSeekOffset). */
static void PlayAMusicOffset(int stereostream, int sfx, int vol, int paused, float offset) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        NuSoundStopStereoStream(stereostream);
        NuSoundPlayStereoV(NUSOUNDPLAYTOK_STEREOSTREAM, stereostream, NUSOUNDPLAYTOK_SAMPLE, sfx, NUSOUNDPLAYTOK_VOL, vol,
                           NUSOUNDPLAYTOK_STARTOFFSET, offset, paused ? NUSOUNDPLAYTOK_PAUSED : NUSOUNDPLAYTOK_NULL, NUSOUNDPLAYTOK_END);
        NuSoundUpdate();
        Music.CurSeekChan = stereostream;
        Music.CurPlayCnt = 0;
    }
}

/* Starts a music track on one of the two stereo streams. */
void PlayAMusic(int stereostream, int sfx, int vol, int paused) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        NuSoundStopStereoStream(stereostream);
        NuSoundPlayStereoV(NUSOUNDPLAYTOK_STEREOSTREAM, stereostream, NUSOUNDPLAYTOK_SAMPLE, sfx, NUSOUNDPLAYTOK_VOL, vol,
                           paused ? NUSOUNDPLAYTOK_PAUSED : NUSOUNDPLAYTOK_NULL, NUSOUNDPLAYTOK_END);
        NuSoundUpdate();
        Music.CurSeekChan = stereostream;
        Music.CurPlayCnt = 0;
    }
}

int GetCurrentMusicId(void) {
    return Music.CurSfx;
}

int GetOppMusicId(void) {
    return Music.OppSfx;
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

void SetCutVolume(float CutVol) {
    CutVolume = CutVol;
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

/* Loads the next track paused on the idle stream (or, in a cutscene mode, on the current
 * one), once the current one has played long enough. */
void MusicPreSeek(int Sfx) {
    if (NOSOUND == 0 && NOMUSIC == 0 && Sfx >= 0) {
        if (Sfx <= SFX_MUSIC_COUNT - 1 && Music.CurMode == MUSIC_ACTIVE && (Music.CurPreSeek != Sfx || Music.SeekNotDone != 0)) {
            Music.CurPreSeek = Music.OppSfx = Music.AltSfx = Sfx;
            Music.CutSound[Music.CurStream] = 0;
            if (Music.CurPlayCnt >= 0x40) {
                Music.SeekNotDone = 0;
                PlayAMusicOffset(1 - Music.CurStream, Sfx, 0, 1, Music.PreSeekStartPoint);
                Music.PreSeekStartPoint = 0.0f;
            } else {
                Music.SeekNotDone = 1;
            }
        }
        if (Sfx <= SFX_MUSIC_COUNT - 1 &&
            (Music.CurMode == MUSIC_CUT || Music.CurMode == MUSIC_CUTNONE || Music.CurMode == MUSIC_CUTHOLDSOUND) &&
            (Music.CurSfx != Sfx || Music.SeekNotDone != 0)) {
            Music.CurPreSeek = Music.OppSfx = Music.CurSfx = Sfx;
            Music.CurMode = MUSIC_CUT;
            Music.CutSound[Music.CurStream] = 0;
            if (Music.CurPlayCnt >= 0x40) {
                Music.SeekNotDone = 0;
                PlayAMusicOffset(Music.CurStream, Sfx, 0, 1, Music.PreSeekStartPoint);
                Music.CurPlayCnt = 0;
                Music.PreSeekStartPoint = 0.0f;
            } else {
                Music.SeekNotDone = 1;
            }
        }
    }
}

void MusicSeekOffset(int Sfx, float Offset) {
    int vol;
    int stream;

    if (Offset < 0.0f) {
        Offset = Music.PreSeekStartPoint;
    }
    if (Sfx >= 0) {
        if (Sfx <= SFX_MUSIC_COUNT - 1 &&
            (Music.CurMode == MUSIC_CUT || Music.CurMode == MUSIC_CUTNONE || Music.CurMode == MUSIC_CUTHOLDSOUND)) {
            if (Music.CurSfx != Sfx || Music.SeekNotDone != 0) {
                Music.OppSfx = Music.CurSfx = Sfx;
                Music.CurPreSeek = -1;
                Music.CurMode = MUSIC_CUT;
                Music.CutSound[Music.CurStream] = 0;
                if (Music.CurPlayCnt >= 0x40) {
                    Music.SeekNotDone = 0;
                    PlayAMusicOffset(Music.CurStream, Sfx, (int)((float)g_music[Sfx].ID * MusicVolume), 1, Offset);
                    Music.CurPlayCnt = 0;
                    Music.PreSeekStartPoint = 0.0f;
                } else {
                    Music.SeekNotDone = 1;
                }
            }
        } else if (Sfx <= SFX_MUSIC_COUNT - 1) {
            Music.CurPreSeek = Music.OppSfx = Music.CurSfx = Sfx;
            Music.CurMode = MUSIC_ACTIVE;
            Music.SeekNotDone = 0;
            Music.CurPlayCnt = 0;
            Music.CutSound[Music.CurStream] = 0;
            vol = (int)((float)g_music[Sfx].ID * MusicVolume);
            stream = Music.CurStream;
            if (NOSOUND == 0 && NOMUSIC == 0) {
                NuSoundStopStereoStream(stream);
                NuSoundPlayStereoV(NUSOUNDPLAYTOK_STEREOSTREAM, stream, NUSOUNDPLAYTOK_SAMPLE, Sfx, NUSOUNDPLAYTOK_VOL, vol,
                                   NUSOUNDPLAYTOK_STARTOFFSET, Offset, NUSOUNDPLAYTOK_PAUSED, NUSOUNDPLAYTOK_END);
                NuSoundUpdate();
                Music.CurSeekChan = stream;
                Music.CurPlayCnt = 0;
            }
        }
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

/* Stops the music and every sound. */
void SoundKillAll(void) {
    SoundStopMusic();
    NuSoundFlushLoops();
    NuSoundKillAllAudio();
    NuSoundUpdate();
}

int PlayingCutMusic(void) {
    if (Music.CutSound[1 - Music.CurStream]) {
        Music.CutSound[1 - Music.CurStream]--;
        return 0;
    }
    if (NOSOUND == 0 && NOMUSIC == 0) {
        return NuSoundGetStereoStreamStatus(1 - Music.CurStream) != NUSOUNDSTREAMSTATUS_BUSY;
    }
    return 0;
}

/* Forgets the cutscene whose music is playing (any cutscene, if inst is NULL). */
void ClearLinkedCutSceneMusic(instNUGCUTSCENE *inst) {
    if (inst == NULL || inst == Music.CutInst) {
        Music.CutInst = NULL;
    }
}

void SetLinkedCutSceneMusic(instNUGCUTSCENE *inst, int Mode) {
    Music.CutInst = inst;
    if (Music.CurMode == MUSIC_CUT || Music.CurMode == MUSIC_CUTNONE || Music.CurMode == MUSIC_CUTHOLDSOUND) {
        Music.CurMode = Mode == MUSIC_CUTHOLDSOUND ? MUSIC_CUTHOLDSOUND : MUSIC_CUT;
    }
}

/* Starts a cutscene's music paused on the idle stream (or resumes it, if it was pre-seeked).
 */
void PlayCutMusic(int Sfx, int Mode, instNUGCUTSCENE *inst) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        if (Sfx >= 0 && Sfx <= SFX_MUSIC_COUNT - 1) {
            Music.CurPlayCnt = 0;
            Music.OppSfx = Sfx;
            Music.CutSound[1 - Music.CurStream] = 6;
            NuSoundCancelCheckStereo();
            NuSoundPauseStereoStream(Music.CurStream);
            NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[Sfx].ID * CutVolume));
            if (Music.CurPreSeek == Sfx && Music.SeekNotDone == 0 &&
                NuSoundGetStereoStreamStatus(1 - Music.CurStream) != NUSOUNDSTREAMSTATUS_BUSY) {
                NuSoundResumeStereoStream(1 - Music.CurStream);
                NuSoundSetStereoStreamVolume(1 - Music.CurStream, (int)((float)g_music[Sfx].ID * CutVolume));
                NuSoundUpdate();
            } else {
                PlayAMusic(1 - Music.CurStream, Sfx, (int)((float)g_music[Sfx].ID * CutVolume), 0);
            }
            NuGCutSetCutAudioStream(1 - Music.CurStream);
            Music.CurPreSeek = -1;
            Music.SeekNotDone = 0;
            Music.CurVol = 1.0f;
            if (Mode == MUSIC_CUTHOLDSOUND) {
                Music.CurMode = Mode;
            } else {
                Music.CurMode = Music.CurMode != MUSIC_NONE ? MUSIC_CUT : MUSIC_CUTNONE;
            }
            Music.CutInst = inst;
        }
    }
}

void PauseGameMusic(void) {
    if (NOMUSIC == 0 && NOSOUND == 0 && Music.CurMode != MUSIC_CUT && Music.CurMode != MUSIC_CUTNONE &&
        Music.CurMode != MUSIC_CUTHOLDSOUND) {
        NuSoundCancelCheckStereo();
        NuSoundPauseStereoStream(Music.CurStream);
        switch (Music.CurMode) {
            case MUSIC_SWAPFADE:
            case MUSIC_SWAPQUICKFADE:
            case MUSIC_ACTIVEFADE:
            case MUSIC_ACTIVEFADEWAIT:
            case MUSIC_ACTIVEQUICKFADE:
            case MUSIC_ACTIVEQUICKFADEWAIT:
                NuSoundPauseStereoStream(1 - Music.CurStream);
                break;
        }
    }
    Music.UnpaseMusic = 0;
}

/* Resumes the music after PauseGameMusic (waiting a little if it only just started). */
void RestoreGameMusic(void) {
    int mode;

    if ((NOMUSIC == 0 || NOSOUND == 0)) {
        if (Music.CurPlayCnt <= 0x18) {
            Music.UnpaseMusic = 1;
            return;
        }
        if (Music.CurMode != MUSIC_CUT && Music.CurMode != MUSIC_CUTNONE && Music.CurMode != MUSIC_CUTHOLDSOUND) {
            NuSoundResumeStereoStream(Music.CurStream);
            mode = Music.CurMode;
            if (mode >= MUSIC_SWAPFADE && mode <= MUSIC_ACTIVEQUICKFADEWAIT) {
                NuSoundResumeStereoStream(1 - Music.CurStream);
            }
        }
    }
}

void PauseGameCut(void) {
    if (NOMUSIC == 0 && NOSOUND == 0 && (Music.CurMode == MUSIC_CUT || Music.CurMode == MUSIC_CUTHOLDSOUND)) {
        NuSoundCancelCheckStereo();
        NuSoundPauseStereoStream(1 - Music.CurStream);
    }
}

void RestoreGameCut(void) {
    if ((NOMUSIC == 0 || NOSOUND == 0) && (Music.CurMode == MUSIC_CUT || Music.CurMode == MUSIC_CUTHOLDSOUND)) {
        NuSoundResumeStereoStream(1 - Music.CurStream);
    }
}

/* Switches to a new music track: cross-fades (Mode, or starts it directly on MUSIC_INSTANT)
 * to the pre-seeked stream if there is one, otherwise starts it on the idle stream. A bad
 * Sfx fades the music out. */
void PlayMusic(int Sfx, int Mode) {
    if (NOSOUND == 0 && NOMUSIC == 0) {
        if (Sfx >= 0 && Sfx <= SFX_MUSIC_COUNT - 1) {
            Music.OppSfx = Music.CurSfx;
            Music.CurSfx = Sfx;
            Music.CurPlayCnt = 0;
            if (Music.CurMode == MUSIC_NONE || Mode == MUSIC_INSTANT) {
                Music.CutSound[Music.CurStream] = 0;
                if (Music.CurPreSeek == Sfx && Music.CurMode != MUSIC_CUT) {
                    Music.CurStream = 1 - Music.CurStream;
                }
                NuSoundStopStereoStream(1 - Music.CurStream);
                if (Music.CurPreSeek == Sfx && Music.SeekNotDone == 0 &&
                    NuSoundGetStereoStreamStatus(Music.CurStream) != NUSOUNDSTREAMSTATUS_BUSY) {
                    NuSoundResumeStereoStream(Music.CurStream);
                    NuSoundSetStereoStreamVolume(Music.CurStream, (int)(g_music[Sfx].ID * MusicVolume));
                    NuSoundUpdate();
                } else {
                    PlayAMusic(Music.CurStream, Sfx, (int)(g_music[Sfx].ID * MusicVolume), 0);
                }
                Music.CurVol = 1.0f;
                Music.CurMode = MUSIC_ACTIVE;
            } else {
                Music.CurStream = 1 - Music.CurStream;
                Music.CutSound[Music.CurStream] = 0;
                if (Music.CurPreSeek == Sfx && Music.SeekNotDone == 0) {
                    if (Mode == MUSIC_QUICKFADE) {
                        Music.CurMode = MUSIC_ACTIVEQUICKFADE;
                    } else {
                        Music.CurMode = MUSIC_ACTIVEFADE;
                    }
                    NuSoundResumeStereoStream(Music.CurStream);
                    NuSoundSetStereoStreamVolume(Music.CurStream, 0);
                    NuSoundUpdate();
                } else {
                    if (Mode == MUSIC_QUICKFADE) {
                        Music.CurMode = MUSIC_ACTIVEQUICKFADEWAIT;
                    } else {
                        Music.CurMode = MUSIC_ACTIVEFADEWAIT;
                    }
                    PlayAMusic(Music.CurStream, Sfx, 0, 0);
                }
                Music.CurVol = 0.0f;
            }
            Music.CurPreSeek = -1;
            Music.UnpaseMusic = 0;
            Music.SeekNotDone = 0;
        } else {
            Music.CurStream = 1 - Music.CurStream;
            if (Mode == MUSIC_QUICKFADE) {
                Music.CurMode = MUSIC_ACTIVEQUICKFADE;
            } else {
                Music.CurMode = MUSIC_ACTIVEFADE;
            }
            Music.OppSfx = Music.CurSfx;
            Music.CurSfx = Sfx;
            Music.CurVol = 0.0f;
            Music.UnpaseMusic = 0;
        }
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

/* The music state machine, once per frame: fades, stream hand-overs and the pre-seeking
 * of the next track. */
void SoundUpdate(float frametime) {
    if (Music.AltActive == 0 && frametime != 0.0f) {
        switch (Music.CurMode) {
            case MUSIC_ACTIVEFADEWAIT:
            case MUSIC_ACTIVEQUICKFADEWAIT:
                if (NuSoundGetStereoStreamStatus(Music.CurStream) != NUSOUNDSTREAMSTATUS_BUSY) {
                    Music.CurMode = MUSIC_ACTIVEFADE;
                }
                break;
            case MUSIC_SWAPFADE:
            case MUSIC_SWAPQUICKFADE:
            case MUSIC_ACTIVEFADE:
            case MUSIC_ACTIVEQUICKFADE:
                if (Music.CurMode == MUSIC_ACTIVEQUICKFADE || Music.CurMode == MUSIC_SWAPQUICKFADE) {
                    Music.CurVol = frametime + frametime + Music.CurVol;
                } else {
                    Music.CurVol = frametime * 0.2f + Music.CurVol;
                }
                if (Music.CurVol >= 1.0f) {
                    Music.CurVol = 1.0f;
                    if (Music.CurMode == MUSIC_SWAPFADE || Music.CurMode == MUSIC_SWAPQUICKFADE) {
                        NuSoundPauseStereoStream(1 - Music.CurStream);
                    } else {
                        NuSoundStopStereoStream(1 - Music.CurStream);
                    }
                    Music.CurMode = MUSIC_ACTIVE;
                    Music.CurPlayCnt = 0;
                }
                if (Music.CurSfx != -1) {
                    NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[Music.CurSfx].ID * MusicVolume * Music.CurVol));
                }
                if (Music.OppSfx != -1) {
                    NuSoundSetStereoStreamVolume(1 - Music.CurStream,
                                                 (int)((1.0f - Music.CurVol) * (float)g_music[Music.OppSfx].ID * MusicVolume));
                }
                break;
            case MUSIC_CUT:
            case MUSIC_CUTNONE:
            case MUSIC_CUTHOLDSOUND:
                if (Music.CutInst != NULL && Music.CutInst->is_playing) {
                    Music.CutSceneWaitCnt = 0;
                } else {
                    if (Music.CutSceneWaitCnt < 0x40) {
                        Music.CutSceneWaitCnt++;
                    }
                    if (Music.CutSceneWaitCnt > 8 && Music.CurSfx != -1 && Music.CurMode != MUSIC_CUTHOLDSOUND &&
                        NuSoundGetStereoStreamStatus(Music.CurStream) != NUSOUNDSTREAMSTATUS_BUSY && Music.SeekNotDone == 0) {
                        Music.CurVol = 1.0f;
                        Music.CurMode = MUSIC_ACTIVE;
                        NuSoundStopStereoStream(1 - Music.CurStream);
                        NuSoundResumeStereoStream(Music.CurStream);
                        NuSoundSetStereoStreamVolume(Music.CurStream, (int)((float)g_music[Music.CurSfx].ID * MusicVolume));
                        NuSoundUpdate();
                        Music.CurPlayCnt = 0;
                        Music.CurPreSeek = -1;
                    }
                }
                if (NuSoundGetStereoStreamStatus(Music.CurSeekChan) != NUSOUNDSTREAMSTATUS_BUSY) {
                    if (Music.CurPlayCnt < 0x80) {
                        Music.CurPlayCnt++;
                    }
                    if (Music.CurPlayCnt > 0x40 && Music.SeekNotDone != 0) {
                        MusicPreSeek(Music.CurPreSeek);
                        return;
                    }
                }
                break;
            case MUSIC_ACTIVE:
                if (NuSoundGetStereoStreamStatus(Music.CurSeekChan) != NUSOUNDSTREAMSTATUS_BUSY) {
                    if (Music.CurPlayCnt < 0x80) {
                        Music.CurPlayCnt++;
                    }
                    if (Music.CurPlayCnt > 0x40 && Music.SeekNotDone != 0) {
                        MusicPreSeek(Music.CurPreSeek);
                    }
                    if (Music.CurPlayCnt > 0x18 && Music.UnpaseMusic != 0) {
                        RestoreGameMusic();
                        Music.UnpaseMusic = 0;
                    }
                }
                break;
        }
    }
}

/* The music state machine's current mode. */
int MusicState(void) {
    return Music.CurMode;
}

void SetSoundBitsById(int *id, SetSfxBit_Fn *SetFn) {
    int i;
    int num;
    int group;
    int sfx;

    while ((sfx = *id++) != -1) {
        if (sfx >= 0) {
            SetFn(sfx);
            group = g_soundInfo[sfx].group;
            if (group != -1) {
                num = g_groups[group].num;
                for (i = 0; i < num; i++) {
                    SetFn(g_groupBuffer[g_groups[group].index + i]);
                }
            }
        }
    }
}

/* Plays a sound at full volume and normal pitch. */
void PlaySfxById(int id, NUVEC *pos) {
    PlaySfxByIdEx(id, pos, 1.0f, 1.0f);
}

void PlaySfxByIdAndSetVolume(int id, NUVEC *pos, float volume) {
    PlaySfxByIdEx(id, pos, volume, 1.0f);
}

void PlaySfxByIdAndSetVolumeAndPitch(int id, NUVEC *pos, float volume, float pitch) {
    PlaySfxByIdEx(id, pos, volume, pitch);
}

/* Plays a sound by name, if there is one. */
void PlaySfx(char *name, NUVEC *pos) {
    int id = GetSfxId(name);

    if (id != -1) {
        PlaySfxByIdEx(id, pos, 1.0f, 1.0f);
    }
}
