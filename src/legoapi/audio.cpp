// from saga-pc src/legoapi/audio.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/audio.h"
#include "legoapi/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/levels.h"
#include "legoapi/obstacles.h"
#include "legoapi/surfaces.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/levels.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/nusound3/nusound.h"
}

typedef struct repeat_sfx_entry_s {
    i16 sfx_id;
    char state;
    char play_count;
    float start_delay;
    float repeat_delay;
    NUVEC *position;
} REPEAT_SFX_ENTRY;

/* What a cut scene's music leads to: the first member is its track. */
typedef struct cutmusic_s {
    i16 track;
    i16 quiet_id;
    i16 action_id;
    i16 ambient_id;
    i16 action;
    int *flag;
} CUTMUSIC;

extern "C" {
    extern float FRAMETIME;
    extern REPEAT_SFX_ENTRY RepeatSfxQueue[32];
    extern int RepeatSfxQueueHead;
    extern u16 g_unk0066b450[];
    extern unsigned char g_unk00643a36;
    extern float nusound_fade_start;
    extern float nusound_fade_end;
    extern signed char AutoLoadGame;
    extern int g_unk00661be0;
    extern i16 g_unk00641c98[];
    extern struct GameObject_s *Player[];
    void NuSoundSetReverb(int reverb);
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);
}

static ACTIONPAIR *ActionPairTab = NULL;
static AMBIENTPAIR *AmbientPairTab = NULL;

/* The music, by address: their names are not known. */
extern "C" {
    extern CUTMUSIC g_unk0064f3a8[];
    extern CUTMUSIC *g_unk0066b6d4;
    extern int g_unk0066b444;
    extern int g_unk0064f388;
    extern int g_unk0064f390;
    extern int g_unk0064f394;
    extern int g_unk0064f398;
    extern int g_unk0064f39c;
    extern int g_unk0064f3a0;
    extern int g_unk0066b6e8;
    extern int g_unk0066b6ec;
    extern int g_unk0066b6f0;
    extern int g_unk03700434;
    extern int g_unk03700438;
    extern float g_unk0370043c;
    extern int g_unk03700440;
    extern int g_unk03700448;
    extern int g_unk0370044c;
    extern int g_unk03700450;
    extern int g_unk03700454;
    extern int g_unk03700458;
    extern int g_unk0370045c;
    extern int g_unk03700460;
    extern int g_unk03700464;
    extern int g_unk03700468;
    extern int g_unk0370046c;
    extern int MusicOnFlag;
    extern int CurrentMusicPair_Quiet;
    extern float g_unk0066b6f4;
    extern AIAREA *LevArea[];
    extern TIMER LevelTimer;
    extern int CUTSTOPGAME;
    extern int DoubleScore;

    int SarlaccPitDiscoActive(void);
    void ResetPreSeek(void);
    void SetPreSeekStartPoint(float offset);
}

extern "C" float ChatterWait = 0.0f;
extern "C" int LastChatterSfx = -1;

extern "C" void ChatterSfx(GAMEOBJECT *object, char *name, float wait) {
    if (ChatterWait <= 0.0f && qrand() < 0x400) {
        if (!object->dead && object->player.character_context == -1) {
            int sfx = GetSfxId(name);
            if (sfx != LastChatterSfx || !(wait > 0.0f)) {
                PlaySfxById(sfx, &object->collision_position);
                ChatterWait = 2.0f * (qrand() * (1.0f / 65535.0f)) + 3.0f;
                LastChatterSfx = sfx;
            } else {
                ChatterWait = wait;
                LastChatterSfx = -1;
            }
        }
    }
}

extern "C" void LevChatterSfx(char *name, NUVEC *position) {
    if (ChatterWait <= 0.0f && qrand() < 0x400) {
        PlaySfx(name, position);
        ChatterWait = 2.0f * (qrand() * (1.0f / 65535.0f)) + 3.0f;
    }
}

extern "C" void ResetRepeatSfx(void) {
    int i;
    memset(RepeatSfxQueue, 0, sizeof(RepeatSfxQueue));
    RepeatSfxQueueHead = 0;
    for (i = 0; i < 32; ++i) {
        RepeatSfxQueue[0].sfx_id = -1;
    }
}

extern "C" void PlayRepeatSfx(char *name, int sfx_id, float start_delay, char play_count, float repeat_delay, NUVEC *position) {
    if (play_count == 1 && start_delay == 0.0f) {
        if (sfx_id != -1) {
            PlaySfxById(sfx_id, position);
        } else {
            PlaySfx(name, position);
        }
        return;
    }

    if (start_delay > 0.0f) {
        RepeatSfxQueue[RepeatSfxQueueHead].state = 1;
    } else {
        RepeatSfxQueue[RepeatSfxQueueHead].state = 2;
    }

    if (sfx_id == -1) {
        sfx_id = GetSfxId(name);
    }
    RepeatSfxQueue[RepeatSfxQueueHead].sfx_id = (i16)sfx_id;
    RepeatSfxQueue[RepeatSfxQueueHead].start_delay = start_delay;
    RepeatSfxQueue[RepeatSfxQueueHead].play_count = play_count;
    RepeatSfxQueue[RepeatSfxQueueHead].repeat_delay = repeat_delay;
    RepeatSfxQueue[RepeatSfxQueueHead].position = position;
    RepeatSfxQueueHead = (RepeatSfxQueueHead + 1) & 0x1f;
}

