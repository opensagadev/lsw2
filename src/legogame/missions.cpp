// from saga-pc src/legogame/missions.cpp
extern "C" {
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nuvec.h"
}

#include "legoapi/cheats.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "legogame/game.h"
#include "legogame/game_obj.h"
#include "legogame/hub.h"
#include "legogame/missions.h"

#define MISSION_COUNT 10
#define MENU_END_MISSION 20

int GetMenuID(void);

extern "C" {
    extern TIMER BonusTimer;
    extern int BonusWinFlag;
    extern float JoinInTime;
    extern float MAPEPISODETITLEY;
    extern float MissionIconScale[MISSION_COUNT];
    extern float MissionIconX[MISSION_COUNT];
    extern float MissionIconTargetX[MISSION_COUNT];
    extern float MissionsAlpha;
    extern int map_mission;
    extern float MenuAlpha;
    extern GAMEOBJECT *player;

    void TurnCheatsOff(int a);
    void SetBonusWinner(int winner);
}

extern "C" void EndMissionsMenu(void) {
    LevLock[3] = 1;
    LevTime[3] = 0.6f;
    MenuSaveMemory(&GameMenu[GameMenuLevel]);
    MenuReset();
    JoinInTime = 0.0f;
}

extern "C" {
    MISSIONDATA Mission[10] = {
        {3, 3, 35, 301, 250000, 50000, 180},   {51, 12, 36, 304, 250000, 50000, 180},  {11, 23, 37, 307, 250000, 50000, 180},
        {18, 34, 38, 310, 250000, 50000, 180}, {206, 79, 39, 313, 250000, 50000, 180}, {5, 144, 40, 316, 250000, 50000, 180},
        {7, 105, 41, 319, 250000, 50000, 180}, {30, 107, 42, 322, 250000, 50000, 180}, {23, 21, 43, 325, 250000, 50000, 180},
        {28, 77, 44, 328, 250000, 50000, 180},
    };
    float MISSIONICONSIZE1 = 0.125f;
    float MISSIONICONSIZE2 = 0.2f;
    float MISSIONICONGAP = 0.035f;
    float MISSIONICONDX = 0.12f;
    float MISSIONICONY = -0.725f;
    float MISSIONNAMEY = -0.525f;
    float MISSIONNAMESIZE = 0.625f;
    float g_unk0064ceb4 = 0.0f;
    float g_unk0064ceb8 = 0.85f;
}

static void UpdateMissionIconX(int instant) {
    int i;
    float x = -(MISSIONICONDX * 4.5f) - MISSIONICONGAP * 0.5f - MISSIONICONGAP * 0.5f;
    for (i = 0; i < MISSION_COUNT; i++) {
        if (i == 0 && map_mission == 0) {
            x += MISSIONICONGAP;
        }
        MissionIconTargetX[i] = x;
        if (instant) {
            MissionIconX[i] = MissionIconTargetX[i];
        } else {
            MissionIconX[i] = SeekValF(MissionIconX[i], MissionIconTargetX[i], 5.0f);
        }
        x += MISSIONICONDX;
        if (i == map_mission - 1 || (i < 9 && i == map_mission)) {
            x += MISSIONICONGAP;
        }
    }
}

extern "C" void MenuInitMissions(MENU *menu) {
    int i;
    MissionsAlpha = 0.0f;
    for (i = 0; i < MISSION_COUNT; i++) {
        MissionIconScale[i] = i == map_mission ? 1.0f : 0.0f;
    }
    UpdateMissionIconX(1);
}

