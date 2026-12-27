// from saga-pc src/legogame/legoapi_status.cpp
extern "C" {
#include "gameapi/effects/objects/part.h"
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/areas.h"
#include "legoapi/characters.h"
#include "legoapi/cheats.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gamepads.h"
#include "legoapi/lighting.h"
#include "legoapi/minikits.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/collection.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/gizmopickup.h"
#include "legogame/hint.h"
#include "legogame/hub.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/players.h"
#include "legogame/status.h"
#include "nu2api/nucore/nupad.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
}

#include <stdio.h>
#include <string.h>
#include "nu2api/numath/vumtx.h"

#define SUPER_BONUS_AREA 0x1b

/* A piece of the mini kit as it was drawn, for the parts that it falls into. */
typedef struct STATUS_MINIKIT_DRAW_CACHE {
    NUMTX matrix;         /* 0x00 */
    MINIKIT_PIECE *piece; /* 0x40 */
    int active;           /* 0x44 */
} STATUS_MINIKIT_DRAW_CACHE;

extern NUVEC PanelLightingColours[3];
extern NUVEC PanelLightingDirections[3];
extern NUVEC PanelLightingAmbient;
extern PLAYERCHARACTERCONFIG g_unk037135c0[];
extern int g_unk0066b3c8;
int FUN_00476c00(int level);
extern struct HWND__ *pc_hwnd;

typedef struct ICONPOSITION_s {
    float x;
    float y;
} ICONPOSITION;

extern ICONPOSITION g_unk03724000[];
extern float STATSPOS2Y;
extern float PANEL_SCOREX;
extern float PANEL_SCORESCALE;

extern "C" {
    extern float g_unk00641bbc;
    extern float g_unk00641bd4;
    extern int g_unk0064c9dc; /* the colour of the texts */
    extern int g_unk0064c9e0;
    extern int g_unk0066a8c8;
    void DrawCollection(COLLECT *collect, float x, float y, float size, struct APICHARACTERMODELLIST_s *list, float alpha, int not_loaded);
    extern int hub_from_superstory;
    extern int hub_from_mission;
    extern int hub_startoutsidebonusdoor_area;
    extern int AreaRedBrick;
    extern i16 g_unk03706680[];
    extern int g_unk0066a890;
    extern int g_unk0066a8c0;
    extern int g_unk0066a33c;
    extern int g_unk0066b3c4;
    extern int g_unk0066b3e0;
    extern int g_unk00661be0;
    extern int grab_screen_image;
    extern COLLECT g_unk00641b98; /* the characters without the vehicles */
    extern COLLECT g_unk00641ba4; /* and the vehicles */
    extern HINT *Hint;
    extern float HintAlpha;
    void NuSoundStopRumble(void);
    extern int GOLDBRICKPOINTS;
    extern int g_unk0370fd0c;
    extern int new_level_from_menu;
    extern int DAT_006c9578;
    extern int BonusScore[2];
    extern float Fade;
    int TriggerAutoSave(void);
    void CollectDemoCharacters(void);
    __declspec(dllimport) int __stdcall SendMessageA(struct HWND__ *window, unsigned int message, unsigned int wparam, int lparam);
}

static float g_unk0064f5c0 = 6.0f;
static float g_unk0064f5c4 = 0.5f;
static float g_unk0064f5c8 = 0.025f;
static float g_unk0064f5cc = 0.6f;
static float jibberlen = 0.1f;
static float slidetime = 0.25f;
static float g_unk0064f5d8 = 0.4f; /* how long a piece takes */
static float g_unk0064f5dc = 1.75f;
static float g_unk0064f5e0 = 0.7f;
static float g_unk0064f5e4 = 0.5f;
static float g_unk0064f5e8 = 0.5f;
static float g_unk0064f5ec = 0.8f;
static float g_unk0064f5f0 = 0.3f;
static float g_unk0064f5f4 = 0.333f;
static float g_unk0064f5f8 = 0.15f;
static float g_unk0064f5fc = 1.1f;
static float g_unk0064f600 = -0.6f;
static float g_unk0064f604 = 1.4f;
static float g_unk0064f608 = -0.5f;
static float g_unk0064f60c = -0.3f;
static float g_unk0064f610 = 0.5f;
static float g_unk0064f614 = 1.2f;
static float g_unk0064f618 = -0.1f;
static float g_unk0064f61c = 0.3f;
static float g_unk0064f620 = 2.0f;
static float g_unk0064f624 = 0.8f;
static float g_unk0064f628 = -0.2f;
static float g_unk0064f62c = 0.715f;
static float g_unk0064f630 = -0.666f;
static float g_unk0064f634 = 0.6f;
static float g_unk0064f638 = 5.0f; /* where the bar makes its next sound */
static float g_unk0064f63c = 0.1f;
static float g_unk0064f640 = -0.1f;
static float g_unk0064f644 = 0.7f;
static float g_unk0064f648 = 0.7f;
static float StatusTimeStepY = -0.2f;
static float StatusMiniKitDirectionOffset = 0.035f;
static float StatusPromptSingleY = 0.125f;
static float StatusPromptHintY = 0.39f;
static float StatusPromptStepY = -0.2f;
static float StatusBonusTimeY = -0.5f;

static i16 StatusNewCharacterIds[8];
static unsigned char g_unk0066b940[28]; /* by phase: it was shown */
static float g_unk0066b95c;
static int DrawGoldBrick_Phase;
static STATUS_MINIKIT_DRAW_CACHE StatusMiniKitDrawCache[10];
static int StatusDrawPlayerIcons;
static int DrawGoldBrick_Stage;
static int status_prompt;
static float g_unk0066bd60;
static float g_unk0066bd64;
static int StatusDemoOption;
static float g_unk0066bd6c;
static float g_unk0066bd70;
static int g_unk0066bd74;
static int g_unk0066bd78;
static int StatusNewMinikitCount;
static int currentminikit;
static float slideseek;
static RTLDATA StatusMiniKitPartLighting;