extern "C" void UpdateRepeatSfx(void) {
    REPEAT_SFX_ENTRY *entry = RepeatSfxQueue;
    int i;
    for (i = 0; i < 32; ++i, ++entry) {
        switch (entry->state) {
            case 1:
                if (entry->start_delay > 0.0f) {
                    entry->start_delay -= FRAMETIME;
                } else {
                    entry->state = 2;
                }
                break;
            case 3:
                if (entry->start_delay > 0.0f) {
                    entry->start_delay -= FRAMETIME;
                } else {
                    entry->state = 2;
                }
                break;
            case 2:
                PlaySfxById(entry->sfx_id, entry->position);
                --entry->play_count;
                if (entry->play_count > 0) {
                    entry->state = 3;
                    entry->start_delay = entry->repeat_delay;
                } else {
                    memset(entry, 0, sizeof(REPEAT_SFX_ENTRY));
                    entry->state = 0;
                }
                break;
        }
    }
}

extern "C" void PlayJumpSfx(GAMEOBJECT *object, int type) {
    unsigned int flags = object->character_data->model_flags;
    if (flags & 0x40) {
        return;
    }
    if (flags & 8) {
        switch (type) {
            case 0:
                PlaySfx("Jp_OQ_Jump", &object->lower_position);
                break;
            case 1:
                PlaySfx("Jp_OQ_DJump", &object->lower_position);
                break;
            case 3:
                PlaySfx("JumpLunge", &object->lower_position);
                break;
            case 4:
                PlaySfx("JumpSlam", &object->lower_position);
                break;
            case 2:
                PlaySfx("Jp_OQ_BackF", &object->lower_position);
                break;
        }
    } else {
        PlaySfx("Jp_Ami_Jump", &object->position);
    }
}

extern "C" void PlayLandSfx(GAMEOBJECT *object, int type) {
    if (type == 1) {
        if (object->id != 0xbd) {
            if (object->character_data->model_flags & 8) {
                PlaySfx("JediLunge", &object->collision_position);
            }
            return;
        }
    } else if (type == 2) {
        PlaySfx("JediSlam", &object->collision_position);
        return;
    } else if (type == 3) {
        PlaySfx("Grv_GrievAngryJump", &object->collision_position);
        return;
    }
    if (!object->in_water && !object->water_intersects) {
        if (object->character_data->model_flags & 0x10) {
            PlaySfx((char *)(WORLD->current_level->flags & 0x80 ? "FS_DLandM" : "FS_DLandS"), &object->lower_position);
        } else if (type == 0) {
            PlaySfx((char *)(WORLD->current_level->flags & 0x80 ? "FS_JLandM" : "FS_JLandS"), &object->lower_position);
        }
    }
}

extern "C" void PlayFootStepSfx(GAMEOBJECT *object) {
    int on_platform;
    int sfx;
    int metal;
    if (object->terrain_platform_id != -1 || object->supporting_platform_id != -1 ||
        (object->floor_surface != -1 && (TerSurface[object->floor_surface].flags & TERSURFACE_REFLECTIVE))) {
        on_platform = 1;
    } else {
        on_platform = 0;
    }
    if (object->character_data->game_character->sfx_footstep != -1) {
        sfx = object->character_data->game_character->sfx_footstep;
    } else if ((WORLD->area_index == 10 || WORLD->level_idx == 0x80) && !on_platform) {
        sfx = GetSfxId("fs_ice");
    } else if (WORLD->area_index == 12 && !on_platform && (WORLD->level_idx != 0x5f || object->floor_surface != 0x14) &&
               WORLD->level_idx != 0x62 && (WORLD->level_idx != 0x63 || (GameCam->sock != 1 && GameCam->sock != 4))) {
        sfx = GetSfxId("fs_swamp");
    } else if (WORLD->level_idx == 0x7d && object->floor_surface == 0x18) {
        sfx = GetSfxId("fs_ice");
    } else if ((WORLD->area_index == 3 || WORLD->area_index == 4 || WORLD->area_index == 0x12) && object->floor_surface == 0x14) {
        sfx = GetSfxId("FS_JWalkM");
    } else {
        metal = WORLD->current_level->flags & 0x80;
        if (!object->in_water && !object->water_intersects) {
            if (object->id == 0x5f) {
                sfx = GetSfxId("FS_PWalkM");
            } else if (object->id == 0xd || object->id == 0xa0 || object->id == 0xe1) {
                sfx = GetSfxId("Kas_Walker_FS");
            } else if (object->character_data->model_flags & 0x10) {
                sfx = GetSfxId((char *)(metal ? "FS_DWalkM" : "FS_DWalkS"));
            } else {
                sfx = GetSfxId((char *)(metal ? "FS_JWalkM" : "FS_JWalkS"));
            }
        } else {
            sfx = GetSfxId("FS_WaterWade");
        }
    }
    if (WORLD->level_idx == 0xb0 && object->player_index == -1) {
        PlaySfxByIdAndSetVolume(sfx, &object->lower_position, 0.5f);
    } else {
        PlaySfxById(sfx, &object->lower_position);
    }
    if (object->id == 0x7a) {
        GameCam_Judder(GameCam, -0.25f, 0, &object->collision_position);
        NewRumbleAllPlayers(0.6f, 0.0f, 0);
    } else if (object->id == 0x2a && (object->flags_1fc & 0x80)) {
        GameCam_NewShake(GameCam, 0.5f, 0.5f, 1.0f);
        NewRumbleAllPlayers(0.5f, 0.0f, 0);
    }
}

