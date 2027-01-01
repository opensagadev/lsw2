// from saga-pc src/legoapi/audio.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/audio.h"
#include "legoapi/audio.h"
#include "legoapi/bolts.h"
#include "legoapi/characters.h"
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
#include "legogame/missions.h"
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
    void Move_BEAST(struct GameObject_s *object);
    int AveragePlayerPos(NUVEC *position, SOCKPOSITION *sock);
}

extern PLAYERCHARACTERCONFIG g_unk037135c0[];

/* Adds the sound of this name to a list of numbers of sounds. */
#define ADD_SFX(name)                                                                                                                      \
    id = GetSfxId(name);                                                                                                                   \
    if (id != -1) {                                                                                                                        \
        sfx_ids[sfx_count++] = id;                                                                                                         \
    }

static ACTIONPAIR *ActionPairTab = NULL;
static AMBIENTPAIR *AmbientPairTab = NULL;
static int CurrentMusicPair_Quiet = -1;
static int g_unk0064f388 = -1;
int g_unk0064f390 = -1;
int g_unk0064f394 = -1;
int g_unk0064f398 = -1;
static int g_unk0064f39c = -1;
static int g_unk0064f3a0 = -1;
int MusicOnFlag = 1;
static int g_unk0066b444 = 0;
static CUTMUSIC *g_unk0066b6d4 = NULL;
static int g_unk0066b6e8 = 0;
static int g_unk0066b6ec = 0;
static int g_unk0066b6f0 = 0;
static float g_unk0066b6f4 = 0.0f;
/* What follows the music of a cut scene: this game has none. */
static CUTMUSIC g_unk0064f3a8[] = {{-1, -1, -1, -1, -1, NULL}};
/* Nothing in the game reads it. */
int g_unk0064f3b8 = 11;