extern "C" {

    /* The phase's gold brick is drawn with the step that it is in. */
    static void SetDrawGoldBrick(STATUSPACKET *packet) {
        if (packet->gold_brick[packet->phase] != 0) {
            DrawGoldBrick_Stage = packet->phases[packet->phase];
            DrawGoldBrick_Phase = packet->step;
        }
    }

    void NewStatusRumbleBuzz(int player, float amount, float buzz, int priority) {
        int i;

        for (i = 0; i < 2; ++i) {
            if (StatusPacket.player_active[i] != 0 && (player == -1 || player == i)) {
                if (amount > 0.0f &&
                    (StatusPacket.rumble[i].amount <= 0.0f ||
                     amount > StatusPacket.rumble[i].intensity * (StatusPacket.rumble[i].amount / StatusPacket.rumble[i].decay_duration))) {
                    StatusPacket.rumble[i].intensity = amount;
                    StatusPacket.rumble[i].decay_duration = amount;
                    StatusPacket.rumble[i].amount = amount;
                }
                if (buzz > StatusPacket.rumble[i].duration) {
                    StatusPacket.rumble[i].duration = buzz;
                }
                if (priority > 0 && ++priority > StatusPacket.rumble[i].active) {
                    StatusPacket.rumble[i].active = priority;
                }
            }
        }
    }

    void StatusRumbleUpdate(void) {
        int motor;
        RUMBLE_PACKET_RESOURCE *rumble = StatusPacket.rumble;
        int i;

        for (i = 0; i < 2; ++i, ++rumble) {
            UpdateRumble(rumble);
            if ((&Game.options_save.rumble_1)[i] != 0 && StatusPacket.player_active[i] != 0) {
                if (rumble->amount > 0.0f) {
                    motor = ((rumble->amount * rumble->intensity) * 255.0f) / rumble->decay_duration;
                } else {
                    motor = 0;
                }
                NuPadSetMotors(GamePad[i].bound_pad, rumble->duration > 0.0f || rumble->active > 0, motor);
            } else {
                NuPadSetMotors(GamePad[i].bound_pad, 0, 0);
            }
        }
    }

    /* Shows the next one of the packet's phases. */
    static void NextStatusPhase(STATUSPACKET *packet) {
        g_unk0066b940[packet->phases[packet->phase]] = 1;
        ++packet->phase;
        packet->unknown_93 = 0;
        packet->step = 0;
        packet->phase_time = 0.0f;
        packet->phase_duration = 0.0f;
        status_prompt = 0;
        if (packet->phases[packet->phase] == STATUS_STAGE_SAVE || packet->phases[packet->phase] == STATUS_STAGE_EXIT) {
            ResetRumble(&packet->rumble[0]);
            ResetRumble(&packet->rumble[1]);
        }
        if (packet->phases[packet->phase] == STATUS_STAGE_SAVE) {
            ReCalculateCompletionPoints();
        }
    }

    static __inline void AddStatusStage(int stage, int gold_brick) {
        StatusPacket.phases[StatusPacket.phase_count] = stage;
        StatusPacket.gold_brick[StatusPacket.phase_count] = gold_brick;
        ++StatusPacket.phase_count;
    }

    static __inline void StartStatusStages(void) {
        StatusPacket.phases[StatusPacket.phase_count] = -1;
        StatusPacket.phase = -1;
        NextStatusPhase(&StatusPacket);
    }

    /* Adds up what the players did in the area and lists what the screen shows of it. */
    void MakeStatusPacket(int area, int unknown) {
        AREA_SAVE *save;
        EPISODESAVE *episode_save;
        i16 *character;
        i64 reward;
        int episode_complete;
        int gold_brick;
        int messages;
        int characters;
        int id;
        int i;
        int j;

        StatusNewMinikitCount = 0;
        currentminikit = 0;
        memset(&StatusPacket, 0, sizeof(StatusPacket));
        StatusPacket.unknown_9c = unknown;
        memset(g_unk0066b940, 0, sizeof(g_unk0066b940));
        ResetRumble(&StatusPacket.rumble[0]);
        ResetRumble(&StatusPacket.rumble[1]);
        CoinTotalScale = 1.0f;
        hub_startoutsidebonusdoor_area = -1;
        messages = 0;
        for (i = 0; i < 2; ++i) {
            if (Player[i] != NULL) {
                StatusPacket.player_models[i] = Player[i]->id;
                StatusPacket.player_active[i] = (Player[i]->flags_1fc_word >> 7) & 1;
                if (Player[i]->player.coin_packet != NULL) {
                    StatusPacket.coins_remaining[i] = Player[i]->player.coin_packet->coins;
                } else {
                    StatusPacket.coins_remaining[i] = 0;
                }
                ++StatusPacket.player_count;
            } else {
                StatusPacket.player_models[i] = -1;
            }
        }
        if (StatusPacket.player_count == 2) {
            StatusPacket.phase_count = 0;
            StatusPacket.super_story = SuperStory;
            StatusPacket.free_play = FreePlay;
            StatusPacket.unknown_a7 = 0;
            StatusPacket.mission_state = MissionMode;
            StatusPacket.area_id = area;
            StatusPacket.bonus = 0;
            StatusPacket.super_bonus = 0;
            if (StatusPacket.area_id != -1) {
                StatusPacket.area = &AData[StatusPacket.area_id];
                StatusPacket.episode_id = StatusPacket.area->episode_index;
                StatusPacket.chapter = StatusPacket.area->area_index;
                if ((StatusPacket.area->flags & 1) != 0) {
                    StatusPacket.bonus = 1;
                }
                if ((StatusPacket.area->flags & 4) != 0) {
                    StatusPacket.super_bonus = 1;
                }
            } else {
                StatusPacket.area = NULL;
                StatusPacket.episode_id = -1;
                StatusPacket.chapter = -1;
            }
            StatusPacket.next_area = -1;
            StatusPacket.unknown_93 = 0;
            StatusPacket.continue_story = 0;
            StatusPacket.unknown_ac = -1;
            StatusPacket.score = &Game.coins;
            StatusPacket.previous_completion = Game.completion_points;
            StatusPacket.previous_gold_bricks = Game.gold_bricks;
            StatusPacket.newly_completed = 0;
            StatusPacket.unknown_a9 = 0;
            SetCollectionGrid(StatusPacket.bonus != 0 ? &g_unk00641ba4 : &g_unk00641b98);
            if (StatusPacket.super_story != 0) {
                if (new_level == 0xb3 || (unknown != 0 && ((WORLD->loaded != 0 && WORLD->level_idx == 0xb3) ||
                                                           (WORLD->loaded == 0 && WORLD->level_idx == 0xb3)))) {
                    episode_save = &Game.episode_save[StatusPacket.episode_id];
                    StatusPacket.previous_best_score = episode_save->superstory_score_target;
                    StatusPacket.previous_best_time = episode_save->superstory_time_limit;
                    StatusPacket.superstory_score = SuperStoryScore;
                    StatusPacket.superstory_time = SuperStoryTimer.time_elapsed;
                    gold_brick = 0;
                    if (StatusPacket.episode_id != -1) {
                        if (SuperStoryTimer.time_elapsed < episode_save->superstory_time_limit) {
                            StatusPacket.new_best_time = SuperStoryTimer.time_elapsed;
                            episode_save->superstory_time_limit = SuperStoryTimer.time_elapsed;
                        } else {
                            StatusPacket.new_best_time = 0.0f;
                        }
                        if (StatusPacket.superstory_score > episode_save->superstory_score_target) {
                            StatusPacket.new_best_score = StatusPacket.superstory_score;
                            episode_save->superstory_score_target = StatusPacket.superstory_score;
                        } else {
                            StatusPacket.new_best_score = 0;
                        }
                        if (episode_save->superstory_complete == 0) {
                            episode_save->superstory_complete = 1;
                            Game.completion_points += 3;
                            ++Game.gold_bricks;
                            StatusPacket.gold_brick_messages[messages] = 0x4a;
                            gold_brick = 1;
                        }
                    } else {
                        StatusPacket.new_best_time = 0.0f;
                        StatusPacket.new_best_score = 0;
                    }
                    StatusPacket.time_reward_score = *StatusPacket.score;
                    if (StatusPacket.new_best_time != 0.0f) {
                        reward = (int)(StatusPacket.previous_best_time - StatusPacket.new_best_time) * 100;
                        if (reward < 100) {
                            reward = 100;
                        }
                        IncreaseScore(&StatusPacket.time_reward_score, reward, 0);
                    }
                    StatusPacket.final_reward_score = StatusPacket.time_reward_score;
                    IncreaseScore(&StatusPacket.final_reward_score, StatusPacket.superstory_score, 0);
                    AddStatusStage(STATUS_STAGE_SUPER_STORY_COMPLETE, gold_brick);
                    AddStatusStage(STATUS_STAGE_SUPER_STORY_TIME, 0);
                    AddStatusStage(STATUS_STAGE_SUPER_STORY_SCORE, 0);
                    if (Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                        AddStatusStage(STATUS_STAGE_GOLD_BRICK, 0);
                        g_unk0066a890 = 1;
                    }
                    if (StatusPacket.new_best_time != 0.0f || StatusPacket.new_best_score != 0 || StatusPacket.superstory_score != 0) {
                        AddStatusStage(STATUS_STAGE_SAVE, 0);
                    }
                    hub_from_superstory = StatusPacket.episode_id;
                }
                AddStatusStage(STATUS_STAGE_EXIT, 0);
                StartStatusStages();
                if (StatusPacket.area_id != -1 && StatusPacket.episode_id != -1 &&
                    StatusPacket.chapter < EDataList[StatusPacket.episode_id].area_count) {
                    StatusPacket.next_area = EDataList[StatusPacket.episode_id].areas[StatusPacket.chapter + 1];
                    if (StatusPacket.next_area != -1 && (AData[StatusPacket.next_area].flags & 2) != 0) {
                        hub_from_superstory = StatusPacket.episode_id;
                    }
                }
            } else if (StatusPacket.super_bonus != 0) {
                gold_brick = 0;
                StatusPacket.bonus_winner = BonusWinner;
                StatusPacket.elapsed_time = BonusTimer.time_elapsed;
                save = &Game.area_save[StatusPacket.area_id];
                StatusPacket.previous_best_time = save->challenge_time;
                if (save->challenge_time <= 0.0f || BonusTimer.time_elapsed < save->challenge_time) {
                    if (AData[StatusPacket.area_id].challenge_trial_time > 0 &&
                        AData[StatusPacket.area_id].challenge_trial_time <= save->challenge_time) {
                        ++Game.completion_points;
                        ++Game.gold_bricks;
                        StatusPacket.gold_brick_messages[messages] = 0x40;
                        gold_brick = 1;
                    }
                    StatusPacket.new_best_time = BonusTimer.time_elapsed;
                    save->challenge_time = BonusTimer.time_elapsed;
                }
                if (StatusPacket.area_id == SUPER_BONUS_AREA) {
                    if (save->complete == 0) {
                        save->complete = 1;
                        Game.completion_points += 3;
                        StatusPacket.newly_completed = 1;
                    }
                    AddStatusStage(STATUS_STAGE_BONUS_COMPLETE, 0);
                } else {
                    AddStatusStage(STATUS_STAGE_BONUS_WIN, 0);
                }
                AddStatusStage(STATUS_STAGE_BONUS_TIME, gold_brick);
                if (Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                    AddStatusStage(STATUS_STAGE_GOLD_BRICK, 0);
                    g_unk0066a890 = 1;
                }
                AddStatusStage(STATUS_STAGE_PROMPT, 0);
                AddStatusStage(STATUS_STAGE_EXIT, 0);
                AddStatusStage(STATUS_STAGE_SAVE, 0);
                AddStatusStage(STATUS_STAGE_FADE, 0);
                StartStatusStages();
                StatusDrawPlayerIcons = 1;
            } else if (StatusPacket.mission_state != MISSION_STATE_NONE) {
                gold_brick = 0;
                StatusPacket.newly_completed = 0;
                StatusPacket.original_score = *StatusPacket.score;
                StatusPacket.reward_score = StatusPacket.original_score;
                StatusPacket.elapsed_time = MissionTimer.time_elapsed;
                if (StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                    if (Game.missions_complete[CurrentMission->index] == 0) {
                        Game.completion_points += 2;
                        ++Game.gold_bricks;
                        StatusPacket.gold_brick_messages[messages] = 0x31;
                        gold_brick = 1;
                        Game.missions_complete[CurrentMission->index] = 1;
                    }
                    reward = (int)(Mission[CurrentMission->index].time - MissionTimer.time_elapsed) * 150;
                    if (reward < 150) {
                        reward = 150;
                    }
                    IncreaseScore(&StatusPacket.reward_score, reward, 0);
                }
                AddStatusStage(STATUS_STAGE_MISSION, gold_brick);
                if (Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                    AddStatusStage(STATUS_STAGE_GOLD_BRICK, 0);
                    g_unk0066a890 = 1;
                }
                AddStatusStage(STATUS_STAGE_PROMPT, 0);
                AddStatusStage(STATUS_STAGE_EXIT, 0);
                AddStatusStage(STATUS_STAGE_SAVE, 0);
                AddStatusStage(STATUS_STAGE_FADE, 0);
                StartStatusStages();
                StatusDrawPlayerIcons = 1;
                cointotal_i_obj[0] = cointotal_i_obj[1] = 0x1e5;
            } else {
                if (StatusPacket.area_id != -1) {
                    if (BuildUpDone != 0) {
                        StatusPacket.buildup_done = 1;
                    }
                    StatusPacket.minikit_count = StatusPacket.area->save->minikit_count;
                    StatusPacket.minikit_max = (StatusPacket.area->flags & 0x10) != 0 ? 10 : 0;
                    if (StatusPacket.minikit_count > StatusPacket.minikit_max) {
                        StatusPacket.minikit_count = StatusPacket.minikit_max;
                    }
                    StatusPacket.buildup_target = StatusPacket.area->buildup_target[StatusPacket.free_play];
                }
                StatusPacket.area_time = AreaTimer.time_elapsed;
                StatusPacket.buildup_coins = StatusPacket.coins_remaining[0] + StatusPacket.coins_remaining[1];
                episode_complete = 0;
                StatusPacket.newly_completed = 0;
                if (StatusPacket.buildup_done == 0) {
                    StatusPacket.buildup_percent = NuFdiv(StatusPacket.buildup_coins * 100.0f, StatusPacket.buildup_target);
                    if (StatusPacket.buildup_percent > 99.0f) {
                        StatusPacket.buildup_percent = 99.0f;
                    }
                } else {
                    StatusPacket.buildup_percent = 100.0f;
                }
                StatusPacket.coins_total[0] = StatusPacket.coins_remaining[0];
                StatusPacket.coins_total[1] = StatusPacket.coins_remaining[1];
                if (StatusPacket.area_id != -1 && StatusPacket.free_play == 0 && StatusPacket.episode_id != -1 &&
                    StatusPacket.chapter < EDataList[StatusPacket.episode_id].area_count) {
                    StatusPacket.next_area = EDataList[StatusPacket.episode_id].areas[StatusPacket.chapter + 1];
                    if (StatusPacket.chapter < EDataList[StatusPacket.episode_id].area_count - 1) {
                        StatusPacket.continue_story = 1;
                    }
                }
                gold_brick = 0;
                StatusDrawPlayerIcons = 0;
                for (i = 0; i < 12; ++i) {
                    if (StatusPacket.area->levels[i] == -1) {
                        break;
                    }
                    Game.level_save[StatusPacket.area->levels[i]] = LevelProgressData[i].minikits_taken;
                }
                if (StatusPacket.area_id != -1 && StatusPacket.free_play == 0) {
                    save = &Game.area_save[StatusPacket.area_id];
                    if (save->complete == 0 && (StatusPacket.area->flags & 6) == 0) {
                        save->complete = 1;
                        Game.completion_points += 6;
                        StatusPacket.newly_completed = 1;
                        if (StatusPacket.area_id != SUPER_BONUS_AREA) {
                            ++Game.gold_bricks;
                            gold_brick = 1;
                            StatusPacket.gold_brick_messages[messages] = 0x45;
                            messages = 1;
                        }
                        UpdateGameComplete();
                        if (StatusPacket.episode_id == 0 && EpisodeComplete(0, NULL) != 0) {
                            episode_complete = 1;
                        } else if (StatusPacket.episode_id == 1 && EpisodeComplete(1, NULL) != 0) {
                            episode_complete = 2;
                        } else if (StatusPacket.episode_id == 2 && EpisodeComplete(2, NULL) != 0) {
                            episode_complete = 3;
                        }
                        if (StatusPacket.area_id == 0) {
                            Game.area_save[EDataList[1].areas[0]].unlocked = 1;
                            Game.area_save[EDataList[2].areas[0]].unlocked = 1;
                        }
                        if (StatusPacket.continue_story != 0) {
                            Game.area_save[StatusPacket.next_area].unlocked = 1;
                        }
                        if (StatusPacket.newly_completed != 0) {
                            AddStatusStage(STATUS_STAGE_AREA_COMPLETE, gold_brick);
                        }
                    }
                }
                switch (episode_complete) {
                    case 1:
                        AddStatusStage(STATUS_STAGE_EPISODE1_COMPLETE, 0);
                        break;
                    case 2:
                        AddStatusStage(STATUS_STAGE_EPISODE2_COMPLETE, 0);
                        break;
                    case 3:
                        AddStatusStage(STATUS_STAGE_EPISODE3_COMPLETE, 0);
                        break;
                }
                if (StatusPacket.newly_completed != 0 && StatusPacket.area_id == 0) {
                    AddStatusStage(7, 0);
                    g_unk0066a8c0 = 1;
                }
                if (StatusPacket.area_id != -1 && StatusPacket.area->cheat_index != -1 &&
                    Game.area_save[StatusPacket.area_id].red_brick_collected == 0 && AreaRedBrick != 0) {
                    Game.area_save[StatusPacket.area_id].red_brick_collected = 1;
                    ++Game.completion_points;
                    AddStatusStage(STATUS_STAGE_RED_BRICK, 0);
                }
                characters = 0;
                if (StatusPacket.newly_completed != 0) {
                    for (character = g_unk03706680; *character != -1 && characters < 7; ++character) {
                        id = *character;
                        j = 0;
                        while (j < characters && StatusNewCharacterIds[j] != id) {
                            ++j;
                        }
                        if (j == characters && Collected(id) == 0) {
                            StatusNewCharacterIds[characters++] = id;
                            if (g_unk037135c0[id].collect_index != -1 &&
                                CompletionCharacter(&MasterCollection.items[g_unk037135c0[id].collect_index]) != 0) {
                                ++Game.completion_points;
                            }
                        }
                    }
                    if (characters > 0) {
                        StatusNewCharacterIds[characters] = -1;
                        AddStatusStage(STATUS_STAGE_NEW_CHARACTERS, 0);
                        AddStatusStage(6, 0);
                        RememberPlayerIDs(1, StatusPacket.player_models[0], StatusPacket.player_models[1]);
                    }
                }
                if (StatusPacket.area_id != -1 && StatusPacket.area_id != SUPER_BONUS_AREA && (StatusPacket.area->flags & 0x16) == 0x10) {
                    if (StatusPacket.buildup_done != 0 && Game.area_save[StatusPacket.area_id].buildup_done[StatusPacket.free_play] == 0) {
                        Game.area_save[StatusPacket.area_id].buildup_done[StatusPacket.free_play] = 1;
                        ++Game.gold_bricks;
                        Game.completion_points += 2;
                        StatusPacket.gold_brick_messages[messages++] = 0x4d;
                        AddStatusStage(STATUS_STAGE_TRUE_JEDI, 1);
                    } else if (Game.area_save[StatusPacket.area_id].buildup_done[StatusPacket.free_play] == 0 &&
                               StatusPacket.buildup_coins > 0.0f) {
                        AddStatusStage(STATUS_STAGE_TRUE_JEDI_SCORE, 0);
                    }
                }
                AddStatusStage(STATUS_STAGE_COINS, 0);
                if (StatusPacket.area_id != SUPER_BONUS_AREA && StatusPacket.minikit_max > 0 && (StatusPacket.area->flags & 0x16) == 0x10) {
                    gold_brick = 0;
                    StatusPacket.new_minikits = new_minipieces;
                    save = &Game.area_save[StatusPacket.area_id];
                    if (save->minikit_complete == 0 && StatusPacket.new_minikits > 0 && save->minikit_count >= StatusPacket.minikit_max) {
                        save->minikit_complete = 1;
                        ++Game.gold_bricks;
                        Game.completion_points += 2;
                        StatusPacket.gold_brick_messages[messages] = 0x353;
                        gold_brick = 1;
                        StatusPacket.new_minikit_complete = 1;
                    }
                    AddStatusStage(STATUS_STAGE_MINIKIT, gold_brick);
                    if (StatusPacket.new_minikit_complete != 0 && AllMiniKitsDone() != 0) {
                        AddToCollection(6);
                        AddStatusStage(STATUS_STAGE_ALL_MINIKITS, 0);
                    }
                }
                if (Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                    AddStatusStage(STATUS_STAGE_GOLD_BRICK, 0);
                    g_unk0066a890 = 1;
                }
                AddStatusStage(STATUS_STAGE_PROMPT, 0);
                AddStatusStage(STATUS_STAGE_EXIT, 0);
                AddStatusStage(STATUS_STAGE_SAVE, 0);
                AddStatusStage(STATUS_STAGE_FADE, 0);
                StartStatusStages();
            }
        } else {
            StatusPacket.player_count = 0;
        }
    }

    static void Status_DrawPlayerIcons(STATUSPACKET *packet, float y, float alpha) {
        float x;
        float icon_alpha;
        int frame;
        int player;

        for (player = 0; player < 2; ++player) {
            if (player == 0) {
                x = -ICONX;
                frame = 0x1c5;
            } else {
                frame = 0x1c7;
                x = ICONX;
            }
            icon_alpha = (packet->player_active[player] != 0 ? 1.0f : DROPINALPHA) * alpha;
            DrawPlayerIcon(packet->player_models[player], x, y, 0.0f, ICONSIZE, frame, icon_alpha, icon_alpha, 1);
        }
    }
}