extern "C" void PlayDieSfx(GAMEOBJECT *object) {
    NUVEC *position = &object->collision_position;
    if (object->character_data->game_character->sfx_die != -1) {
        PlaySfxById(object->character_data->game_character->sfx_die, position);
    } else if (object->character_data->model_flags & 0x2000) {
        PlaySfx("Explode1", position);
    } else if (object->character_data->model_flags & 0x4000000) {
        PlaySfx("exp_thermalDet", position);
    } else if (object->character_data->model_flags & 0x10) {
        PlaySfx("DroidDie01", position);
    } else {
        PlaySfx("FallApart01", position);
    }
    if (object->id == 0xb && g_unk00643a36) {
        PlaySfx("C3_Death", position);
    }
}

extern "C" void PlayGruntSfx(GAMEOBJECT *object) {
    if (object->flags_ef4 & 0x100) {
        PlaySfx("Leia_grunt", &object->collision_position);
    } else if (object->character_data->game_character->variant == 0) {
        PlaySfx("STroop_Grunt", &object->collision_position);
    } else if (object->id == 0xc2 || object->id == 0xda || object->id == 0x11) {
        PlaySfx("ctr_ewok_grunt", &object->collision_position);
    } else if (object->id == 0xb || object->id == 0x43) {
        PlaySfx("ChewyPush", &object->collision_position);
    } else {
        PlaySfx("Rebel_grunt", &object->collision_position);
    }
}

extern "C" void PlayBoltHitSfx(BOLT *bolt) {
    if (bolt->type_id != 0xe && bolt->type_id != 0x1b && bolt->type_id != 0x1c) {
        if (bolt->type_id != 0x18 && bolt->type_id != 0x19 && bolt->type_id != 0x1a) {
            PlaySfx("BlastHit", &bolt->position);
        } else {
            PlaySfx("imp_impacts", &bolt->position);
        }
    } else {
        PlaySfx("imp_proton_torp", &bolt->position);
    }
}

extern "C" void ResetLevelSfx(WORLDINFO *world) {
    int i;
    for (i = 0; i < 64; ++i) {
        world->level_sfx[i].id = -1;
    }
    world->level_sfx_count = 0;
}

extern "C" void AddLevelSfx(WORLDINFO *world, NUVEC *position, char *name, int sfx_id) {
    int i;
    if (sfx_id == -1 && name != NULL) {
        sfx_id = GetSfxId(name);
    }
    if (sfx_id == -1) {
        return;
    }
    for (i = 0; i < world->level_sfx_count; ++i) {
        if (world->level_sfx[i].id == sfx_id) {
            break;
        }
    }
    if (i < world->level_sfx_count) {
        if (world->level_sfx[i].references < 0xff) {
            ++world->level_sfx[i].references;
        }
    } else if (world->level_sfx_count < 64) {
        if (position != NULL) {
            world->level_sfx[world->level_sfx_count].position = *position;
        } else {
            world->level_sfx[world->level_sfx_count].position = nuvec_zero;
        }
        world->level_sfx[world->level_sfx_count].id = (i16)sfx_id;
        world->level_sfx[world->level_sfx_count].references = 1;
        ++world->level_sfx_count;
    }
}

extern "C" void SetSpecialSfxBits(int *ids, int *count, WORLDINFO *world) {
    int i;
    if (world == NULL || world->special_sfx_event_count <= 0) {
        return;
    }
    for (i = 0; i < world->special_sfx_event_count; ++i) {
        int id = world->special_sfx_events[i].sfx_id;
        if (id != -1) {
            ids[(*count)++] = id;
        }
    }
}

extern "C" void UpdateLevelSfx(void) {
    SfxBitsRestore(g_unk0066b450);
    NuSoundSetReverb(0);
    if (!Paused) {
        switch (WORLD->level_idx) {
            case 0x58:
                if (GameCam->sock == 4) {
                    NuSoundSetReverb(1);
                }
                break;
            case 0x45:
            case 0x62:
                NuSoundSetReverb(1);
                break;
        }
    }
}

extern "C" int ActionFromQuiet(int quiet_index) {
    int i;
    if (quiet_index != -1) {
        for (i = 0; ActionPairTab[i].quiet_id != -1; ++i) {
            if (ActionPairTab[i].quiet_id == quiet_index) {
                return ActionPairTab[i].action_id;
            }
        }
    }
    return -1;
}

extern "C" int AmbientFromQuiet(int quiet_index) {
    int i;
    if (quiet_index != -1) {
        for (i = 0; AmbientPairTab[i].quiet_id != -1; ++i) {
            if (AmbientPairTab[i].quiet_id == quiet_index) {
                return AmbientPairTab[i].ambient_id;
            }
        }
    }
    return -1;
}

extern "C" int GetMusicIndex(char *name, NUSOUND_FILENAME_INFO *files, int count) {
    int i;
    if (files != NULL && count != 0) {
        for (i = 0; (count > 0 && i < count) || (count < 0 && files[i].Filename != NULL); ++i) {
            if (NuStrIStr(files[i].Filename, name) != NULL) {
                return i;
            }
        }
    }
    return -1;
}