/* The music, by address: their names are not known. */
extern "C" {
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
    if (object->character_data->game_character->sfx_die != -1) {
        PlaySfxById(object->character_data->game_character->sfx_die, &object->collision_position);
    } else if (object->character_data->model_flags & 0x2000) {
        PlaySfx("Explode1", &object->collision_position);
    } else if (object->character_data->model_flags & 0x4000000) {
        PlaySfx("exp_thermalDet", &object->collision_position);
    } else if (object->character_data->model_flags & 0x10) {
        PlaySfx("DroidDie01", &object->collision_position);
    } else {
        PlaySfx("FallApart01", &object->collision_position);
    }
    if (object->id == 0xb && g_unk00643a36) {
        PlaySfx("C3_Death", &object->collision_position);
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

extern "C" void SetLevelSfxBits(WORLDINFO *world) {
    int i;
    int id;
    int found;
    i16 model;
    CHARACTERDATA *character;
    PLAYERCHARACTERCONFIG *game_character;
    CHARACTER_EFFECT_CONFIG *effect;
    int sfx_ids[1024];
    int sfx_count = 0;

    for (i = 0; i < world->level_sfx_count; ++i) {
        sfx_ids[sfx_count++] = world->level_sfx[i].id;
    }
    if (world->spinner_count > 0) {
        ADD_SFX("fly_paddle_rotate_lp");
        ADD_SFX("fly_paddle_stuck");
    }
    if (world->teleport_count > 0) {
        ADD_SFX("env_door_flap");
    }
    if (world->grabber != NULL) {
        if (world->level_idx == 0x70) {
            ADD_SFX("CarbonFreezeCraneLp");
            ADD_SFX("CarbonFreezeCrane");
        } else if (world->level_idx == 0x7e) {
            ADD_SFX("env_hover_box_lp");
        } else {
            ADD_SFX("env_crane_mvt_lp");
        }
        ADD_SFX("env_crane_in");
        ADD_SFX("env_grabber_down");
        ADD_SFX("env_grabber_pickup");
        ADD_SFX("env_grabber_up");
        ADD_SFX("Explode2");
        if (world->level_idx == 0x6b) {
            ADD_SFX("imp_C3PO_magnet");
            ADD_SFX("imp_C3PO_magnet_drop");
        }
    }
    if (world->obstacle_buffer != NULL) {
        for (i = 0; i < world->obstacle_count; ++i) {
            if (world->obstacles[i]->flags & 0x800) {
                ADD_SFX("HatOn");
                break;
            }
        }
    }
    if (world->area != NULL && (world->area->flags & 1)) {
        ADD_SFX("XWing_Torpedo");
        ADD_SFX("imp_proton_torp");
        ADD_SFX("XWing_LoopDeLoop");
    } else {
        ADD_SFX("Char_Slide_Lp");
        if (world->push_block_count > 0) {
            ADD_SFX("Block_Shove");
            ADD_SFX("Block_Push_Lp");
        }
        ADD_SFX("exp_thermalDet");
        ADD_SFX("imp_thermalDet_attach");
        if (world->area_index == 20) {
            ADD_SFX("XWing_LoopDeLoop");
        }
    }
    if (world->level_idx == 0xb3 || (world->current_level->flags & 0x40)) {
        ADD_SFX("StatusAward");
        ADD_SFX("Status_GoldBarDec");
        ADD_SFX("TrueJedi_100pc");
        ADD_SFX("TrueJedi_NOT");
        ADD_SFX("MK-Panel");
        ADD_SFX("Char_Icon_App");
        ADD_SFX("Char_Icon_Slide");
        ADD_SFX("LegoClicks");
        ADD_SFX("Shop_BuyCheat");
        ADD_SFX("Explode1");
        ADD_SFX("Jp_Ana_Jump");
        ADD_SFX("PickupCoin");
    } else if (world->area != NULL && (world->area->flags & 4)) {
        ADD_SFX("Victory");
        ADD_SFX("exp_debris");
    } else {
        switch (world->level_idx) {
            case 0x0b:
                ADD_SFX("env_shower_lp");
                break;
            case 0x0c:
                ADD_SFX("greenlighton");
                ADD_SFX("env_suckerspit_3PO");
                ADD_SFX("env_suckerspit_gonk");
                ADD_SFX("conveyorlp");
                break;
            case 0x14:
                ADD_SFX("env_jacuzzi_lp");
                break;
            case 0x16:
                ADD_SFX("Droid_BeamLp");
                ADD_SFX("FField");
                ADD_SFX("FFieldOff");
                ADD_SFX("SwPPad");
                break;
            case 0x21:
                ADD_SFX("env_tractorbeam_off");
                ADD_SFX("env_tractorbeam_lp");
                break;
            case 0x22:
                ADD_SFX("ffield");
                break;
            case 0x24:
                ADD_SFX("Turret_PitchLp");
                ADD_SFX("Turret_YawLp");
                ADD_SFX("Turbo_Fire");
                break;
            case 0x28:
            case 0x2b:
                ADD_SFX("Dianoga_Groan");
                ADD_SFX("Dianoga_Roar");
                break;
            case 0x29:
                ADD_SFX("SqueakWash");
                break;
            case 0x4d:
                ADD_SFX("ThermalDet_Beep");
                /* fall through */
            case 0x4f:
                ADD_SFX("env_padLight_on");
                break;
            case 0x56:
                ADD_SFX("exp_asteroid");
                break;
            case 0x70:
                ADD_SFX("Env_Steam_Lp");
                break;
            case 0x69:
                ADD_SFX("env_steam_lp");
                ADD_SFX("Env_ctrl_desk_on");
                break;
            case 0x6b:
                ADD_SFX("env_steam_lp");
                break;
            case 0x9b:
                ADD_SFX("ForceLightningLp");
                break;
            case 0x7d:
            case 0x7e:
            case 0x7f:
                ADD_SFX("SwDisco");
                break;
            case 0x80:
                ADD_SFX("exp_minecart");
                break;
            case 0x87:
                ADD_SFX("env_curtain_lp");
                break;
            case 0x88:
                ADD_SFX("FField");
                ADD_SFX("FFieldOff");
                ADD_SFX("imp_c3po_magnet_drop");
                ADD_SFX("env_magnet_on");
                break;
            case 0x91:
                ADD_SFX("waterfall");
                ADD_SFX("drd_r2_mvt_water_lp");
                /* fall through */
            case 0x90:
                ADD_SFX("env_lantern_lp");
                break;
            case 0x2a:
            case 0x33:
            case 0x34:
            case 0x35:
            case 0x36:
            case 0x8c:
            case 0x93:
            case 0x99:
                ADD_SFX("FField");
                ADD_SFX("FFieldOff");
                break;
            case 0xa4:
                ADD_SFX("env_block_light_on");
                ADD_SFX("env_padlight_on");
                break;
            case 0xb0:
                ADD_SFX("Shop_BuyCheat");
                ADD_SFX("Shop_NotEnufMuny");
                ADD_SFX("ui_ZoomIn");
                ADD_SFX("ui_ZoomOut");
                ADD_SFX("ui_hover_lp");
                break;
            case 0xb2:
                ADD_SFX("StatusAward");
                break;
        }
    }
    if (MissionMode != 0) {
        ADD_SFX("Victory");
    }
    if (world->area_index == 10 || world->area_index == 18) {
        ADD_SFX("fs_ice");
    } else if (world->area_index == 12) {
        ADD_SFX("fs_swamp");
    }
    if (apicharsys->loaded_model_count > 0 && (world->current_level->flags & 2) && VehicleArea == 0) {
        ADD_SFX("Leia_Grunt");
        ADD_SFX("Rebel_Grunt");
    }
    for (i = 0; i < apicharsys->character_count; ++i) {
        model = apicharsys->playermodelids[i];
        if (model != -1 && apicharsys->models[model].area) {
            int j;

            character = &CDataList[i];
            game_character = character->game_character;
            if (game_character->sfx_die != -1) {
                sfx_ids[sfx_count++] = game_character->sfx_die;
            }
            if (game_character->sfx_hurt != -1) {
                sfx_ids[sfx_count++] = game_character->sfx_hurt;
            }
            if (game_character->sfx_engine != -1) {
                sfx_ids[sfx_count++] = game_character->sfx_engine;
            }
            if (game_character->sfx_shoot != -1) {
                sfx_ids[sfx_count++] = game_character->sfx_shoot;
            }
            if (game_character->sfx_footstep != -1) {
                sfx_ids[sfx_count++] = game_character->sfx_footstep;
            }
            for (j = 0; j < 6; ++j) {
                if (game_character->sfx_misc[j] == -1) {
                    break;
                }
                sfx_ids[sfx_count++] = game_character->sfx_misc[j];
            }
            if (character->model_flags & CHARACTER_MODEL_ASTROMECH) {
                ADD_SFX("drd_r2_scope_up");
                ADD_SFX("drd_r2_scope_down");
                ADD_SFX("drd_r2_mvt_water_lp");
            }
            if (game_character->flags & CHARACTER_GAME_CAN_DRAG_BOMBS) {
                ADD_SFX("TowCable_Fire");
                ADD_SFX("TowCable_Latch");
                ADD_SFX("TowCable_Detach");
                ADD_SFX("TowCable_Snap");
            }
            if (character->model_flags & CHARACTER_MODEL_VEHICLE) {
                if (game_character->collect_index != -1) {
                    ADD_SFX("XWing_Torpedo");
                    ADD_SFX("env_tractorbeam_lp");
                }
                if (!(character->model_flags & CHARACTER_MODEL_MINIKIT) && i != 10) {
                    ADD_SFX("Explode1");
                }
            }
            if (i == 11) {
                ADD_SFX("C3_Hurt");
                ADD_SFX("C3_Death");
            }
            if (character->move_fn == Move_BEAST) {
                ADD_SFX("Lego_Poo");
                ADD_SFX("Lego_PLOP");
                ADD_SFX("FliesLp");
            }
            if (game_character->variant == CHARVARIANT_STORMTROOPER || i == 11 || i == 67) {
                ADD_SFX("STroop_Grunt");
            } else if (i == 194 || i == 218 || i == 17) {
                ADD_SFX("ctr_ewok_grunt");
            }
            if (game_character->variant == CHARVARIANT_TIE) {
                ADD_SFX("veh_tie_by");
                ADD_SFX("Tie_Spins");
            }
            if (i == 218 || i == 17) {
                ADD_SFX("wpn_bomb_drop");
                ADD_SFX("exp_bomb");
            }
            if (game_character->flags & CHARACTER_GAME_LIGHTNING) {
                ADD_SFX("ForceLightningLp");
            } else if (game_character->flags & CHARACTER_GAME_CHOKE) {
                ADD_SFX("ForceChokeCrunch");
            } else if (character->model_flags & CHARACTER_MODEL_JEDI) {
                ADD_SFX("ForceMindTrick");
            }
            if (game_character->variant == CHARVARIANT_LUKE && (character->model_flags & CHARACTER_MODEL_JEDI) &&
                apicharsys->playermodelids[97] != -1) {
                ADD_SFX("ForceChokeCrunch");
            }
            effect = character->effects;
            if (effect != NULL) {
                while (effect->character_id != -1) {
                    if (effect->sound_id != -1 &&
                        (effect->action_id != 101 || g_unk037135c0[effect->character_id].variant != CHARVARIANT_STORMTROOPER ||
                         WORLD->level_idx == 0x29)) {
                        sfx_ids[sfx_count++] = effect->sound_id;
                    }
                    ++effect;
                }
            }
            if ((character->model_flags & CHARACTER_MODEL_PROTOCOL) || i == 192 || i == 220) {
                ADD_SFX("TC14_VLA");
                ADD_SFX("TC14_VLN");
            }
            if ((character->model_flags & CHARACTER_MODEL_ASTROMECH) || i == 192 || i == 220) {
                ADD_SFX("R2D2_VLA");
            }
        }
    }
    found = 0;
    if (world->current_level->flags & 0x800) {
        found = 1;
    } else {
        i = 16;
        while (!found && i <= 20) {
            if (world->double_score_splines[i - 16] != NULL) {
                found = 1;
            } else {
                ++i;
            }
        }
    }
    if (found) {
        ADD_SFX("ui_DoubleScoreEntry");
        ADD_SFX("ui_DoubleScoreText");
    }
    SetSpecialSfxBits(sfx_ids, &sfx_count, world);
    sfx_ids[sfx_count] = -1;
    if (sfx_count > 0) {
        SetSoundBitsById(sfx_ids, SetSfxBit_On);
    }
    SfxBitsStore(g_unk0066b450);
    SfxBitMaskTable(g_unk0066b450, world->sfx_remove.bits);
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
        for (i = 0; (count > 0 && i < count) || (count < 0 && files->Filename != NULL); ++files, ++i) {
            if (NuStrIStr(files->Filename, name) != NULL) {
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
    int file_count;
    int action_count;
    int ambient_count;
    int i;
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
        file_count = 0;
        action = action_pairs;
        action_count = 0;
        ambient = ambient_pairs;
        ambient_count = 0;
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
                    while (action->offset_count < 5 && NuFParGetWord(parser)) {
                        action->offsets[action->offset_count] = NuAToF(parser->wbuff);
                        ++action->offset_count;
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
        for (i = 0; i < file_count; ++i) {
            result[i] = files[i];
        }
        result[i].Filename = NULL;
        buffer->voidptr = &result[i + 1];
        ActionPairTab = (ACTIONPAIR *)buffer->voidptr;
        for (i = 0; i < action_count; ++i) {
            ActionPairTab[i] = action_pairs[i];
        }
        ActionPairTab[i].quiet_id = -1;
        buffer->voidptr = &ActionPairTab[i + 1];
        AmbientPairTab = (AMBIENTPAIR *)buffer->voidptr;
        for (i = 0; i < ambient_count; ++i) {
            AmbientPairTab[i] = ambient_pairs[i];
        }
        AmbientPairTab[i].quiet_id = -1;
        buffer->voidptr = &AmbientPairTab[i + 1];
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
        g_unk03700450 = 0;
        g_unk0066b6d4 = NULL;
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
                    g_unk0064f3a0 = -1;
                } else {
                    g_unk0064f3a0 = -1;
                }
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