/* Whether the next new piece of the mini kit flies in. */
int UpdateNewMiniKits(STATUSPACKET *packet) {
    if (packet->phase_time > packet->phase_duration) {
        packet->phase_time = 0.0f;
        ++currentminikit;
        slideseek = 1.0f;
        return 1;
    }
    if (packet->phase_time > packet->phase_duration - jibberlen - slidetime && packet->phase_time <= packet->phase_duration - jibberlen) {
        slideseek = (packet->phase_duration - packet->phase_time - jibberlen) / slidetime;
    }
    return 0;
}

void DrawStatusMiniKit(float x, float y, float z, float scale, float new_scale, int max_pieces, STATUSPACKET *packet, float phase) {
    NUMTX matrix;
    NUVEC done;
    NUVEC growing;
    NUVEC offset;
    float reveal;
    int i;

    if (WORLD->minikit.scene == NULL || WORLD->minikit.pieces == NULL) {
        return;
    }
    done.x = done.y = done.z = scale;
    growing.x = growing.y = growing.z = new_scale;
    offset = v000;
    switch ((signed char)WORLD->minikit.pieces[currentminikit].direction) {
        case 0:
            offset.x += NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
        case 1:
            offset.x -= NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
        case 2:
            offset.y += NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
        case 3:
            offset.y -= NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
        case 4:
            offset.z -= NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
        case 5:
            offset.z += NU_SIN_LUT_F(phase * 32768.0f) * StatusMiniKitDirectionOffset;
            break;
    }
    for (i = 0; i < packet->minikit_max; ++i) {
        if (i >= WORLD->minikit.piece_count || i >= max_pieces) {
            break;
        }
        matrix = WORLD->minikit.pieces[i].matrix;
        if (i >= currentminikit) {
            NuMtxScale(&matrix, &growing);
            reveal = i == currentminikit ? slideseek : 1.0f;
            reveal = NU_COS_LUT_F(reveal * 16384.0f + 49152.0f);
            switch ((signed char)WORLD->minikit.pieces[i].direction) {
                case 0:
                    matrix._30 -= (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
                case 1:
                    matrix._30 += (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
                case 2:
                    matrix._31 -= (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
                case 3:
                    matrix._31 += (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
                case 4:
                    matrix._32 += (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
                case 5:
                    matrix._32 -= (WORLD->minikit.pieces[i].direction_index * 0.025f + 0.25f) * reveal;
                    break;
            }
        } else {
            NuMtxScale(&matrix, &done);
        }
        if (i <= currentminikit) {
            matrix._30 += offset.x;
            matrix._31 += offset.y;
            matrix._32 += offset.z;
        }
        VuMtxRotateY(&matrix, 65536.0f * (NuFmod(GameTimer.time_elapsed, 2.0f) / 2.0f));
        VuMtxRotateZ(&matrix, NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.24f) / 2.24f)) * 2730.0f);
        VuMtxRotateX(&matrix, NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed, 1.87f) / 1.87f)) * 2730.0f - 5461.0f);
        matrix._30 += PANEL3DMULX * x;
        matrix._31 += PANEL3DMULY * y;
        matrix._32 += z;
        if (i < 10) {
            StatusMiniKitDrawCache[i].matrix = matrix;
            StatusMiniKitDrawCache[i].piece = &WORLD->minikit.pieces[i];
            StatusMiniKitDrawCache[i].active = 1;
        }
        DrawPanel3DObjectMtxNoAlpha(&WORLD->minikit.pieces[i].special, &matrix);
    }
}

/* The finished mini kit falls to pieces and turns into coins. */
void AddStatusMiniKitParts(void) {
    GAMEMESSAGE *message;
    ADDPART part;
    NUVEC target;
    NUVEC velocity;
    NUVEC position;
    float delay = 0.0f;
    int i;
    int j;

    target.x = 0.0f;
    target.y = STATSPOSY;
    target.z = 1.0f;
    *(NUVEC *)&StatusMiniKitPartLighting.cols[0] = PanelLightingColours[0];
    StatusMiniKitPartLighting.dirs[0] = PanelLightingDirections[0];
    *(NUVEC *)&StatusMiniKitPartLighting.cols[1] = PanelLightingColours[1];
    StatusMiniKitPartLighting.dirs[1] = PanelLightingDirections[1];
    *(NUVEC *)&StatusMiniKitPartLighting.cols[2] = PanelLightingColours[2];
    StatusMiniKitPartLighting.dirs[2] = PanelLightingDirections[2];
    *(NUVEC *)&StatusMiniKitPartLighting.amb = PanelLightingAmbient;
    for (i = 0; i < 10; ++i) {
        if (StatusMiniKitDrawCache[i].active == 0) {
            continue;
        }
        velocity.x = velocity.z = 0.0f;
        velocity.y = 0.25f * (qrand() / 65535.0f) + 0.25f;
        NuVecRotateZ(&velocity, &velocity, qrand());
        part = Default_ADDPART;
        part.mtx = &StatusMiniKitDrawCache[i].matrix;
        part.mom = &velocity;
        part.rtl = &StatusMiniKitPartLighting;
        part.gravity = 0.0f;
        part.hspecial = &StatusMiniKitDrawCache[i].piece->special;
        part.flags = 0x480;
        part.frametime = FRAMETIME;
        AddPart(&part);
        for (j = 0; j < 5; ++j) {
            gamemsg_i_obj = pickuptable[2].i_obj;
            gamemsg_score = pickuptable[2].score;
            gamemsg_delay = delay;
            gamemsg_i_player = qrand() / 0x8000;
            target.x = cointotal_x[gamemsg_i_player];
            position.x = 0.0f;
            position.y = 0.1f * (qrand() / 65535.0f);
            position.z = 1.0f;
            NuVecRotateZ(&position, &position, qrand());
            message = AddGameMessage(NULL, &position, 0.75f, &target, COINTOTAL_COINSIZE, 0, 0, 0, 0x112d, COINMSGTIME);
            if (message != NULL) {
                message->id = 5;
            }
            if (delay == 0.0f) {
                NewStatusRumbleBuzz(-1, 0.0f, 0.0f, 1);
                AddGameDebris(WORLD->game_debris_sys, 0x36, &position);
            }
            delay += 0.1f;
        }
    }
    SetPanelLights(1.0f);
}

extern "C" {

    static void Status_DrawPromptMenu(STATUSPACKET *packet, int selected, float alpha) {
        HINT *hint;
        int labels[2];
        int locked = 0;
        int count;
        int red;
        int green;
        int blue;
        float step;
        float y;
        int i;

        labels[1] = -1;
        if (packet->super_bonus != 0) {
            labels[0] = 0x2c3;
            labels[1] = 0x37;
        } else if (packet->mission_state != MISSION_STATE_NONE) {
            labels[0] = 0x2c3;
            labels[1] = 0x37;
        } else if (packet->free_play != 0) {
            labels[0] = 0x37;
        } else if (packet->continue_story != 0 && packet->next_area != -1 && (packet->area->flags & 2) == 0 &&
                   Game.area_save[packet->next_area].unlocked == 0) {
            labels[0] = 0x37;
            locked = 1;
        } else {
            if (packet->next_area != -1 && (AData[packet->next_area].flags & 2) != 0) {
                labels[0] = 0x4e;
            } else {
                labels[0] = packet->area_id == SUPER_BONUS_AREA ? 0x2ca : 0x39;
            }
            if (packet->continue_story != 0) {
                labels[1] = 0x37;
            }
        }
        step = StatusPromptStepY;
        if (labels[1] == -1) {
            y = StatusPromptSingleY;
            count = 1;
            if (locked) {
                SmartTextEx((unsigned char *)TTab[AData[packet->next_area].area_index == 5 ? 0x154 : 0x157], 0.0f, 0.325f, 1.0f, 0.5f, 0.5f,
                            0.5f, 0, 255, 63, 0, 1.7f, 1, NULL, 0, (int)(alpha * 128.0f));
            }
        } else {
            if (packet->newly_completed != 0 && packet->area_id == 0) {
                hint = FindHint(0x26c);
                if (hint != NULL) {
                    Hint = hint;
                    HintAlpha = alpha;
                    DrawHint(-1);
                    HintAlpha = 0.0f;
                    Hint = NULL;
                }
                y = StatusPromptHintY;
            } else {
                y = StatusPromptSingleY;
            }
            count = 2;
            y = y - step * 0.5f;
        }
        if (packet->super_bonus != 0) {
            y += 0.075f;
        }
        for (i = 0; i < count; ++i) {
            if (selected != 0 && status_prompt == i) {
                if (menu_flash != 0) {
                    red = MENUFLASH0R;
                    green = MENUFLASH0G;
                    blue = MENUFLASH0B;
                } else {
                    red = MENUFLASH1R;
                    green = MENUFLASH1G;
                    blue = MENUFLASH1B;
                }
            } else {
                red = MENUENTRYR;
                green = MENUENTRYG;
                blue = MENUENTRYB;
            }
            SmartTextEx((unsigned char *)TTab[labels[i]], 0.0f, y, 1.0f, 0.7f, 0.7f, 0.7f, 0, red, green, blue, 1.7f, 1, NULL, 0,
                        (int)(alpha * 128.0f));
            y += step;
        }
    }
}

static void DrawBonusTime(STATUSPACKET *packet, float position, int alpha) {
    char time[256];
    char previous[256];
    char *title;
    int red;
    int green;
    float y = StatusBonusTimeY * position;

    if (packet->new_best_time != 0.0f) {
        title = TTab[0x40];
        red = 0;
        green = 255;
    } else {
        title = TTab[0x48];
        red = 255;
        green = 0;
    }
    SmartTextEx((unsigned char *)title, 0.0f, g_unk0066bd6c - StatusTimeStepY - 0.05f + y, 1.0f, 0.7f, 0.7f, 0.7f, 0, red, green, 0, 1.7f,
                1, NULL, 0, alpha);
    Text_MakeTime(packet->new_best_time != 0.0f ? packet->new_best_time : packet->elapsed_time, 1, 1, 1, time);
    Text3DEx((unsigned char *)time, 0.0f, g_unk0066bd6c + y, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255, alpha);
    Text_MakeTime(packet->previous_best_time, 1, 1, 1, time);
    NuStrCpy(previous, "(");
    NuStrCat(previous, time);
    NuStrCat(previous, ")");
    Text3DEx((unsigned char *)previous, 0.0f, StatusTimeStepY + g_unk0066bd6c + 0.05f + y, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255,
             alpha / 2);
}