static void SetMusicTrack(NUFPAR *parser, NUSOUND_FILENAME_INFO *info, char **buffer, char *path, char *suffix, int id) {
    char name[256];
    info->Filename = *buffer;
    NuStrCpy(name, path);
    NuStrCat(name, parser->wbuff);
    NuStrCat(name, suffix);
    NuStrCpy(*buffer, name);
    *buffer += NuStrLen(name) + 1;
    info->ID = 0;
    info->Pitch = 0xeb3;
    info->LoopInfo = id;
    info->ID = 0x3fff;
    info->endoffset = 0;
}

extern "C" NUSOUND_FILENAME_INFO *ConfigureMusic(char *file, VARIPTR *buffer, VARIPTR *buffer_end) {
    NUSOUND_FILENAME_INFO files[512];
    ACTIONPAIR action_pairs[128];
    AMBIENTPAIR ambient_pairs[128];
    NUSOUND_FILENAME_INFO *info;
    NUSOUND_FILENAME_INFO *result;
    ACTIONPAIR *action;
    AMBIENTPAIR *ambient;
    char *names = (char *)buffer->voidptr;
    int file_count = 0;
    int action_count = 0;
    int ambient_count = 0;
    int quiet;
    int other;
    NUFPAR *parser;
    ActionPairTab = NULL;
    AmbientPairTab = NULL;
    if (NOSOUND || NOMUSIC) {
        return NULL;
    }
    parser = NuFParCreate(file);
    if (parser != NULL) {
        info = files;
        ambient = ambient_pairs;
        action = action_pairs;
        while (NuFParGetLine(parser)) {
            NuFParGetWord(parser);
            if (parser->wbuff[0] == 0) {
                continue;
            }
            if (NuStrICmp(parser->wbuff, "music") == 0) {
                if (NuFParGetWord(parser)) {
                    SetMusicTrack(parser, info, &names, "audio\\_music\\", "_L", 0);
                    ++info;
                    SetMusicTrack(parser, info, &names, "audio\\_music\\", "_R", 0);
                    ++info;
                    file_count += 2;
                }
            } else if (NuStrICmp(parser->wbuff, "cutscene") == 0) {
                if (NuFParGetWord(parser)) {
                    SetMusicTrack(parser, info, &names, "audio\\_cutscenes\\", "_L", 1);
                    ++info;
                    SetMusicTrack(parser, info, &names, "audio\\_cutscenes\\", "_R", 1);
                    ++info;
                    file_count += 2;
                }
            } else if (NuStrICmp(parser->wbuff, "quiactpair") == 0) {
                if (NuFParGetWord(parser) && (quiet = GetMusicIndex(parser->wbuff, files, file_count)) != -1 && NuFParGetWord(parser) &&
                    (other = GetMusicIndex(parser->wbuff, files, file_count)) != -1) {
                    action->quiet_id = (i16)quiet;
                    action->action_id = (i16)other;
                    action->offset_count = 0;
                    while (NuFParGetWord(parser)) {
                        action->offsets[action->offset_count] = NuAToF(parser->wbuff);
                        if (++action->offset_count >= 5) {
                            break;
                        }
                    }
                    if (action->offset_count == 0) {
                        action->offset_count = 1;
                        action->offsets[0] = 0.0f;
                    }
                    ++action;
                    ++action_count;
                }
            } else if (NuStrICmp(parser->wbuff, "quiambpair") == 0) {
                if (NuFParGetWord(parser) && (quiet = GetMusicIndex(parser->wbuff, files, file_count)) != -1 && NuFParGetWord(parser) &&
                    (other = GetMusicIndex(parser->wbuff, files, file_count)) != -1) {
                    ambient->quiet_id = (i16)quiet;
                    ambient->ambient_id = (i16)other;
                    ++ambient;
                    ++ambient_count;
                }
            }
        }
        NuFParDestroy(parser);
        buffer->intaddr = ((int)names + 3) & ~3;
        result = (NUSOUND_FILENAME_INFO *)buffer->voidptr;
        if (file_count > 0) {
            memcpy(result, files, file_count * sizeof(NUSOUND_FILENAME_INFO));
        }
        result[file_count].Filename = NULL;
        buffer->voidptr = &result[file_count + 1];
        ActionPairTab = (ACTIONPAIR *)buffer->voidptr;
        if (action_count > 0) {
            memcpy(ActionPairTab, action_pairs, action_count * sizeof(ACTIONPAIR));
        }
        ActionPairTab[action_count].quiet_id = -1;
        buffer->voidptr = &ActionPairTab[action_count + 1];
        AmbientPairTab = (AMBIENTPAIR *)buffer->voidptr;
        if (ambient_count > 0) {
            memcpy(AmbientPairTab, ambient_pairs, ambient_count * sizeof(AMBIENTPAIR));
        }
        AmbientPairTab[ambient_count].quiet_id = -1;
        buffer->voidptr = &AmbientPairTab[ambient_count + 1];
        return result;
    }
    buffer->intaddr = (buffer->intaddr + 3) & ~3;
    result = (NUSOUND_FILENAME_INFO *)buffer->voidptr;
    result->Filename = NULL;
    buffer->voidptr = result + 1;
    ActionPairTab = (ACTIONPAIR *)buffer->voidptr;
    ActionPairTab->quiet_id = -1;
    buffer->voidptr = ActionPairTab + 1;
    AmbientPairTab = (AMBIENTPAIR *)buffer->voidptr;
    AmbientPairTab->quiet_id = -1;
    buffer->voidptr = AmbientPairTab + 1;
    return result;
}