extern "C" void MenuDrawMissions(MENU *menu) {
    float menu_alpha;
    float opacity;
    int i;
    int text[2];
    int back[2];

    if (MenuStopDraw) {
        return;
    }
    menu_alpha = MenuAlpha;
    SmartTextEx((unsigned char *)TTab[Mission[map_mission].name_id], 0.0f, MISSIONNAMEY, 1.0f, MISSIONNAMESIZE, MISSIONNAMESIZE,
                MISSIONNAMESIZE, 0, 255, 191, 0, 1.7f, 1, NULL, 0, (int)(MissionsAlpha * menu_alpha * 128.0f));
    SmartTextEx((unsigned char *)TTab[345], 0.0f, 0.525f, 1.0f, MISSIONNAMESIZE, MISSIONNAMESIZE, MISSIONNAMESIZE, 0, 255, 255, 255, 1.25f,
                1, NULL, 0, (int)(menu_alpha * 96.0f));
    if (Game.missions_complete[map_mission]) {
        opacity = menu_alpha * MissionsAlpha;
        if (opacity > 0.0f) {
            Map_DrawImportantBrick(499, 0.0f, MAPEPISODETITLEY + 0.1f, opacity, -1, -1);
        }
    }
    for (i = 0; i < MISSION_COUNT; i++) {
        float icon_alpha = (MissionIconScale[i] * 0.3f + 0.7f) * menu_alpha;
        DrawPlayerIcon(Mission[i].find_character, MissionIconX[i], MISSIONICONY, 0.0f,
                       (MISSIONICONSIZE2 - MISSIONICONSIZE1) * MissionIconScale[i] + MISSIONICONSIZE1, 457, icon_alpha,
                       (i == map_mission && menu_flash ? 0.7f : 1.0f) * icon_alpha, 1);
    }
    int icon0 = MapPacket.active_player[0] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[0], -ICONX, STATSPOSY, 0.0f, ICONSIZE, 455, icon0, icon0, 1);
    int icon1 = MapPacket.active_player[1] ? 1.0f : DROPINALPHA;
    DrawPlayerIcon(MapPacket.player_model[1], ICONX, STATSPOSY, 0.0f, ICONSIZE, 453, icon1, icon1, 1);
    if (MapPacket.active_player[0] && MapPacket.active_player[1]) {
        for (i = 0; i < 2; i++) {
            if (MapPacket.selected[i]) {
                text[i] = -1;
                back[i] = 728;
            } else {
                text[i] = 726;
                back[i] = 709;
            }
        }
    } else {
        text[0] = text[1] = 726;
        back[0] = back[1] = 709;
    }
    DrawPlayerIconPrompts(MapPacket.active_player[0], text[0], 1.0f, -1, back[0], -1, MapPacket.active_player[1], text[1], 1.0f, -1,
                          back[1], -1);
}

extern "C" void MenuDrawEndMission(MENU *menu) {
    char text[32];
    if (MenuStopDraw) {
        return;
    }
    if (MissionMode == MISSION_STATE_COMPLETE) {
        if (NuFmod(GameTimer.time_elapsed, 0.3f) < 0.2f) {
            float time = Mission[CurrentMission->index].time - BonusTimer.time_elapsed;
            if (time < 0.0f) {
                time = 0.0f;
            }
            Text_MakeTime(time, 0, 1, 1, text);
            Text3D(text, 0.0f, STATSPOSY, 1.0f, 0.6f, 0.6f, 0.6f, 0, 255, 191, 0);
        }
    } else {
        int red = 255;
        int green = 63;
        if (menu_flash) {
            red = 191;
            green = 31;
        }
        SmartText(TTab[54], 0.0f, STATSPOSY, 1.0f, 1.0f, 1.0f, 1.0f, 0, red, green, 0, 1.7f, 1);
    }
}

extern "C" void InitMission(int index) {
    CurrentMission = &Mission[index];
    MissionMode = MISSION_STATE_ACTIVE;
    ResetTimer(&MissionTimer, 0.0f);
    TurnCheatsOff(0);
}

extern "C" void EndMission(int state) {
    MissionMode = state;
    SetBonusWinner(qrand() / 32768);
    if (Player[BonusWinner] == NULL || !Player[BonusWinner]->player_controlled) {
        BonusWinner = BonusWinner == 0;
    }
    BonusWinFlag = 0;
    NewMenu(MENU_END_MISSION, -1, -1);
    ResetGameMessages();
    if (state == MISSION_STATE_TIME_UP) {
        PlaySfx("MK-Panel", NULL);
    }
}

extern "C" GAMEOBJECT *FindMissionTarget(u64 *mask) {
    GAMEOBJECT *target = NULL;
    float nearest = 1000000.0f;
    float distance;
    int i;
    if (mask != NULL) {
        *mask = 0;
    }
    for (i = 0; i < HIGHGAMEOBJECT; i++) {
        if (Obj[i].flags_1fc_bit_0 && Obj[i].character && !Obj[i].dead && Obj[i].player_index == -1) {
            if (mask != NULL) {
                *mask |= Obj[i].collision_identity_mask;
            }
            distance = NuVecDistSqr(&player->collision_position, &Obj[i].collision_position, NULL);
            if (distance < nearest) {
                nearest = distance;
                target = &Obj[i];
            }
        }
    }
    return target;
}