/* Draws what the packet's phase shows, and what the phases before it leave on the screen. */
extern "C" void DrawStatusPacket(void) {
    char text[256];
    char text2[256];
    char *labels[2];
    COLLECT *collection;
    float icons_alpha;
    float icons_y;
    float alpha;
    float value;
    float ratio;
    float slide;
    float scale;
    float x;
    float y;
    float t;
    float start;
    unsigned int total;
    signed char stage;
    int red;
    int green;
    int blue;
    int id;
    int index;
    int count;
    int previous;
    int remaining;
    int align;
    int rotation;
    int tilt;
    int text_alpha;
    unsigned char fade_alpha;
    int i;

    collection = StatusPacket.bonus != 0 ? &g_unk00641ba4 : &g_unk00641b98;
    icons_alpha = -1.0f;
    memset(StatusMiniKitDrawCache, 0, sizeof(StatusMiniKitDrawCache));
    if (GAMEDEMO != 0) {
        if (GAMEDEMO == 1 && Fade == -0.1f) {
            labels[0] = TTab[0x338];
            labels[1] = TTab[0x38e];
            y = -0.75f - MENUDY * 0.5f;
            for (i = 0; i < 2; ++i) {
                if (i == StatusDemoOption) {
                    if (menu_flash != 0) {
                        red = MENUFLASH0R;
                        green = MENUFLASH0G;
                        blue = MENUFLASH0B;
                    } else {
                        red = MENUFLASH1R;
                        green = MENUFLASH1G;
                        blue = MENUFLASH1B;
                    }
                } else {
                    red = MENUENTRYR;
                    green = MENUENTRYG;
                    blue = MENUENTRYB;
                }
                Text3D(labels[i], 0.0f, y, 1.0f, MENUTEXTSCALE, MENUTEXTSCALE, MENUTEXTSCALE, 0, red, green, blue);
                y += MENUDY;
            }
        }
        return;
    }
    if (Fade > -0.1f) {
        return;
    }
    if (StatusPacket.player_count != 0) {
        icons_y = STATSPOSY;
        stage = StatusPacket.phases[StatusPacket.phase];
        switch (stage) {
            case STATUS_STAGE_COINS:
                alpha = 1.0f;
                y = value = STATSPOS2Y;
                scale = g_unk0064f620;
                switch (StatusPacket.step) {
                    case 0:
                        alpha = 0.0f;
                        break;
                    case 1:
                        alpha = StatusPacket.phase_time;
                        t = 1.0f - (NU_COS_LUT_F(StatusPacket.phase_time / StatusPacket.phase_duration * 32768.0f) + 1.0f) * 0.5f;
                        icons_y = (STATSPOSY - STATSPOS2Y) *
                                      NU_SIN_LUT_F(NuFdiv(StatusPacket.phase_time, StatusPacket.phase_duration) * 16384.0f) +
                                  STATSPOS2Y;
                        scale = g_unk0064f620;
                        y = (g_unk0064f61c - STATSPOS2Y) * t + STATSPOS2Y;
                        value = (STATSPOSY - STATSPOS2Y) * t + STATSPOS2Y;
                        break;
                    case 2:
                        y = g_unk0064f61c;
                        value = STATSPOSY;
                        scale = g_unk0064f620;
                        break;
                    case 3:
                        alpha = 1.0f - StatusPacket.phase_time;
                        t = 1.0f - (NU_COS_LUT_F((1.0f - StatusPacket.phase_time / StatusPacket.phase_duration) * 32768.0f) + 1.0f) * 0.5f;
                        y = (g_unk0064f61c - STATSPOSY) * t + STATSPOSY;
                        value = (STATSPOSY - STATSPOS2Y) * t + STATSPOS2Y;
                        scale = (g_unk0064f620 - CoinTotalScale) * t + CoinTotalScale;
                        break;
                }
                if (StatusPacket.step > 0) {
                    for (i = 0; i < 2; ++i) {
                        t = StatusPacket.player_active[i] != 0 ? 1.0f : DROPINALPHA;
                        if (i == 0) {
                            x = -PANEL_COINX;
                            ratio = -PANEL_SCOREX;
                            align = 2;
                        } else {
                            x = PANEL_COINX;
                            ratio = PANEL_SCOREX;
                            align = 8;
                        }
                        index = StatusPacket.coins_remaining[i] >= 1000 ? 0x1e5 : StatusPacket.coins_remaining[i] >= 100 ? 0x1dd : 0x1d5;
                        if (WORLD->level_objects[index].active) {
                            DrawPanel3DObject(x, value, 1.0f, PANEL_COINSCALE, PANEL_COINSCALE, PANEL_COINSCALE, 0, 0, 0,
                                              &WORLD->level_objects[index].special, 0, t);
                        }
                        Text_MakeScore(StatusPacket.coins_remaining[i], text2);
                        Text3DEx((unsigned char *)text2, ratio, value, 1.0f, PANEL_SCORESCALE, PANEL_SCORESCALE, PANEL_SCORESCALE, align,
                                 255, 191, 0, t * 128.0f);
                    }
                    CoinTotal_Draw(*StatusPacket.score, y, scale, 1, 1.0f, 255, 191, 0);
                }
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                Text3DEx((unsigned char *)TTab[0x354], 0.0f, g_unk0064f5e8, 1.0f, g_unk0064f5e4, g_unk0064f5e4, g_unk0064f5e4, 0, 255, 255,
                         255, alpha * 128.0f);
                break;
            case STATUS_STAGE_MINIKIT:
                alpha = 1.0f;
                switch (StatusPacket.step) {
                    case 0:
                        alpha = 0.0f;
                        break;
                    case 1:
                        alpha = StatusPacket.phase_time;
                        if (StatusPacket.phase_time < 1.0f) {
                            t = StatusPacket.phase_time;
                        } else if (StatusPacket.phase_time < StatusPacket.phase_duration) {
                            t = 1.0f;
                        } else {
                            t = 1.0f;
                        }
                        value = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
                        if (StatusPacket.phase_time <= StatusPacket.phase_duration) {
                            DrawStatusMiniKit(g_unk0066bd60, (g_unk0066bd64 - g_unk0064f604) * value + g_unk0064f604, g_unk0064f5fc,
                                              g_unk0064f5f4, 0.0f, currentminikit, &StatusPacket, 0.0f);
                        } else {
                            DrawStatusMiniKit(g_unk0066bd60, g_unk0066bd64, g_unk0064f5fc, g_unk0064f5f4, 0.0f, currentminikit,
                                              &StatusPacket, 0.0f);
                        }
                        count = StatusPacket.new_minikits <= 0 ? Game.area_save[StatusPacket.area_id].minikit_count : currentminikit;
                        if (count < 0) {
                            count = 0;
                        }
                        DrawMiniKitCount(value, 1.0f, count, StatusPacket.minikit_max);
                        break;
                    case 2:
                        start = StatusPacket.phase_duration - 0.25f;
                        if (StatusPacket.phase_time < start) {
                            slide = NU_COS_LUT_F(NuFdiv(StatusPacket.phase_time, start) * 16384.0f + 49152.0f) * g_unk0064f5f4;
                        } else {
                            slide = g_unk0064f5f4;
                        }
                        DrawStatusMiniKit(g_unk0066bd60, g_unk0066bd64, g_unk0064f5fc, g_unk0064f5f4, slide, currentminikit + 1,
                                          &StatusPacket, 0.0f);
                        count = StatusPacket.new_minikits <= 0 ? Game.area_save[StatusPacket.area_id].minikit_count : currentminikit;
                        if (count < 0) {
                            count = 0;
                        }
                        DrawMiniKitCount(1.0f, 1.0f, count, StatusPacket.minikit_max);
                        break;
                    case 3:
                        start = StatusPacket.phase_duration - jibberlen;
                        if (StatusPacket.phase_time > start) {
                            slide = (StatusPacket.phase_time - start) / jibberlen;
                        } else {
                            slide = 0.0f;
                        }
                        DrawStatusMiniKit(g_unk0066bd60, g_unk0066bd64, g_unk0064f5fc, g_unk0064f5f4, g_unk0064f5f4, currentminikit + 1,
                                          &StatusPacket, slide);
                        count = StatusPacket.new_minikits <= 0 ? Game.area_save[StatusPacket.area_id].minikit_count : currentminikit;
                        if (slide >= 0.5f) {
                            ++count;
                        }
                        if (count < 0) {
                            count = 0;
                        }
                        DrawMiniKitCount(1.0f, (1.0f - NuFabs(NU_COS_LUT_F(slide * 32768.0f))) * 0.25f + 1.0f, count,
                                         StatusPacket.minikit_max);
                        break;
                    case 4:
                        alpha = 1.0f - StatusPacket.phase_time;
                        t = 1.0f - (NU_COS_LUT_F(NuFdiv(StatusPacket.phase_time, StatusPacket.phase_duration) * 32768.0f) + 1.0f) * 0.5f;
                        DrawStatusMiniKit((g_unk0064f600 - g_unk0066bd60) * t + g_unk0066bd60,
                                          (g_unk0064f608 - g_unk0066bd64) * t + g_unk0066bd64, g_unk0064f5fc,
                                          (g_unk0064f5f8 - g_unk0064f5f4) * t + g_unk0064f5f4, 1.0f,
                                          Game.area_save[StatusPacket.area_id].minikit_count, &StatusPacket, 0.0f);
                        t = StatusPacket.phase_time < 1.0f ? 1.0f - StatusPacket.phase_time : 0.0f;
                        DrawMiniKitCount(1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f, 1.0f,
                                         Game.area_save[StatusPacket.area_id].minikit_count, StatusPacket.minikit_max);
                        break;
                    case 6:
                        alpha = 1.0f - StatusPacket.phase_time;
                        t = StatusPacket.phase_time < 1.0f ? 1.0f - StatusPacket.phase_time : 0.0f;
                        if (StatusPacket.phase_time < StatusPacket.phase_duration) {
                            DrawMiniKitCount(1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f, 1.0f,
                                             Game.area_save[StatusPacket.area_id].minikit_count, StatusPacket.minikit_max);
                            DrawStatusMiniKit(g_unk0066bd60, g_unk0066bd64, g_unk0064f5fc, g_unk0064f5f4, 1.0f,
                                              Game.area_save[StatusPacket.area_id].minikit_count, &StatusPacket, 0.0f);
                        }
                        break;
                }
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                Text3DEx((unsigned char *)TTab[0x353], 0.0f, g_unk0064f5e8, 1.0f, g_unk0064f5e4, g_unk0064f5e4, g_unk0064f5e4, 0, 255, 255,
                         255, alpha * 128.0f);
                break;
            case STATUS_STAGE_TRUE_JEDI:
            case STATUS_STAGE_TRUE_JEDI_SCORE:
                alpha = 1.0f;
                switch (StatusPacket.step) {
                    case 0:
                        alpha = 0.0f;
                        break;
                    case 1:
                        alpha = StatusPacket.phase_time;
                        t = 1.0f - (NU_COS_LUT_F(NuFdiv(StatusPacket.phase_time, StatusPacket.phase_duration) * 32768.0f) + 1.0f) * 0.5f;
                        DrawBuildUpBar(0.0f, (g_unk0064f5e0 - STATSPOS2Y) * NU_SIN_LUT_F(t * 16384.0f) + STATSPOS2Y, 0, 100, 1.0f,
                                       (g_unk0064f5dc - 1.0f) * t + 1.0f);
                        break;
                    case 2:
                        t = StatusPacket.phase_time;
                        if (t > 1.0f) {
                            t = 1.0f;
                        }
                        value = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
                        DrawBuildUpBar(0.0f, g_unk0064f5e0, StatusPacket.buildup_percent, 100, 1.0f, g_unk0064f5dc);
                        sprintf(text, "%i%%", (int)StatusPacket.buildup_percent);
                        Text3DEx((unsigned char *)text, 0.0f, g_unk0064f5f0, 1.0f, g_unk0064f5ec, g_unk0064f5ec, g_unk0064f5ec, 0, 255, 191,
                                 0, value * 128.0f);
                        break;
                    case 3:
                        if (StatusPacket.phase_time < 1.0f) {
                            t = StatusPacket.phase_time;
                        } else if (StatusPacket.phase_time < StatusPacket.phase_duration) {
                            t = 1.0f;
                        } else {
                            t = 1.0f;
                        }
                        t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
                        if (t < 1.0f) {
                            value = t * 0.5f;
                            scale = value + 1.0f;
                            x = 1.0f - value;
                            fade_alpha = (1.0f - t) * 64.0f;
                            scale = scale * g_unk0064f5ec;
                            Text3DEx((unsigned char *)"100%", 0.0f, g_unk0064f5f0, 1.0f, scale, scale, scale, 0, 255, 191, 0, fade_alpha);
                            scale = x * g_unk0064f5ec;
                            Text3DEx((unsigned char *)"100%", 0.0f, g_unk0064f5f0, 1.0f, scale, scale, scale, 0, 255, 191, 0, fade_alpha);
                        }
                        DrawBuildUpBar(0.0f, g_unk0064f5e0, StatusPacket.buildup_percent, 100, 1.0f, g_unk0064f5dc);
                        break;
                    case 6:
                        alpha = 1.0f - StatusPacket.phase_time;
                        if (stage == STATUS_STAGE_TRUE_JEDI_SCORE && alpha > 0.0f) {
                            sprintf(text, "%i%%", (int)StatusPacket.buildup_percent);
                            Text3DEx((unsigned char *)text, 0.0f, g_unk0064f5f0, 1.0f, g_unk0064f5ec, g_unk0064f5ec, g_unk0064f5ec, 0, 255,
                                     191, 0, alpha * 128.0f);
                        }
                        t = StatusPacket.phase_time < 1.0f ? 1.0f - StatusPacket.phase_time : 0.0f;
                        t = 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f;
                        DrawBuildUpBar(0.0f, (g_unk0064f5e0 - STATSPOS2Y) * NU_SIN_LUT_F(t * 16384.0f) + STATSPOS2Y,
                                       StatusPacket.buildup_percent, 100, 1.0f, (g_unk0064f5dc - 1.0f) * t + 1.0f);
                        break;
                }
                if (alpha < 0.0f) {
                    alpha = 0.0f;
                } else if (alpha > 1.0f) {
                    alpha = 1.0f;
                }
                NuStrCpy(text, TTab[0x4d]);
                NuStrCat(text, " - ");
                NuStrCat(text, TTab[StatusPacket.free_play != 0 ? 0x338 : 0x337]);
                Text3DEx((unsigned char *)text, 0.0f, g_unk0064f5e8, 1.0f, g_unk0064f5e4, g_unk0064f5e4, g_unk0064f5e4, 0, 255, 255, 255,
                         alpha * 128.0f);
                break;
            case STATUS_STAGE_NEW_CHARACTERS:
                if (StatusPacket.step != 0) {
                    id = StatusNewCharacterIds[StatusPacket.step - 1];
                    if (id != -1) {
                        DrawCollection(collection, 0.0f, g_unk00641bbc, g_unk00641bd4, NULL, 1.0f, 0);
                        x = 0.0f;
                        y = g_unk0064f5c4;
                        scale = 0.4f;
                        if (StatusPacket.phase_time < 0.5f) {
                            if (StatusPacket.phase_time > 0.25f && g_unk0066bd74 == 0) {
                                PlaySfx("Char_Icon_App", NULL);
                                g_unk0066bd74 = 1;
                            }
                            slide = StatusPacket.phase_time + StatusPacket.phase_time;
                            value = NU_SIN_LUT_F(slide * 16384.0f);
                        } else {
                            slide = 1.0f;
                            if (StatusPacket.phase_time < 2.0f) {
                                g_unk0066bd74 = 0;
                                g_unk0066bd78 = 0;
                                value = 1.0f;
                            } else {
                                ratio = StatusPacket.phase_time - 2.0f;
                                value = 1.0f - NU_SIN_LUT_F(ratio * 16384.0f);
                                if (g_unk0066bd78 == 0) {
                                    PlaySfx("Char_Icon_Slide", NULL);
                                    g_unk0066bd78 = 1;
                                }
                                ratio = 1.0f - (NU_COS_LUT_F(ratio * 32768.0f) + 1.0f) * 0.5f;
                                index = CollectIndex(collection, id);
                                if (index != -1) {
                                    x = ratio * g_unk03724000[index].x;
                                    y = (g_unk03724000[index].y - y) * ratio + y;
                                    scale = (ICONSIZE * g_unk00641bd4 - 0.4f) * ratio + 0.4f;
                                }
                            }
                        }
                        DrawPlayerIcon(id, x, y, 0.0f, scale, 0x1c9, slide, slide, 1);
                        SmartTextEx((unsigned char *)TTab[CDataList[id].name_id], 0.0f, g_unk0064f5c8, 1.0f, g_unk0064f5cc, g_unk0064f5cc,
                                    g_unk0064f5cc, 0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, value * 128.0f);
                    }
                } else {
                    start = -(1.0f - NuFabs(g_unk00641bbc) + 1.0f);
                    DrawCollection(collection, 0.0f,
                                   (g_unk00641bbc - start) *
                                           NU_SIN_LUT_F(NuFdiv(StatusPacket.phase_time, StatusPacket.phase_duration) * 16384.0f) +
                                       start,
                                   g_unk00641bd4, NULL, 1.0f, 0);
                }
                break;
            case 6:
                if (StatusPacket.step == 0) {
                    value = 1.0f;
                } else {
                    value = 1.0f - NuFdiv(StatusPacket.phase_time, StatusPacket.phase_duration);
                }
                DrawCollection(collection, 0.0f, g_unk00641bbc, g_unk00641bd4, NULL, value, 0);
                break;
            case 7:
            case 8:
            case STATUS_STAGE_EPISODE1_COMPLETE:
            case STATUS_STAGE_EPISODE2_COMPLETE:
            case STATUS_STAGE_EPISODE3_COMPLETE:
            case STATUS_STAGE_AREA_COMPLETE:
            case STATUS_STAGE_SUPER_STORY_COMPLETE:
            case STATUS_STAGE_MISSION:
                if (StatusPacket.step > 0) {
                    if (StatusPacket.phase_time < 0.5f) {
                        t = StatusPacket.phase_time + StatusPacket.phase_time;
                    } else if (StatusPacket.phase_time < 3.5f) {
                        t = 1.0f;
                    } else {
                        t = 1.0f - (StatusPacket.phase_time - 3.5f) * 2.0f;
                    }
                    if (t > 0.0f) {
                        text_alpha = t * 128.0f;
                        if (stage == STATUS_STAGE_SUPER_STORY_COMPLETE) {
                            sprintf(text, "%s: %s", TTab[EDataList[StatusPacket.episode_id].name_id],
                                    TTab[EDataList[StatusPacket.episode_id].text_id]);
                            scale = g_unk0064f644 * 0.75f;
                            SmartTextEx((unsigned char *)text, 0.0f, g_unk0064f63c, 1.0f, scale, scale, scale, 0, g_unk0064c9dc,
                                        g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                            SmartTextEx((unsigned char *)TTab[0x4a], 0.0f, g_unk0064f640, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644,
                                        0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                        } else if (stage == STATUS_STAGE_AREA_COMPLETE) {
                            SmartTextEx((unsigned char *)TTab[0x45], 0.0f, g_unk0064f63c, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644,
                                        0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                            SmartTextEx((unsigned char *)TTab[0x46], 0.0f, g_unk0064f640, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644,
                                        0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                        } else if (stage == 7) {
                            SmartTextEx((unsigned char *)TTab[0x33c], 0.0f, g_unk0064f63c, 1.0f, g_unk0064f644, g_unk0064f644,
                                        g_unk0064f644, 0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                            SmartTextEx((unsigned char *)TTab[0x33d], 0.0f, g_unk0064f640, 1.0f, g_unk0064f644, g_unk0064f644,
                                        g_unk0064f644, 0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                        } else if (stage == 8) {
                            SmartTextEx((unsigned char *)TTab[0x3d], 0.0f, 0.0f, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0,
                                        g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                        } else if (stage == STATUS_STAGE_MISSION) {
                            if (StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                                red = green = blue = 255;
                                id = 0x31;
                            } else {
                                red = g_unk0064c9dc;
                                green = g_unk0064c9e0;
                                blue = g_unk0066a8c8;
                                id = 0x36;
                            }
                            SmartTextEx((unsigned char *)TTab[id], 0.0f, 0.0f, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0, red,
                                        green, blue, 1.7f, 1, NULL, 0, text_alpha);
                        } else {
                            SmartTextEx((unsigned char *)(stage == STATUS_STAGE_EPISODE1_COMPLETE   ? TTab[0x1fe]
                                                          : stage == STATUS_STAGE_EPISODE2_COMPLETE ? TTab[0x212]
                                                                                                    : TTab[0x226]),
                                        0.0f, g_unk0064f63c, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0, g_unk0064c9dc,
                                        g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                            SmartTextEx((unsigned char *)TTab[0x47], 0.0f, g_unk0064f640, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644,
                                        0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, text_alpha);
                        }
                    }
                }
                if (stage == STATUS_STAGE_MISSION) {
                    if (StatusPacket.step == 0) {
                        icons_alpha = 0.0f;
                    } else {
                        start = StatusPacket.phase_duration - 0.5f;
                        if (StatusPacket.phase_time < start) {
                            icons_alpha = 0.0f;
                        } else {
                            icons_alpha = (StatusPacket.phase_time - start) * 2.0f;
                        }
                    }
                    if (StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                        if (Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                            icons_alpha = 0.0f;
                        }
                        if (StatusPacket.phase_time < 0.75f) {
                            scale = 0.0f;
                            ratio = StatusPacket.phase_time * 1.4285715f;
                        } else {
                            start = StatusPacket.phase_duration - 0.75f;
                            if (StatusPacket.phase_time < start) {
                                ratio = 1.0f;
                                scale = (StatusPacket.phase_time - 0.75f) / (start - 0.75f);
                            } else {
                                scale = 1.0f;
                                ratio = 1.0f - (StatusPacket.phase_time - start) * (1.0f / 0.75f);
                            }
                        }
                        value = ratio;
                        if (StatusPacket.phase_time >= 0.75f) {
                            value = 1.0f;
                        }
                        total = StatusPacket.original_score;
                        IncreaseScore(&total, (StatusPacket.reward_score - StatusPacket.original_score) * scale, 0);
                        CoinTotal_Draw(total, (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(value * 16384.0f) + STATSPOS2Y, CoinTotalScale, 1,
                                       1.0f, 255, 191, 0);
                        t = Mission[CurrentMission->index].time - StatusPacket.elapsed_time;
                        if (t < 0.0f) {
                            t = 0.0f;
                        }
                        Text_MakeTime((1.0f - scale) * t, 0, 1, 1, text);
                        Text3D(text, 0.0f, -((STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(ratio * 16384.0f) + STATSPOS2Y), 1.0f, 0.6f, 0.6f,
                               0.6f, 0, 255, 191, 0);
                    }
                }
                break;
            case STATUS_STAGE_BONUS_COMPLETE:
                if (StatusPacket.step > 0 && StatusPacket.newly_completed != 0) {
                    if (StatusPacket.phase_time < 0.5f) {
                        t = StatusPacket.phase_time + StatusPacket.phase_time;
                    } else if (StatusPacket.phase_time < 3.5f) {
                        t = 1.0f;
                    } else {
                        t = 1.0f - (StatusPacket.phase_time - 3.5f) * 2.0f;
                    }
                    if (t > 0.0f) {
                        SmartTextEx((unsigned char *)TTab[0x45], 0.0f, g_unk0064f63c, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0,
                                    g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, t * 128.0f);
                    }
                }
                if (StatusPacket.step == 0) {
                    icons_alpha = 0.0f;
                } else if (StatusPacket.newly_completed == 0) {
                    icons_alpha = StatusPacket.phase_time / StatusPacket.phase_duration;
                } else {
                    start = StatusPacket.phase_duration - 0.5f;
                    if (StatusPacket.phase_time < start) {
                        icons_alpha = 0.0f;
                    } else {
                        icons_alpha = (StatusPacket.phase_time - start) * 2.0f;
                    }
                }
                break;
            case STATUS_STAGE_RED_BRICK:
                if (StatusPacket.step > 0) {
                    if (StatusPacket.phase_time < 1.0f) {
                        ratio = NU_SIN_LUT_F(StatusPacket.phase_time * 16384.0f);
                    } else {
                        start = StatusPacket.phase_duration - 1.0f;
                        if (StatusPacket.phase_time < start) {
                            ratio = 1.0f;
                        } else {
                            ratio = NU_SIN_LUT_F((1.0f - (StatusPacket.phase_time - start)) * 16384.0f);
                        }
                    }
                    SmartTextEx((unsigned char *)TTab[0x4f], 0.0f, 0.05f, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0,
                                g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, ratio * 128.0f);
                    rotation = 65536.0f * (NuFmod(GlobalTimer.time_elapsed, 4.0f) / 4.0f);
                    DrawPanel3DObjectNoAlpha(0.0f, ratio - 1.5f, 1.0f, 1.0f, 1.0f, 1.0f, NU_SIN_LUT(rotation * 2) * 1820.0f, rotation, 0,
                                             &WORLD->level_objects[0x1f2].special, 2);
                    SmartTextEx((unsigned char *)TTab[ExtrasCheats[StatusPacket.area->cheat_index].text_id], 0.0f,
                                1.5f + (0.5f - 1.5f) * ratio, 1.0f, g_unk0064f644, g_unk0064f644, g_unk0064f644, 0, 255, 255, 255, 1.7f, 1,
                                NULL, 0, 0x80);
                }
                break;
            case STATUS_STAGE_GOLD_BRICK:
                if (StatusPacket.step > 0 && StatusPacket.phase_time >= 1.0f &&
                    StatusPacket.phase_duration - 1.0f > StatusPacket.phase_time) {
                    count = Game.gold_bricks;
                    previous = StatusPacket.previous_gold_bricks;
                    remaining = count - previous - 1;
                    if (StatusPacket.phase_time < 2.0f) {
                        ratio = NU_SIN_LUT_F((StatusPacket.phase_time - 1.0f) * 16384.0f);
                    } else {
                        start = StatusPacket.phase_duration - 2.0f;
                        if (StatusPacket.phase_time < start) {
                            ratio = 1.0f;
                        } else {
                            ratio = NU_SIN_LUT_F((1.0f - (StatusPacket.phase_time - start)) * 16384.0f);
                        }
                    }
                    if (StatusPacket.phase_time < 2.0f) {
                        i = previous;
                    } else if (remaining * 2.5f + 2.0f > StatusPacket.phase_time) {
                        i = (StatusPacket.phase_time - 2.0f) * 0.4f + (previous + 1);
                    } else {
                        i = count;
                    }
                    sprintf(text, "%i/%i", i, GOLDBRICKPOINTS);
                    SmartTextEx((unsigned char *)text, 0.0f, ratio * (0.3f - 1.3f) + 1.3f, 1.0f, 1.5f, 1.5f, 1.5f, 0, 255, 255, 255, 1.7f,
                                1, NULL, 0, ratio * 128.0f);
                    rotation = 65536.0f * (NuFmod(GlobalTimer.time_elapsed, 4.0f) / 4.0f);
                    DrawPanel3DObjectNoAlpha(0.0f, ratio * (1.3f - 0.3f) - 1.3f, 1.0f, 1.0f, 1.0f, 1.0f, NU_SIN_LUT(rotation * 2) * 1820.0f,
                                             rotation, 0, &WORLD->level_objects[0x1f3].special, 2);
                    if (Game.gold_bricks > 60) {
                        CoinTotal_Draw(*StatusPacket.score, (STATSPOSY - STATSPOS2Y) * ratio + STATSPOS2Y, CoinTotalScale, 1, 1.0f, 255,
                                       191, 0);
                    }
                }
                if ((StatusPacket.step == 0 || StatusPacket.phase_time < 1.0f) && StatusPacket.mission_state != MISSION_STATE_NONE &&
                    Game.gold_bricks > StatusPacket.previous_gold_bricks) {
                    icons_alpha = 0.0f;
                }
                break;
            case STATUS_STAGE_BONUS_WIN:
                if (StatusPacket.step == 0) {
                    icons_alpha = 0.0f;
                } else {
                    if (StatusPacket.phase_time >= 0.5f) {
                        icons_alpha = 1.0f;
                    } else {
                        icons_alpha = StatusPacket.phase_time + StatusPacket.phase_time;
                    }
                    if (StatusPacket.phase_time < 2.0f && NuFmod(StatusPacket.phase_time, 0.2f) >= 0.1f) {
                        x = -0.675f;
                        if (StatusPacket.bonus_winner != 0) {
                            x = 0.675f;
                        }
                        SmartTextEx((unsigned char *)TTab[0x54], x, STATSPOSY, 1.0f, 0.7f, 0.7f, 0.7f,
                                    StatusPacket.bonus_winner != 0 ? 8 : 2, 0, 255, 0, 0.35f, 1, NULL, 0, icons_alpha * 128.0f);
                    }
                    DrawBonusScore(STATSPOSY, StatusPacket.player_active[0], StatusPacket.player_active[1], icons_alpha);
                }
                break;
            case STATUS_STAGE_BONUS_TIME:
            case 27:
                if (StatusPacket.step > 0) {
                    t = 0.0f;
                    if (StatusPacket.phase_time < 0.5f) {
                        value = StatusPacket.phase_time + StatusPacket.phase_time;
                    } else {
                        value = 1.0f;
                        if (StatusPacket.phase_time < 3.0f) {
                            t = 0.0f;
                        } else {
                            t = StatusPacket.phase_time - 3.0f;
                        }
                    }
                    text_alpha = value * 128.0f;
                    DrawBonusTime(&StatusPacket, 1.0f - (NU_COS_LUT_F(t * 32768.0f) + 1.0f) * 0.5f, text_alpha);
                }
                break;
            case STATUS_STAGE_ALL_MINIKITS:
                if (StatusPacket.step > 0) {
                    slide = 0.0f;
                    value = 0.0f;
                    index = 1;
                    if (StatusPacket.phase_time < 0.5f) {
                        value = StatusPacket.phase_time + StatusPacket.phase_time;
                    } else if (StatusPacket.phase_time < 3.5f) {
                        value = 1.0f;
                    } else if (StatusPacket.phase_time < 4.0f) {
                        slide = (StatusPacket.phase_time - 3.5f) * 2.0f;
                        value = 1.0f - slide;
                    } else if (StatusPacket.phase_time < 6.0f) {
                        slide = 1.0f;
                    } else if (StatusPacket.phase_time < 6.5f) {
                        index = 0;
                        slide = 1.0f - (StatusPacket.phase_time - 6.0f) * 2.0f;
                    }
                    if (slide > 0.0f) {
                        if (index != 0) {
                            y = (1.0f - NU_SIN_LUT_F(slide * 16384.0f)) * -0.5f;
                        } else {
                            y = 0.0f;
                        }
                        DrawPlayerIcon(6, 0.0f, y + 0.225f, 0.0f, 0.4f, 0x1c9, slide, slide, 1);
                        SmartTextEx((unsigned char *)TTab[CDataList[6].name_id], 0.0f, -0.1f, 1.0f, g_unk0064f5cc, g_unk0064f5cc,
                                    g_unk0064f5cc, 0, g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, 1.7f, 1, NULL, 0, slide * 128.0f);
                    }
                    if (value > 0.0f) {
                        Text3DEx((unsigned char *)TTab[0x4b], 0.0f, 0.225f, 1.0f, g_unk0064f648, g_unk0064f648, g_unk0064f648, 0,
                                 g_unk0064c9dc, g_unk0064c9e0, g_unk0066a8c8, value * 128.0f);
                    }
                }
                break;
            case STATUS_STAGE_PROMPT:
                if (StatusPacket.phase_time < 0.5f) {
                    Status_DrawPromptMenu(&StatusPacket, 0, NU_SIN_LUT_F((StatusPacket.phase_time + StatusPacket.phase_time) * 16384.0f));
                } else {
                    Status_DrawPromptMenu(&StatusPacket, 1, 1.0f);
                    DrawPlayerIconPrompts(StatusPacket.player_active[0], 0x2d6, 1.0f, -1, -1, -1, StatusPacket.player_active[1], 0x2d6,
                                          1.0f, -1, -1, -1);
                }
                break;
            case STATUS_STAGE_EXIT:
                if (StatusPacket.phase < StatusPacket.phase_count - 1 && StatusPacket.phase_time < 0.5f) {
                    Status_DrawPromptMenu(&StatusPacket, 0, 1.0f - (StatusPacket.phase_time + StatusPacket.phase_time));
                }
                break;
            case STATUS_STAGE_SUPER_STORY_TIME:
                if (StatusPacket.step > 0) {
                    if (StatusPacket.phase_time < 0.5f) {
                        t = StatusPacket.phase_time + StatusPacket.phase_time;
                        ratio = t;
                    } else {
                        ratio = 1.0f;
                        if (StatusPacket.phase_time < 4.5f) {
                            t = 1.0f;
                        } else {
                            t = 1.0f - (StatusPacket.phase_time - 4.5f) * 2.0f;
                        }
                    }
                    text_alpha = t * 128.0f;
                    CoinTotal_Draw(*StatusPacket.score, (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(ratio * 16384.0f) + STATSPOS2Y,
                                   CoinTotalScale, 1, 1.0f, 255, 191, 0);
                    if (StatusPacket.new_best_time != 0.0f) {
                        labels[0] = TTab[0x40];
                        red = 0;
                        green = 255;
                    } else {
                        labels[0] = TTab[0x48];
                        red = 255;
                        green = 0;
                    }
                    SmartTextEx((unsigned char *)labels[0], 0.0f, g_unk0066bd6c - StatusTimeStepY, 1.0f, 0.7f, 0.7f, 0.7f, 0, red, green, 0,
                                1.7f, 1, NULL, 0, text_alpha);
                    if (StatusPacket.new_best_time != 0.0f) {
                        if (StatusPacket.phase_time < 0.5f) {
                            t = 0.0f;
                        } else if (StatusPacket.phase_time < 4.0f) {
                            t = (StatusPacket.phase_time - 0.5f) * (1.0f / 3.5f);
                        } else {
                            t = 1.0f;
                        }
                        value = (StatusPacket.new_best_time - StatusPacket.previous_best_time) * t + StatusPacket.previous_best_time;
                    } else {
                        value = StatusPacket.superstory_time;
                    }
                    Text_MakeTime(value, 1, 1, 1, text);
                    Text3DEx((unsigned char *)text, 0.0f, g_unk0066bd6c, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255, text_alpha);
                    Text_MakeTime(StatusPacket.previous_best_time, 1, 1, 1, text);
                    NuStrCpy(text2, "(");
                    NuStrCat(text2, text);
                    NuStrCat(text2, ")");
                    Text3DEx((unsigned char *)text2, 0.0f, StatusTimeStepY + g_unk0066bd6c, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255,
                             text_alpha / 2);
                }
                break;
            case STATUS_STAGE_SUPER_STORY_SCORE:
                if (StatusPacket.step > 0) {
                    if (StatusPacket.phase_time < 0.5f) {
                        ratio = 1.0f;
                        t = StatusPacket.phase_time + StatusPacket.phase_time;
                    } else if (StatusPacket.phase_time < 4.5f) {
                        ratio = 1.0f;
                        t = 1.0f;
                    } else {
                        t = 1.0f - (StatusPacket.phase_time - 4.5f) * 2.0f;
                        ratio = t;
                    }
                    text_alpha = t * 128.0f;
                    if (StatusPacket.new_best_score != 0) {
                        labels[0] = TTab[0x41];
                        red = 0;
                        green = 255;
                    } else {
                        labels[0] = TTab[0x49];
                        red = 255;
                        green = 0;
                    }
                    SmartTextEx((unsigned char *)labels[0], 0.0f, g_unk0066bd70 - StatusTimeStepY, 1.0f, 0.7f, 0.7f, 0.7f, 0, red, green, 0,
                                1.7f, 1, NULL, 0, text_alpha);
                    if (StatusPacket.phase_time < 0.5f) {
                        t = 0.0f;
                    } else if (StatusPacket.phase_time < 4.0f) {
                        t = (StatusPacket.phase_time - 0.5f) * (1.0f / 3.5f);
                    } else {
                        t = 1.0f;
                    }
                    Text_MakeScore(StatusPacket.superstory_score * t, text2);
                    Text3DEx((unsigned char *)text2, 0.0f, g_unk0066bd70, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255, text_alpha);
                    Text_MakeScore(StatusPacket.previous_best_score, text2);
                    NuStrCpy(text, "(");
                    NuStrCat(text, text2);
                    NuStrCat(text, ")");
                    Text3DEx((unsigned char *)text, 0.0f, g_unk0066bd70 + StatusTimeStepY, 1.0f, 0.7f, 0.7f, 0.7f, 0, 255, 255, 255,
                             text_alpha / 2);
                } else {
                    ratio = 1.0f;
                }
                CoinTotal_Draw(*StatusPacket.score, (STATSPOSY - STATSPOS2Y) * NU_SIN_LUT_F(ratio * 16384.0f) + STATSPOS2Y, CoinTotalScale,
                               1, 1.0f, 255, 191, 0);
                break;
        }
        if (DrawGoldBrick_Stage != -1 && DrawGoldBrick_Phase != -1 && StatusPacket.phases[StatusPacket.phase] == DrawGoldBrick_Stage &&
            StatusPacket.step == DrawGoldBrick_Phase && (DrawGoldBrick_Stage != STATUS_STAGE_MINIKIT || StatusPacket.phase_time < 5.5f)) {
            scale = DrawGoldBrick_Stage == STATUS_STAGE_MINIKIT ? 5.5f : StatusPacket.phase_duration;
            rotation = 65536.0f * (NuFmod(GlobalTimer.time_elapsed, 4.0f) / 4.0f);
            tilt = NU_SIN_LUT(rotation * 2) * 1820.0f;
            start = scale * 0.25f;
            slide = scale * 0.75f;
            if (StatusPacket.phase_time < start) {
                ratio = NU_SIN_LUT_F(StatusPacket.phase_time / start * 16384.0f);
            } else if (StatusPacket.phase_time < slide) {
                ratio = 1.0f;
            } else {
                ratio = NU_SIN_LUT_F((1.0f - (StatusPacket.phase_time - slide) / (scale - slide)) * 16384.0f);
            }
            value = g_unk0064f634 * ratio;
            DrawPanel3DObjectNoAlpha(g_unk0064f62c, g_unk0064f630, 1.0f, value, value, value, tilt, rotation, 0,
                                     &WORLD->level_objects[0x1f3].special, 2);
            Text3DEx((unsigned char *)"+1", g_unk0064f62c, g_unk0064f630 - 0.15f, 1.0f, 0.5f, 0.5f, 0.5f, 0, 255, 0, 255, ratio * 128.0f);
        }
        if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_SAVE) {
            return;
        }
        if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_FADE) {
            value = 0.0f;
        } else if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_EXIT) {
            if (StatusPacket.phase_time < 1.0f) {
                value = 1.0f - StatusPacket.phase_time;
            } else {
                value = 0.0f;
            }
        } else if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_GOLD_BRICK && StatusPacket.step != 0) {
            if (StatusPacket.phase_time < 1.0f) {
                value = 1.0f - StatusPacket.phase_time;
            } else {
                start = StatusPacket.phase_duration - 1.0f;
                if (StatusPacket.phase_time >= start) {
                    value = (StatusPacket.phase_time - start) / (StatusPacket.phase_duration - start);
                } else {
                    value = 0.0f;
                }
            }
        } else {
            value = 1.0f;
        }
        if (value > 0.0f) {
            for (i = 0; i < 28; ++i) {
                if (g_unk0066b940[i] == 0) {
                    continue;
                }
                ratio = NU_SIN_LUT_F(value * 16384.0f);
                text_alpha = value * 128.0f;
                t = GameTimer.time_elapsed_mod_seconds;
                if (t > 0.25f) {
                    t = 0.0f;
                }
                slide = 1.0f - NuFabs(NU_COS_LUT_F(t * 32768.0f)) + 1.0f;
                switch (i) {
                    case STATUS_STAGE_COINS:
                        CoinTotal_Draw(*StatusPacket.score, (STATSPOSY - STATSPOS2Y) * ratio + STATSPOS2Y, CoinTotalScale, 1, 1.0f, 255,
                                       191, 0);
                        break;
                    case STATUS_STAGE_MINIKIT:
                        if (Game.area_save[StatusPacket.area_id].minikit_count > 0) {
                            DrawStatusMiniKit(g_unk0064f600, g_unk0064f608, g_unk0064f5fc, g_unk0064f5f8 * ratio, 1.0f,
                                              Game.area_save[StatusPacket.area_id].minikit_count, &StatusPacket, 0.0f);
                        } else {
                            scale = g_unk0064f614 * slide;
                            Text3DEx((unsigned char *)"?", g_unk0064f600, g_unk0064f618 + g_unk0064f608, g_unk0064f5fc, scale, scale, scale,
                                     0, 255, 255, 255, text_alpha);
                        }
                        if (Game.area_save[StatusPacket.area_id].minikit_count == StatusPacket.minikit_max) {
                            Text3DEx((unsigned char *)"$", g_unk0064f600, g_unk0064f628 + g_unk0064f608, 1.0f, g_unk0064f624, g_unk0064f624,
                                     g_unk0064f624, 0, 255, 0, 127, text_alpha);
                        } else {
                            sprintf(text, "%i/%i", Game.area_save[StatusPacket.area_id].minikit_count, StatusPacket.minikit_max);
                            Text3DEx((unsigned char *)text, g_unk0064f600, g_unk0064f60c + g_unk0064f608, 1.0f, g_unk0064f610,
                                     g_unk0064f610, g_unk0064f610, 0, 255, 0, 127, text_alpha);
                        }
                        break;
                    case STATUS_STAGE_BONUS_WIN:
                        DrawBonusScore(STATSPOSY, StatusPacket.player_active[0], StatusPacket.player_active[1], value);
                        break;
                    case STATUS_STAGE_BONUS_TIME:
                    case 27:
                        DrawBonusTime(&StatusPacket, 1.0f, text_alpha);
                        break;
                    case STATUS_STAGE_MISSION:
                        if (StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                            CoinTotal_Draw(*StatusPacket.score, STATSPOSY, CoinTotalScale, 1, value, 255, 191, 0);
                        }
                        break;
                }
            }
        }
        if (StatusDrawPlayerIcons != 0) {
            Status_DrawPlayerIcons(&StatusPacket, icons_y, icons_alpha >= 0.0f ? icons_alpha : value);
        }
    } else {
        slide = g_unk0064f5c0 - GameTimer.time_elapsed;
        if (slide < 0.0f) {
            slide = 0.0f;
        }
        Text_MakeTime(slide, 0, 0, 0, text);
        Text3D(text, NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed, 0.432f) / 0.432f)) * 0.01f,
               NU_SIN_LUT_F(65536.0f * (NuFmod(GameTimer.time_elapsed, 0.5f) / 0.5f)) * 0.01f, 1.0f, 1.0f, 1.0f, 1.0f, 0, 255, 191, 0);
    }
}

extern "C" {

    /* Goes on from the screen: to the next area, or back to the hub with exit set. */
    void FinishStatusPacket(int exit) {
        RememberPlayerIDs(1, StatusPacket.player_models[0], StatusPacket.player_models[1]);
        new_level = 0xb0;
        if (exit == 0 &&
            (StatusPacket.super_bonus != 0 || StatusPacket.unknown_a7 != 0 || StatusPacket.mission_state != MISSION_STATE_NONE)) {
            new_level = FUN_00476c00(AData[StatusPacket.area_id].levels[0]);
            grab_screen_image = 1;
            ResetBits = -1;
            if (StatusPacket.mission_state != MISSION_STATE_NONE) {
                InitMission(CurrentMission->index);
                new_level = CurrentMission->level;
            }
        } else if (exit == 0 && StatusPacket.next_area != -1) {
            new_level = AData[StatusPacket.next_area].levels[0];
            if ((AData[StatusPacket.next_area].flags & 2) != 0) {
                grab_screen_image = 1;
            } else {
                g_unk0066a33c = 1;
            }
        } else if (StatusPacket.super_story != 0 || (StatusPacket.area_id == SUPER_BONUS_AREA && StatusPacket.free_play == 0)) {
            new_level = 0xb2;
            grab_screen_image = 1;
            g_unk0066b3c4 = 1;
            g_unk0066b3e0 = 1;
            g_unk0066b3c8 = 1;
            if (StatusPacket.episode_id != -1) {
                g_unk00661be0 = StatusPacket.episode_id;
            } else {
                g_unk00661be0 = 0;
            }
        }
        if (new_level == 0xb0 && StatusPacket.mission_state != MISSION_STATE_NONE && CurrentMission != NULL) {
            hub_from_mission = CurrentMission->index;
        }
        NuSoundStopRumble();
    }

    void UpdateAchievements(int unused) {
        int i;

        for (i = 0; i <= 2; ++i) {
            EpisodeComplete(i, NULL);
        }
        CountMissionsComplete();
    }

    void UpdateStatusPacket(void) {
        NUVEC position;
        char text[256];
        char *message;
        float elapsed = FRAMETIME;
        float old_time;
        float when;
        float target;
        int selected = 0;
        int up = 0;
        int down = 0;
        i64 reward;
        int button;
        int amount;
        int limit;
        int count;
        int i;

        CoinTotalScale = SeekLinearF(CoinTotalScale, 1.0f, FRAMETIME * 3.0f);
        DrawGoldBrick_Stage = -1;
        DrawGoldBrick_Phase = -1;
        if (GAMEDEMO != 0) {
            switch (GAMEDEMO) {
                case 1:
                    if (Fade == -0.1f && new_level == -1) {
                        for (i = 0; i < 2; ++i) {
                            if (selected || up || down) {
                                break;
                            }
                            if (StatusPacket.player_active[i] != 0) {
                                if ((GamePad[i].buttons_pressed & g_unk0370fd0c) != 0) {
                                    selected = 1;
                                } else if ((GamePad[i].left_pressed & 0x1000) != 0 || (GamePad[i].buttons_pressed & 0x1000) != 0) {
                                    up = 1;
                                } else if ((GamePad[i].left_pressed & 0x4000) != 0 || (GamePad[i].buttons_pressed & 0x4000) != 0) {
                                    down = 1;
                                }
                            }
                        }
                        if (selected) {
                            PlaySfx("MenuSelect", NULL);
                            switch (StatusDemoOption) {
                                case 0:
                                    GAMEDEMO = 2;
                                    new_level = 0xb0;
                                    new_level_from_menu = 1;
                                    CollectDemoCharacters();
                                    break;
                                case 1:
                                    SendMessageA(pc_hwnd, 0x10, 0, 0);
                                    break;
                            }
                        } else if (up) {
                            if (StatusDemoOption > 0) {
                                --StatusDemoOption;
                                PlaySfx("MenuMove", NULL);
                            }
                        } else if (down) {
                            if (StatusDemoOption < 1) {
                                ++StatusDemoOption;
                                PlaySfx("MenuMove", NULL);
                            }
                        }
                    }
                    break;
                case 2:
                    if (GameTimer.time_elapsed >= 8.0f) {
                        SendMessageA(pc_hwnd, 0x10, 0, 0);
                    }
                    break;
            }
            return;
        }
        if (StatusPacket.newly_completed == 0 || StatusPacket.area_id != 0) {
            button = g_unk0064f714 != 0 ? GAMEPAD_JUMP : g_unk0370fd0c;
            if ((StatusPacket.player_active[0] != 0 && (GamePad[0].buttons_pressed & button) != 0) ||
                (StatusPacket.player_active[1] != 0 && (GamePad[1].buttons_pressed & button) != 0)) {
                switch (StatusPacket.phases[StatusPacket.phase]) {
                    case STATUS_STAGE_NEW_CHARACTERS:
                        if (StatusPacket.step == 0) {
                            StatusPacket.step = 1;
                        }
                        while (StatusNewCharacterIds[StatusPacket.step - 1] != -1) {
                            AddToCollection(StatusNewCharacterIds[StatusPacket.step - 1]);
                            ++StatusPacket.step;
                        }
                        NextStatusPhase(&StatusPacket);
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_TRUE_JEDI:
                    case STATUS_STAGE_TRUE_JEDI_SCORE:
                    case 7:
                    case 8:
                    case STATUS_STAGE_EPISODE1_COMPLETE:
                    case STATUS_STAGE_EPISODE2_COMPLETE:
                    case STATUS_STAGE_EPISODE3_COMPLETE:
                    case STATUS_STAGE_AREA_COMPLETE:
                    case STATUS_STAGE_RED_BRICK:
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_ALL_MINIKITS:
                        AddToCollection(6);
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_MISSION:
                        if (StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                            *StatusPacket.score = StatusPacket.reward_score;
                        }
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_GOLD_BRICK:
                        if (Game.gold_bricks <= 60) {
                            NextStatusPhase(&StatusPacket);
                            return;
                        }
                        break;
                    case STATUS_STAGE_COINS:
                        IncreaseScore(StatusPacket.score, StatusPacket.coins_remaining[0] + StatusPacket.coins_remaining[1], 0);
                        StatusPacket.coins_remaining[0] = 0;
                        StatusPacket.coins_remaining[1] = 0;
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_MINIKIT:
                        currentminikit += StatusNewMinikitCount;
                        if (StatusPacket.new_minikit_complete != 0 &&
                            (StatusPacket.step != 6 || StatusPacket.phase_time < StatusPacket.phase_duration)) {
                            IncreaseScore(StatusPacket.score, 50000, 0);
                        }
                        NextStatusPhase(&StatusPacket);
                        return;
                    case STATUS_STAGE_SUPER_STORY_COMPLETE:
                        NextStatusPhase(&StatusPacket);
                        break;
                    case STATUS_STAGE_SUPER_STORY_TIME:
                        *StatusPacket.score = StatusPacket.time_reward_score;
                        NextStatusPhase(&StatusPacket);
                        break;
                    case STATUS_STAGE_SUPER_STORY_SCORE:
                        *StatusPacket.score = StatusPacket.final_reward_score;
                        NextStatusPhase(&StatusPacket);
                        break;
                }
            }
        }
        if (StatusPacket.player_count != 0) {
            switch (StatusPacket.phases[StatusPacket.phase]) {
                case STATUS_STAGE_COINS:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 1.0f;
                            StatusDrawPlayerIcons = 1;
                            break;
                        case 1:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                StatusPacket.step = 2;
                            }
                            break;
                        case 2:
                            StatusPacket.unknown_93 = 0;
                            for (i = 0; i < 2; ++i) {
                                if (StatusPacket.coins_remaining[i] > 0) {
                                    limit = 100;
                                    count = 30;
                                    while (StatusPacket.coins_remaining[i] >= limit) {
                                        limit *= 10;
                                        count *= 10;
                                    }
                                    amount = count * elapsed;
                                    if (amount > StatusPacket.coins_remaining[i]) {
                                        amount = StatusPacket.coins_remaining[i];
                                    } else if (amount < 1) {
                                        amount = 1;
                                    }
                                    StatusPacket.coins_remaining[i] -= amount;
                                    IncreaseScore(StatusPacket.score, amount, 0);
                                    if (StatusPacket.coins_remaining[i] != 0) {
                                        continue;
                                    }
                                }
                                ++StatusPacket.unknown_93;
                            }
                            PlaySfx("PickupCoin", NULL);
                            if (StatusPacket.unknown_93 == 2) {
                                StatusPacket.step = 3;
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 1.0f;
                                if (StatusPacket.coins_total[0] + StatusPacket.coins_total[1] == 0) {
                                    PlaySfx("MenuNoEntry", NULL);
                                } else {
                                    PlaySfx("Shop_BuyCheat", NULL);
                                }
                            }
                            break;
                        case 3:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_MINIKIT:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusNewMinikitCount = StatusPacket.new_minikits;
                            if (StatusNewMinikitCount > 0) {
                                currentminikit = Game.area_save[StatusPacket.area_id].minikit_count - StatusNewMinikitCount;
                            } else {
                                currentminikit = Game.area_save[StatusPacket.area_id].minikit_count;
                            }
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 1.0f;
                            StatusPacket.step = 1;
                            break;
                        case 1:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                StatusPacket.phase_time = 0.0f;
                                if (StatusNewMinikitCount == 0) {
                                    PlaySfx("TrueJedi_NOT", NULL);
                                    StatusPacket.phase_duration = 1.0f;
                                    StatusPacket.step = 4;
                                    g_unk0066b95c = 0.0f;
                                } else {
                                    StatusPacket.phase_duration = 0.5f;
                                    StatusPacket.step = 2;
                                    slideseek = 1.0f;
                                }
                            }
                            break;
                        case 2:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = g_unk0064f5d8;
                                StatusPacket.step = 3;
                                PlaySfx("Jp_Ana_Jump", NULL);
                            }
                            break;
                        case 3:
                            if (StatusNewMinikitCount > 0) {
                                old_time = StatusPacket.phase_time;
                                StatusPacket.phase_time += elapsed;
                                when = StatusPacket.phase_duration - jibberlen;
                                if (old_time < when && StatusPacket.phase_time >= when) {
                                    NewStatusRumbleBuzz(-1, 0.0f, 0.1f, 0);
                                    PlaySfx("MK-Panel", NULL);
                                }
                                if (UpdateNewMiniKits(&StatusPacket) == 1) {
                                    StatusPacket.phase_time = 0.0f;
                                    if (currentminikit >= StatusPacket.minikit_count) {
                                        StatusPacket.phase_duration = 1.0f;
                                        StatusPacket.step = 4;
                                        g_unk0066b95c = 0.0f;
                                    } else {
                                        StatusPacket.phase_duration = 0.5f;
                                        StatusPacket.step = 2;
                                    }
                                }
                            } else {
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 3.0f;
                                StatusPacket.step = 4;
                                g_unk0066b95c = 0.0f;
                            }
                            if (StatusPacket.step == 4) {
                                if (StatusPacket.new_minikit_complete != 0) {
                                    StatusPacket.step = 6;
                                    StatusPacket.phase_duration = 1.0f;
                                } else {
                                    PlaySfx("TrueJedi_NOT", NULL);
                                }
                            }
                            break;
                        case 4:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            }
                            break;
                        case 6:
                            SetDrawGoldBrick(&StatusPacket);
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                if (old_time < StatusPacket.phase_duration) {
                                    AddStatusMiniKitParts();
                                    NewStatusRumbleBuzz(-1, 1.0f, 0.1f, 0);
                                    PlaySfx("Explode1", NULL);
                                } else if (FindGameMsgsWithID(5, 0) == 0) {
                                    PlaySfx("Shop_BuyCheat", NULL);
                                    NextStatusPhase(&StatusPacket);
                                }
                            } else if (GameTimer.update_count % 6 < 3 && (GameTimer.update_count - 1) % 6 >= 3) {
                                NewStatusRumbleBuzz(-1, 0.0f, 0.0f, 1);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_TRUE_JEDI:
                case STATUS_STAGE_TRUE_JEDI_SCORE:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 1.0f;
                            break;
                        case 1:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                StatusPacket.step = 2;
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 3.0f;
                                StatusPacket.buildup_percent = 0.0f;
                                g_unk0064f638 = 5.0f;
                            }
                            break;
                        case 2:
                            SetDrawGoldBrick(&StatusPacket);
                            if (StatusPacket.buildup_done == 0) {
                                target = StatusPacket.buildup_coins * 100.0f / StatusPacket.buildup_target;
                                if (target > 99.0f) {
                                    target = 99.0f;
                                }
                            } else {
                                target = 100.0f;
                            }
                            StatusPacket.phase_time += elapsed;
                            StatusPacket.buildup_percent += 100.0f / StatusPacket.phase_duration * elapsed;
                            if (StatusPacket.buildup_percent > target) {
                                StatusPacket.buildup_percent = target;
                            } else if (StatusPacket.buildup_percent >= g_unk0064f638) {
                                PlaySfx("Status_GoldBarDec", NULL);
                                g_unk0064f638 += 10.0f;
                            }
                            if (StatusPacket.phase_time > StatusPacket.phase_duration) {
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 1.0f;
                                if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_TRUE_JEDI_SCORE) {
                                    StatusPacket.step = 6;
                                    PlaySfx("TrueJedi_NOT", NULL);
                                } else {
                                    StatusPacket.step = 3;
                                    PlaySfx("TrueJedi_100pc", NULL);
                                }
                            }
                            break;
                        case 3:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 1.0f;
                                StatusPacket.step = 6;
                                g_unk0066b95c = 0.0f;
                            }
                            break;
                        case 6:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_NEW_CHARACTERS:
                    StatusPacket.phase_time += elapsed;
                    if (StatusPacket.step == 0) {
                        StatusPacket.phase_duration = 1.0f;
                        if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                            StatusPacket.step = 1;
                            if (StatusNewCharacterIds[0] == -1) {
                                PlaySfx("MenuNoEntry", NULL);
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                                NextStatusPhase(&StatusPacket);
                            } else {
                                StatusPacket.phase_time = 0.0f;
                                StatusPacket.phase_duration = 3.0f;
                            }
                        }
                    } else if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                        AddToCollection(StatusNewCharacterIds[StatusPacket.step - 1]);
                        PlaySfx("LegoClicks", NULL);
                        ++StatusPacket.step;
                        StatusPacket.phase_time = 0.0f;
                        StatusPacket.phase_duration = 3.0f;
                        if (StatusNewCharacterIds[StatusPacket.step - 1] == -1) {
                            NextStatusPhase(&StatusPacket);
                        }
                    }
                    break;
                case 6:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 1.0f;
                            break;
                        case 1:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            }
                            break;
                    }
                    break;
                case 7:
                case 8:
                case STATUS_STAGE_EPISODE1_COMPLETE:
                case STATUS_STAGE_EPISODE2_COMPLETE:
                case STATUS_STAGE_EPISODE3_COMPLETE:
                case STATUS_STAGE_AREA_COMPLETE:
                case STATUS_STAGE_SUPER_STORY_COMPLETE:
                case STATUS_STAGE_MISSION:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 4.0f;
                            break;
                        case 1:
                            SetDrawGoldBrick(&StatusPacket);
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_MISSION &&
                                    StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                                    *StatusPacket.score = StatusPacket.reward_score;
                                }
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_MISSION &&
                                    StatusPacket.mission_state == MISSION_STATE_TIME_UP) {
                                    PlaySfx("MenuNoEntry", NULL);
                                } else {
                                    PlaySfx("StatusAward", NULL);
                                }
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            } else if (StatusPacket.phases[StatusPacket.phase] == STATUS_STAGE_MISSION &&
                                       StatusPacket.mission_state == MISSION_STATE_COMPLETE) {
                                when = StatusPacket.phase_duration - 0.75f;
                                if (old_time < when && StatusPacket.phase_time >= when) {
                                    CoinTotalScale = 1.5f;
                                    NewStatusRumbleBuzz(-1, 0.0f, 0.1f, 0);
                                    PlaySfx("Shop_BuyCheat", NULL);
                                } else if (StatusPacket.phase_time >= 0.75f && StatusPacket.phase_time < when) {
                                    PlaySfx("PickupCoin", NULL);
                                }
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_RED_BRICK:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 5.0f;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.75f && StatusPacket.phase_time >= 0.75f) {
                                PlaySfx("TrueJedi_100pc", NULL);
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_GOLD_BRICK:
                    count = Game.gold_bricks - StatusPacket.previous_gold_bricks - 1;
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = count * 2.5f + 7.0f;
                            cointotal_i_obj[0] = cointotal_i_obj[1] = 0x1e5;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                                break;
                            }
                            for (i = 0; i <= count; ++i) {
                                when = i * 2.5f + 2.0f;
                                if (old_time < when && StatusPacket.phase_time >= when) {
                                    PlaySfx("TrueJedi_100pc", NULL);
                                    NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                                    amount = StatusPacket.previous_gold_bricks + i + 1;
                                    sprintf(text, "%i/%i", amount, GOLDBRICKPOINTS);
                                    AddFancyMessage(text, 0.0f, 0.3f, 0.75f, 1.25f, 1, 1);
                                    position.x = 0.0f;
                                    position.y = 0.0375f;
                                    position.z = 1.0f;
                                    if (StatusPacket.gold_brick_messages[i] == 0x4d) {
                                        NuStrCpy(text, TTab[StatusPacket.gold_brick_messages[i]]);
                                        NuStrCat(text, " - ");
                                        NuStrCat(text, TTab[StatusPacket.free_play != 0 ? 0x338 : 0x337]);
                                        message = text;
                                    } else {
                                        message = TTab[StatusPacket.gold_brick_messages[i]];
                                    }
                                    AddGameMessage(message, &position, 0.7f, &position, 0.7f, 255, 0, 127, 0x4020, 2.0f);
                                    if (amount > 60) {
                                        IncreaseScore(StatusPacket.score, 100000, 0);
                                        CoinTotalScale = 1.5f;
                                        PlaySfx("Shop_BuyCheat", NULL);
                                        Text_MakeScore(100000, text);
                                        AddFancyMessage(text, 0.0f, -STATSPOSY, 0.5f, 1.25f, 0, 0);
                                    }
                                }
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_BONUS_WIN:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 4.0f;
                            StatusDrawPlayerIcons = 1;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 2.0f && StatusPacket.phase_time >= 2.0f) {
                                PlaySfx("TrueJedi_100pc", NULL);
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                                ++BonusScore[StatusPacket.bonus_winner];
                                sprintf(text, "%i", BonusScore[StatusPacket.bonus_winner]);
                                if (StatusPacket.bonus_winner == 0) {
                                    position.x = -0.015f;
                                    gamemsg_align = 8;
                                } else {
                                    position.x = 0.015f;
                                    gamemsg_align = 2;
                                }
                                position.y = STATSPOSY;
                                position.z = 1.0f;
                                AddGameMessage(text, &position, 0.7f, &position, 2.1f, 255, 255, 255, 0x4028, 1.0f);
                            } else if (StatusPacket.phase_time < 2.0f && NuFmod(old_time, 0.2f) < 0.1f &&
                                       NuFmod(StatusPacket.phase_time, 0.2f) >= 0.1f) {
                                PlaySfx("PickupHeart", NULL);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_BONUS_TIME:
                case 27:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 4.0f;
                            break;
                        case 1:
                            SetDrawGoldBrick(&StatusPacket);
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                if (StatusPacket.new_best_time != 0.0f) {
                                    PlaySfx("StatusAward", NULL);
                                } else {
                                    PlaySfx("MenuNoEntry", NULL);
                                }
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_BONUS_COMPLETE:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = StatusPacket.newly_completed != 0 ? 4.0f : 0.5f;
                            StatusDrawPlayerIcons = 1;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            } else if (StatusPacket.newly_completed != 0 && old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                PlaySfx("StatusAward", NULL);
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_ALL_MINIKITS:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 6.5f;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                PlaySfx("StatusAward", NULL);
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            } else if (old_time < 4.0f && StatusPacket.phase_time >= 4.0f) {
                                PlaySfx("Char_Icon_App", NULL);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_PROMPT:
                    StatusPacket.phase_time += elapsed;
                    if (StatusPacket.phase_time >= 0.5f) {
                        for (i = 0; i < 2; ++i) {
                            if (selected) {
                                break;
                            }
                            if (StatusPacket.player_active[i] != 0) {
                                if ((GamePad[i].buttons_pressed & g_unk0370fd0c) != 0) {
                                    selected = 1;
                                } else if ((StatusPacket.free_play == 0 && StatusPacket.continue_story != 0 &&
                                            (StatusPacket.next_area == -1 || (StatusPacket.area->flags & 2) != 0 ||
                                             Game.area_save[StatusPacket.next_area].unlocked != 0)) ||
                                           StatusPacket.super_bonus != 0 || StatusPacket.unknown_a7 != 0 ||
                                           StatusPacket.mission_state != MISSION_STATE_NONE) {
                                    if (status_prompt > 0 &&
                                        ((GamePad[i].left_pressed & 0x1000) != 0 || (GamePad[i].buttons_pressed & 0x1000) != 0)) {
                                        PlaySfx("MenuMove", NULL);
                                        --status_prompt;
                                    } else if (status_prompt < 1 &&
                                               ((GamePad[i].left_pressed & 0x4000) != 0 || (GamePad[i].buttons_pressed & 0x4000) != 0)) {
                                        PlaySfx("MenuMove", NULL);
                                        ++status_prompt;
                                    }
                                }
                            }
                        }
                        if (selected) {
                            if (StatusPacket.continue_story != 0 && StatusPacket.next_area != -1 && (StatusPacket.area->flags & 2) == 0 &&
                                Game.area_save[StatusPacket.next_area].unlocked == 0) {
                                StatusPacket.exit = 1;
                            } else {
                                StatusPacket.exit = status_prompt;
                            }
                            NextStatusPhase(&StatusPacket);
                            PlaySfx("MenuSelect", NULL);
                            StatusPacket.phase_duration = 1.0f;
                        }
                    }
                    break;
                case STATUS_STAGE_EXIT:
                    StatusPacket.phase_time += elapsed;
                    if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                        NextStatusPhase(&StatusPacket);
                        if (StatusPacket.phase < StatusPacket.phase_count - 1) {
                            StatusPacket.phase_duration = 0.1f;
                        } else {
                            FinishStatusPacket(StatusPacket.exit);
                        }
                    }
                    break;
                case STATUS_STAGE_SAVE:
                    if (StatusPacket.save_step == 3) {
                        StatusPacket.phase_time += elapsed;
                        if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                            if (StatusPacket.super_story != 0 || StatusPacket.exit != 0 || StatusPacket.free_play != 0 ||
                                StatusPacket.mission_state != MISSION_STATE_NONE) {
                                NextStatusPhase(&StatusPacket);
                            } else {
                                FinishStatusPacket(0);
                            }
                        }
                    } else if (StatusPacket.save_step == 0) {
                        StatusPacket.save_step = 1;
                        if (TriggerAutoSave() == 0) {
                            StatusPacket.save_step = 3;
                            NewMenu(1000, -1, -1);
                        }
                    } else if (DAT_006c9578 == 0) {
                        StatusPacket.save_step = 3;
                    }
                    break;
                case STATUS_STAGE_FADE:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 0.6f;
                            break;
                        case 1:
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                FinishStatusPacket(StatusPacket.exit);
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_SUPER_STORY_TIME:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 5.0f;
                            StatusPacket.original_score = *StatusPacket.score;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                *StatusPacket.score = StatusPacket.time_reward_score;
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                if (StatusPacket.new_best_time != 0.0f) {
                                    PlaySfx("StatusAward", NULL);
                                } else {
                                    PlaySfx("MenuNoEntry", NULL);
                                }
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            }
                            if (StatusPacket.new_best_time != 0.0f) {
                                if (old_time < 4.0f && StatusPacket.phase_time >= 4.0f) {
                                    CoinTotalScale = 1.5f;
                                    NewStatusRumbleBuzz(-1, 0.0f, 0.1f, 0);
                                    PlaySfx("Shop_BuyCheat", NULL);
                                }
                                if (StatusPacket.phase_time >= 4.5f) {
                                    *StatusPacket.score = StatusPacket.time_reward_score;
                                } else if (StatusPacket.phase_time >= 0.5f && StatusPacket.phase_time < 4.0f) {
                                    target = NU_SIN_LUT_F((StatusPacket.phase_time - 0.5f) / 3.5f * 16384.0f);
                                    reward = (StatusPacket.time_reward_score - StatusPacket.original_score) * target;
                                    *StatusPacket.score = StatusPacket.original_score;
                                    IncreaseScore(StatusPacket.score, reward, 0);
                                    if ((int)(StatusPacket.phase_time * 5.0f) != (int)(old_time * 5.0f)) {
                                        PlaySfx("PickupCoin", NULL);
                                    }
                                }
                            }
                            break;
                    }
                    break;
                case STATUS_STAGE_SUPER_STORY_SCORE:
                    switch (StatusPacket.step) {
                        case 0:
                            StatusPacket.step = 1;
                            StatusPacket.phase_time = 0.0f;
                            StatusPacket.phase_duration = 5.0f;
                            StatusPacket.original_score = *StatusPacket.score;
                            break;
                        case 1:
                            old_time = StatusPacket.phase_time;
                            StatusPacket.phase_time += elapsed;
                            if (StatusPacket.phase_time >= StatusPacket.phase_duration) {
                                *StatusPacket.score = StatusPacket.final_reward_score;
                                NextStatusPhase(&StatusPacket);
                            } else if (old_time < 0.5f && StatusPacket.phase_time >= 0.5f) {
                                if (StatusPacket.new_best_score != 0) {
                                    PlaySfx("StatusAward", NULL);
                                } else {
                                    PlaySfx("MenuNoEntry", NULL);
                                }
                                NewStatusRumbleBuzz(-1, 0.6f, 0.0f, 0);
                            }
                            if (StatusPacket.final_reward_score != StatusPacket.original_score) {
                                if (old_time < 4.0f && StatusPacket.phase_time >= 4.0f) {
                                    CoinTotalScale = 1.5f;
                                    NewStatusRumbleBuzz(-1, 0.0f, 0.1f, 0);
                                    PlaySfx("Shop_BuyCheat", NULL);
                                }
                                if (StatusPacket.phase_time >= 4.0f) {
                                    *StatusPacket.score = StatusPacket.final_reward_score;
                                } else if (StatusPacket.phase_time >= 0.5f && StatusPacket.phase_time < 4.0f) {
                                    target = 1.0f - NU_COS_LUT_F((StatusPacket.phase_time - 0.5f) / 3.5f * 16384.0f);
                                    reward = target * (StatusPacket.final_reward_score - StatusPacket.original_score);
                                    *StatusPacket.score = StatusPacket.original_score;
                                    IncreaseScore(StatusPacket.score, reward, 0);
                                    if ((int)(StatusPacket.phase_time * 5.0f) != (int)(old_time * 5.0f)) {
                                        PlaySfx("PickupCoin", NULL);
                                    }
                                }
                            }
                            break;
                    }
                    break;
            }
        }
        StatusRumbleUpdate();
        if (StatusPacket.player_count == 0 && GameTimer.time_elapsed >= 5.0f) {
            FinishStatusPacket(0);
        }
    }
}