/* Whether the players are where the level has its other music. */
int CheckMusicOther(void) {
    NUVEC position;
    SOCKPOSITION sock;
    if (AveragePlayerPos(&position, &sock)) {
        switch (WORLD->level_idx) {
            case LEVEL_MAP:
                if (WORLD->level_idx == LEVEL_MAP && (sock.sock_index < 0 || sock.sock_index > 3)) {
                    return 1;
                }
                break;
            case 0x17:
                if (sock.sock_index == 3) {
                    return 1;
                }
                break;
            case 0x36:
                if (DeathStarShieldDown()) {
                    g_unk0066b6f0 = 30;
                    return 1;
                }
                if (g_unk0066b6f0 > 0) {
                    --g_unk0066b6f0;
                    return 1;
                }
                break;
            case 0x58:
                if (GameCam->sock == 4) {
                    return 1;
                }
                break;
            case 0x87:
                if (SarlaccPitDiscoActive()) {
                    return 1;
                }
                break;
        }
    }
    return 0;
}

int CheckMusicSwapInstant(void) {
    NUVEC position;
    SOCKPOSITION sock;
    if (AveragePlayerPos(&position, &sock)) {
        if (sock.sock_index == 6) {
            return 0;
        }
        if (sock.sock_index == 7 || sock.sock_index == 8) {
            return 1;
        }
    }
    return -1;
}

int FUN_004c48f0(void) {
    int i;
    int j;
    int other;
    if (MusicState() != 11 && MusicState() != 12) {
        if (Game.options_save.music_enabled) {
            if (g_unk0066b6d4) {
                other = 1 - g_unk0066b6d4->action;
                if (other) {
                    if (g_unk0066b6d4->action_id != -1) {
                        MusicPreSeek(g_unk0066b6d4->action_id);
                    }
                } else {
                    if (g_unk0066b6d4->quiet_id != -1) {
                        MusicPreSeek(g_unk0066b6d4->quiet_id);
                    }
                }
                if (g_unk0066b6d4->flag) {
                    *g_unk0066b6d4->flag = 1;
                }
            } else if (g_unk03700450 && g_unk0064f3a0 != -1) {
                if (g_unk0066b444 != -1) {
                    if (GetCurrentMusicId() == ActionPairTab[g_unk0066b444].quiet_id) {
                        g_unk0370043c = 1.0f;
                        g_unk03700434 = g_unk03700468 = 0;
                        ResetPreSeek();
                        MusicPreSeek(ActionPairTab[g_unk0066b444].action_id);
                    } else if (GetCurrentMusicId() == ActionPairTab[g_unk0066b444].action_id) {
                        g_unk0370043c = 1.0f;
                        g_unk03700434 = g_unk03700468 = 1;
                        ResetPreSeek();
                        MusicPreSeek(ActionPairTab[g_unk0066b444].quiet_id);
                    }
                }
                g_unk03700464 = 1;
            }
        } else if (g_unk0066b6d4 && g_unk0066b6d4->flag) {
            *g_unk0066b6d4->flag = 1;
        }
        g_unk0066b6d4 = NULL;
        g_unk03700450 = 0;
        g_unk03700458 = 1;
        return 0;
    }
    if (g_unk03700458) {
        g_unk03700458 = 0;
        g_unk03700450 = 1;
        g_unk0066b6d4 = NULL;
        for (i = 0; g_unk0064f3a8[i].track != -1; ++i) {
            if (g_unk0064f3a8[i].track == GetOppMusicId()) {
                g_unk0066b6d4 = &g_unk0064f3a8[i];
                ResetPreSeek();
                if (Game.options_save.music_enabled) {
                    if (g_unk0064f3a8[i].action) {
                        MusicPreSeek(g_unk0064f3a8[i].action_id);
                    } else {
                        MusicPreSeek(g_unk0064f3a8[i].quiet_id);
                    }
                } else {
                    MusicPreSeek(g_unk0064f3a8[i].ambient_id);
                }
                if (g_unk0064f3a8[i].quiet_id != -1) {
                    for (j = 0; ActionPairTab[j].quiet_id != -1 && ActionPairTab[j].quiet_id != g_unk0064f3a8[i].quiet_id; ++j) {
                    }
                    if (ActionPairTab[j].quiet_id == g_unk0064f3a8[i].quiet_id) {
                        g_unk0064f3a0 = ActionPairTab[j].action_id;
                        g_unk03700434 = g_unk03700468 = g_unk0064f3a8[i].action;
                        g_unk0370043c = 5.0f;
                        g_unk03700464 = 1;
                        g_unk03700438 = 1;
                        g_unk0066b444 = j;
                        return 1;
                    }
                }
                g_unk0064f3a0 = -1;
                return 1;
            }
        }
    }
    return 1;
}