extern "C" void CheckMissionEnd(void) {
    u64 mask;
    int i;
    GAMEOBJECT *target = FindGameObject(CurrentMission->find_character, 0, 0, 1, 0);
    if (MissionTimer.time_elapsed < 3.0f || GetMenuID() == MENU_END_MISSION) {
        return;
    }
    if (target != NULL) {
        mask = target->collision_identity_mask;
    } else {
        mask = 0;
        for (i = 0; i < HIGHGAMEOBJECT; i++) {
            if (Obj[i].flags_1fc_bit_0 && Obj[i].character && !Obj[i].dead && Obj[i].player_index == -1) {
                mask |= Obj[i].collision_identity_mask;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (Player[i] != NULL && Player[i]->player_controlled && (Player[i]->collision_contact_mask & mask)) {
            EndMission(MISSION_STATE_COMPLETE);
            return;
        }
    }
}

extern "C" int CountMissionsComplete(void) {
    int count = 0;
    int i;
    for (i = 0; i < MISSION_COUNT; i++) {
        if (Game.missions_complete[i]) {
            count++;
        }
    }
    return count;
}

extern "C" void MenuUpdateMissions(MENU *menu) {
    int old_mission = map_mission;
    int cancel = 0;
    int right = 0;
    int left = 0;
    int select = 0;
    int i;
    i = 0;
    while (i < 2 && !select && !cancel) {
        if (MapPacket.active_player[i]) {
            if (GamePad[i].buttons_pressed & GAMEPAD_MENUSELECT) {
                if (MapPacket.active_player[0] && MapPacket.active_player[1]) {
                    if (MapPacket.selected[i] == 0) {
                        MapPacket.selected[i] = 1;
                        if (MapPacket.selected[0] && MapPacket.selected[1]) {
                            select = 1;
                        } else {
                            PlaySfx("MenuSelect", NULL);
                        }
                    }
                } else {
                    select = 1;
                }
            } else if (GamePad[i].buttons_pressed & GAMEPAD_MENUCANCEL) {
                if (MapPacket.active_player[0] && MapPacket.active_player[1]) {
                    if (MapPacket.selected[i]) {
                        MapPacket.selected[i] = 0;
                        if (MapPacket.selected[0] || MapPacket.selected[1]) {
                            PlaySfx("MenuBack", NULL);
                        } else {
                            cancel = 1;
                        }
                    } else {
                        cancel = 1;
                    }
                } else {
                    cancel = 1;
                }
            } else if ((GamePad[i].left_pressed & PADBIT_LEFT) || (GamePad[i].buttons_pressed & PADBIT_LEFT)) {
                left = 1;
            } else if ((GamePad[i].left_pressed & PADBIT_RIGHT) || (GamePad[i].buttons_pressed & PADBIT_RIGHT)) {
                right = 1;
            }
        }
        i++;
    }
    if (select) {
        InitMission(map_mission);
        PlaySfx("MenuSelect", NULL);
        NextArea_FreePlay = 0;
        FreePlay = 0;
        new_level = CurrentMission->level;
    } else if (cancel) {
        PlaySfx("MenuBack", NULL);
        EndMissionsMenu();
    } else if (left) {
        if (map_mission > 0) {
            map_mission--;
        }
    } else if (right) {
        if (map_mission < 9) {
            map_mission++;
        }
    }
    if (map_mission != old_mission) {
        PlaySfx("MenuMove", NULL);
        MissionsAlpha = 0.0f;
    } else {
        MissionsAlpha += FRAMETIME + FRAMETIME;
        if (MissionsAlpha > 1.0f) {
            MissionsAlpha = 1.0f;
        }
    }
    for (i = 0; i < MISSION_COUNT; i++) {
        MissionIconScale[i] = SeekValF(MissionIconScale[i], i == map_mission ? 1.0f : 0.0f, 5.0f);
    }
    UpdateMissionIconX(0);
}
