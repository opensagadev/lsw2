// from saga-pc src/legoapi/timing.cpp
extern "C" {
#include "gameapi/gui/gamemenu/apimenu.h"
#include "legoapi/areas.h"
#include "legoapi/cutscenes.h"
#include "legoapi/gamemessages.h"
#include "legoapi/levels.h"
#include "legoapi/screen.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/players.h"
#include "nu2api/numath/nufloat.h"

    extern int DoubleScore;
    extern float DoubleScoreTime;
    extern float JoinInTime;
    extern int g_unk0066bedc;
    extern float g_unk03706510;
}

int GetMenuID(void);

extern "C" {

    void ResetTimer(TIMER *timer, float reset_time) {
        timer->last_time_elapsed = reset_time;
        timer->time_elapsed = reset_time;
        timer->time_elapsed_mod_seconds = NuFmod(reset_time, 1.0f);
        timer->update_count = 0;
    }

    void UpdateTimer(TIMER *timer) {
        timer->last_time_elapsed = timer->time_elapsed;
        timer->time_elapsed += FRAMETIME;
        timer->time_elapsed_mod_seconds += FRAMETIME;
        while (timer->time_elapsed_mod_seconds >= 1.0f) {
            timer->time_elapsed_mod_seconds -= 1.0f;
        }
        ++timer->update_count;
    }

    /* Moves on all the clocks. */
    void GameTiming(void) {
        float target;

        if (Paused != 0) {
            if (screendump == 0) {
                UpdateTimer(&PauseTimer);
            }
            DoubleScoreTime = 0.0f;
        } else {
            Game.game_time += FRAMETIME;
            UpdateTimer(&GameTimer);
            UpdateTimer(&g_unk0370b0b0);
            UpdateTimer(&AreaTimer);
            JoinInTime += FRAMETIME;
            ++g_unk0066bedc;
            if (CUTSTOPGAME != 0) {
                DoubleScoreTime = 0.0f;
            } else {
                if ((WORLD->current_level->flags & 2) != 0 && pause_rndr_on == 0 && (Player[0] != NULL || Player[1] != NULL)) {
                    UpdateTimer(&GamePlayTimer);
                    UpdateTimer(&g_unk036f6100);
                    if (BonusWinner == -1) {
                        UpdateTimer(&BonusTimer);
                    }
                    if (WORLD->episode_index != -1) {
                        Game.episode_save[WORLD->episode_index].time += FRAMETIME;
                    }
                    if ((WORLD->current_level->flags & 0x200) != 0) {
                        UpdateTimer(&SuperStoryTimer);
                        if (SuperStoryTimer.time_elapsed > 36000.0f) {
                            ResetTimer(&SuperStoryTimer, 36000.0f);
                        }
                    }
                    if (MissionMode == 1 && WORLD->area_index != -1 && (WORLD->area->flags & 0x10) != 0) {
                        float limit = Game.mission_times[CurrentMission->index];

                        if (limit == 0.0f) {
                            limit = Mission[CurrentMission->index].time;
                        }
                        UpdateTimer(&MissionTimer);
                        if (MissionTimer.time_elapsed >= limit) {
                            EndMission(3);
                        }
                    }
                }
                UpdateGameMessages();
                target = DoubleScore != 0 && GetMenuID() == -1 ? 1.0f : 0.0f;
                DoubleScoreTime = SeekLinearF(DoubleScoreTime, target, FRAMETIME);
            }
        }
        UpdateTimer(&GlobalTimer);
        UpdateTimer(&g_unk036f6070);
        menu_flash = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.2f) < 0.1f;
        UpdateStats();
        MainRenderTime = SeekLinearF(MainRenderTime, g_unk03706510, FRAMETIME);
        qrand();
    }
}