extern "C" void PlayMusicPair(int track) {
    int action;
    int ambient;
    int quiet_id;
    MusicOnFlag = Game.options_save.music_enabled;
    g_unk0064f390 = -1;
    g_unk0064f394 = -1;
    g_unk0064f398 = -1;
    g_unk0066b444 = -1;
    g_unk0064f39c = -1;
    action = 0;
    while (ActionPairTab[action].quiet_id != -1) {
        if (ActionPairTab[action].quiet_id == track || ActionPairTab[action].action_id == track) {
            break;
        }
        ++action;
    }
    quiet_id = ActionPairTab[action].quiet_id;
    ambient = 0;
    if (quiet_id == -1) {
        while (AmbientPairTab[ambient].quiet_id != -1) {
            if (AmbientPairTab[ambient].quiet_id == track) {
                break;
            }
            ++ambient;
        }
        g_unk0064f390 = track;
        g_unk0064f394 = track;
    } else {
        while (AmbientPairTab[ambient].quiet_id != -1) {
            if (AmbientPairTab[ambient].quiet_id == ActionPairTab[action].quiet_id ||
                AmbientPairTab[ambient].quiet_id == ActionPairTab[action].action_id) {
                break;
            }
            ++ambient;
        }
        g_unk0064f390 = ActionPairTab[action].quiet_id;
        g_unk0064f394 = ActionPairTab[action].action_id;
    }
    if (AmbientPairTab[ambient].quiet_id != -1) {
        g_unk0064f398 = AmbientPairTab[ambient].ambient_id;
    }
    if (AmbientPairTab[ambient].quiet_id == track && track != -1) {
        g_unk0064f39c = ambient;
        if (!MusicOnFlag) {
            if (MusicState() != 11 && MusicState() != 12 && MusicState() != 13) {
                PlayMusic(AmbientPairTab[ambient].ambient_id, 1);
            } else {
                MusicPreSeek(AmbientPairTab[ambient].ambient_id);
            }
            if (ActionPairTab[action].quiet_id == track || ActionPairTab[action].action_id == track) {
                g_unk0066b444 = action;
                if (ActionPairTab[action].quiet_id == track) {
                    g_unk03700434 = 0;
                    g_unk03700440 = 0;
                } else {
                    g_unk03700440 = 1;
                    g_unk03700434 = 1;
                }
                g_unk0064f3a0 = ActionPairTab[action].action_id;
                g_unk03700450 = 0;
                g_unk0370043c = 1.0f;
                g_unk03700464 = 1;
                g_unk03700438 = 1;
            }
            return;
        }
    }
    g_unk03700458 = 1;
    if (MusicState() != 11 && MusicState() != 12 && MusicState() != 13) {
        if (track != -1) {
            PlayMusic(track, 1);
        }
        if ((ActionPairTab[action].quiet_id == track || ActionPairTab[action].action_id == track) && track != -1) {
            g_unk0066b444 = action;
            ResetPreSeek();
            SetPreSeekStartPoint(0.0f);
            if (ActionPairTab[action].quiet_id == track) {
                g_unk03700434 = 0;
                g_unk03700440 = 0;
                MusicPreSeek(ActionPairTab[action].action_id);
            } else {
                g_unk03700440 = 1;
                g_unk03700434 = 1;
                MusicPreSeek(ActionPairTab[action].quiet_id);
            }
            g_unk0064f3a0 = ActionPairTab[action].action_id;
            g_unk03700450 = 0;
            g_unk0370043c = 1.0f;
            g_unk03700464 = 1;
            g_unk03700438 = 1;
        } else {
            g_unk0064f3a0 = -1;
        }
    } else {
        if (track != -1) {
            MusicPreSeek(track);
        }
        if ((ActionPairTab[action].quiet_id == track || ActionPairTab[action].action_id == track) && track != -1) {
            g_unk0066b444 = action;
            if (ActionPairTab[action].quiet_id == track) {
                g_unk03700434 = 0;
                g_unk03700440 = 0;
            } else {
                g_unk03700440 = 1;
                g_unk03700434 = 1;
            }
            g_unk0064f3a0 = ActionPairTab[action].action_id;
            g_unk03700450 = 0;
            g_unk0370043c = 1.0f;
            g_unk03700464 = 1;
            g_unk03700438 = 1;
        }
    }
}

extern "C" void MusicClearAll(void) {
    g_unk0370043c = 0.0f;
    g_unk03700434 = 0;
    g_unk03700468 = 0;
    g_unk0064f3a0 = -1;
    g_unk03700464 = 0;
    g_unk03700438 = 0;
    g_unk0066b6e8 = 0;
    g_unk03700458 = 0;
    g_unk03700450 = 0;
    MusicOnFlag = 1;
    g_unk03700440 = 0;
    CurrentMusicPair_Quiet = -1;
}

extern "C" void SfxCheckMusicOnOff(void) {
    if (MusicOnFlag != Game.options_save.music_enabled) {
        ResetPreSeek();
        if (Game.options_save.music_enabled) {
            if ((g_unk03700468 || g_unk0064f390 == -1) && g_unk0064f394 != -1) {
                MusicSeekOffset(g_unk0064f394, 0.0f);
                MusicPreSeek(g_unk0064f390);
            } else {
                MusicSeekOffset(g_unk0064f390, 0.0f);
                MusicPreSeek(g_unk0064f394);
            }
        } else {
            MusicSeekOffset(g_unk0064f398, 0.0f);
        }
        MusicOnFlag = Game.options_save.music_enabled;
        g_unk03700434 = g_unk03700468;
        g_unk0370043c = 1.0f;
        g_unk03700464 = 1;
        g_unk03700438 = 1;
        g_unk03700450 = 0;
    }
}

extern "C" void NewAreaMusicChanges(void) {
    g_unk0066b6ec = 0;
}

extern "C" void EngineNoiseCode(GAMEOBJECT *object) {
    PLAYERCHARACTERCONFIG *character = object->character_data->game_character;
    int sfx = character->sfx_engine;
    float target;
    float volume;
    float pitch;
    if (sfx == -1) {
        return;
    }
    target = 0.0f;
    if (object->player.character_context != 0x18) {
        if (object->flags_1fc & 0x80) {
            target = NuFabs(object->player.speed_boost);
        } else {
            target = object->velocity_magnitude / character->run_speed;
        }
        if (target > 1.0f) {
            target = 1.0f;
        }
    }
    object->player.engine_level = SeekLinearF(object->player.engine_level, target, FRAMETIME * 0.5f);
    volume = object->player.engine_level * 0.5f;
    volume += 0.5f;
    if (!(object->flags_1fc & 0x80)) {
        volume *= 0.6f;
    }
    pitch = 0.05f * (object->object_id * (1.0f / 63.0f)) - 0.025f + (object->player.engine_level * 0.4f + 0.6f);
    pitch *= 0.03f * (qrand() * (1.0f / 65535.0f)) + 0.985f;
    PlaySfxByIdAndSetVolumeAndPitch(sfx, &object->collision_position, volume, pitch);
}

extern "C" void SetSoundFadeDist(void) {
    if (WORLD == NULL) {
        return;
    }
    Game.options_save.sound_volume = 8;
    Game.options_save.music_volume = 6;
    if (WORLD->level_idx == 0x24) {
        nusound_fade_start = 5.0f;
        nusound_fade_end = 50.0f;
    } else if (WORLD->area_index == 4) {
        nusound_fade_start = 3.0f;
        nusound_fade_end = 15.0f;
    } else if (WORLD->area_index == 0x12) {
        nusound_fade_start = 3.0f;
        nusound_fade_end = 20.0f;
    } else if (WORLD->level_idx == 0x86) {
        nusound_fade_start = 7.5f;
        nusound_fade_end = 20.0f;
    } else if (WORLD->level_idx == 0x88) {
        nusound_fade_start = 7.5f;
        nusound_fade_end = 55.0f;
    } else if (WORLD->level_idx == 0x90) {
        nusound_fade_start = 4.0f;
        nusound_fade_end = 12.0f;
    } else if (WORLD->level_idx == 0x91) {
        nusound_fade_start = 15.0f;
        nusound_fade_end = 45.0f;
    } else if (WORLD->level_idx == 0x92) {
        nusound_fade_start = 15.0f;
        nusound_fade_end = 45.0f;
    } else if (WORLD->level_idx == 0x93) {
        nusound_fade_start = 3.0f;
        nusound_fade_end = 12.0f;
    } else if (WORLD->area_index == 0xb) {
        nusound_fade_start = 25.0f;
        nusound_fade_end = 150.0f;
        Game.options_save.sound_volume = 7;
        Game.options_save.music_volume = 7;
    } else if (WORLD->area_index == 0x17) {
        nusound_fade_start = 50.0f;
        nusound_fade_end = 200.0f;
    } else if (VehicleArea) {
        nusound_fade_start = 10.0f;
        nusound_fade_end = 80.0f;
    } else if (WORLD->area_index == 0x14) {
        nusound_fade_start = 15.0f;
        nusound_fade_end = 50.0f;
    } else {
        nusound_fade_start = 2.0f;
        nusound_fade_end = 15.0f;
    }
    if (WORLD->current_level->flags & 0x40) {
        Game.options_save.music_volume = 4;
    }
    GameSetSoundVolume(&Game.options_save);
    GameSetMusicVolume(&Game.options_save);
}

int FUN_004c54f0(void) {
    if (WORLD->current_level->music_other_index != WORLD->current_level->music_index) {
        if (g_unk03700460) {
            if (GetCurrentMusicId() != WORLD->current_level->music_other_index && GetCurrentMusicId() != g_unk0370045c &&
                GetCurrentMusicId() != g_unk0370044c) {
                if (Game.options_save.music_enabled) {
                    if (WORLD->current_level->music_other_index != g_unk0370045c && g_unk0370045c != -1) {
                        PlayMusicPair(WORLD->current_level->music_other_index);
                    } else {
                        PlayMusic(WORLD->current_level->music_other_index, 1);
                    }
                } else {
                    PlayMusic(g_unk0370044c, 1);
                }
            }
        } else {
            if (GetCurrentMusicId() != WORLD->current_level->music_index && GetCurrentMusicId() != g_unk0370046c &&
                GetCurrentMusicId() != g_unk03700454) {
                if (Game.options_save.music_enabled) {
                    if (WORLD->current_level->music_index != g_unk0370046c && g_unk0370046c != -1) {
                        PlayMusicPair(WORLD->current_level->music_index);
                    } else {
                        PlayMusic(WORLD->current_level->music_index, 1);
                    }
                } else {
                    PlayMusic(g_unk03700454, 1);
                }
            }
        }
    }
    return 0;
}

extern "C" void GamePlayMusic(int only_changes) {
    int was_other = g_unk03700460;
    g_unk0064f388 = CurrentMusicPair_Quiet;
    g_unk03700460 = 0;
    if (NOSOUND) {
        return;
    }
    if (!only_changes && WORLD->level_idx == 0xb1 && !AutoLoadGame) {
        PlaySfx("WipeScreen", NULL);
        NuSoundUpdate();
        return;
    }
    if (NOMUSIC || (SuperStory && (WORLD->current_level->flags & 0x60)) || (GAMEDEMO && WORLD->level_idx == 0xb3)) {
        return;
    }
    g_unk03700460 = CheckMusicOther();
    if (only_changes && g_unk03700460 == was_other) {
        return;
    }
    if (g_unk03700460 && WORLD->current_level->music_other_index != -1) {
        CurrentMusicPair_Quiet = WORLD->current_level->music_other_index;
    } else if (WORLD->level_idx == 0xb2) {
        CurrentMusicPair_Quiet = g_unk00641c98[g_unk00661be0];
    } else if (WORLD->current_level->music_index != -1) {
        CurrentMusicPair_Quiet = WORLD->current_level->music_index;
    } else if (WORLD->area != NULL && g_unk03700448 != -1) {
        CurrentMusicPair_Quiet = g_unk03700448;
    } else {
        CurrentMusicPair_Quiet = -1;
    }
    if (CurrentMusicPair_Quiet != -1 && CurrentMusicPair_Quiet != g_unk0064f388) {
        PlayMusicPair(CurrentMusicPair_Quiet);
    }
}

extern "C" void ProcessMusicChanges(void) {
    NUVEC position;
    SOCKPOSITION sock;
    int boulder;
    int swap;
    switch (WORLD->level_idx) {
        case 2:
            if (AveragePlayerPos(&position, &sock) && sock.sock_index == 10) {
                boulder = 1;
                break;
            }
            g_unk0066b6f4 = 0.0f;
        default:
            boulder = 0;
            break;
    }
    g_unk03700460 = CheckMusicOther();
    if (FUN_004c54f0()) {
        if (g_unk0064f3a0 < 0) {
            return;
        }
    } else {
        if (FUN_004c48f0() || g_unk0064f3a0 == -1) {
            return;
        }
        if (WORLD->current_level->music_index == -1) {
            g_unk03700468 = 0;
        } else if (DoubleScore) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0x8c && (swap = CheckMusicSwapInstant()) != -1) {
            g_unk03700468 = swap;
        } else if (WORLD->level_idx == 0x80) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0xac) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0x24) {
            g_unk03700468 = 1;
        } else if (Player[0] && (Player[0]->ai_packet.opponent ||
                                 (Player[0]->ai_packet.nearest_opponent && !Player[0]->ai_packet.nearest_opponent->dead &&
                                  Player[0]->ai_packet.nearest_opponent_range < 3.0f))) {
            g_unk03700468 = 1;
        } else if (Player[1] && (Player[1]->ai_packet.opponent ||
                                 (Player[1]->ai_packet.nearest_opponent && !Player[1]->ai_packet.nearest_opponent->dead &&
                                  Player[1]->ai_packet.nearest_opponent_range < 3.0f))) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0x69 || WORLD->level_idx == 0x86 || WORLD->level_idx == 0x88) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0x17 && LevArea[0] && (LevArea[0]->checks & ((u64)1 << Player[0]->ai_packet.apiobj->objid)) &&
                   LevAIMessage[0] && LevAIMessage[0]->val < 4.0f) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 2 && boulder && LevGizObst[0] && !Obstacle_AtStart(LevGizObst[0])) {
            if (!Paused) {
                g_unk0066b6f4 += FRAMETIME;
            }
            if (g_unk0066b6f4 >= 1.65f) {
                g_unk03700468 = 1;
            } else {
                g_unk03700468 = 0;
            }
        } else if (WORLD->level_idx == 0x86 && LevelTimer.time_elapsed < 10.0f) {
            g_unk03700468 = 1;
        } else if (WORLD->level_idx == 0x87 && SarlaccPitDiscoActive()) {
            g_unk03700468 = 1;
        } else {
            g_unk03700468 = 0;
        }
    }
    if (g_unk03700468 && WORLD->level_idx == 0xb0 && GameCam->sock_position.sock_index >= 0 && GameCam->sock_position.sock_index <= 3) {
        g_unk03700468 = 0;
    }
    if (!g_unk03700468 && g_unk03700440) {
        g_unk03700468 = 1;
    } else {
        g_unk03700440 = 0;
    }
    if (MusicOnFlag && !CUTSTOPGAME) {
        if (g_unk0370043c > 0.0f) {
            if (!Paused) {
                g_unk0370043c -= FRAMETIME;
            }
        } else if (Game.options_save.music_enabled) {
            if (g_unk03700434 != g_unk03700468 && !MusicSeeking()) {
                SwapMusic(g_unk03700468 ? (boulder ? 1 : 3) : 2);
                g_unk03700434 = g_unk03700468;
                if (g_unk03700468) {
                    g_unk03700464 = 0;
                    g_unk0370043c = 6.0f;
                }
            } else if (!g_unk03700434 && MusicState() == 4 && !MusicSeeking() && !g_unk03700464 && g_unk0066b444 != -1) {
                g_unk03700464 = 1;
                ResetPreSeek();
                SetPreSeekStartPoint(ActionPairTab[g_unk0066b444].offsets[g_unk03700438]);
                MusicPreSeek(g_unk0064f3a0);
                g_unk03700438 = (g_unk03700438 + 1) % ActionPairTab[g_unk0066b444].offset_count;
            }
        }
    }
}
