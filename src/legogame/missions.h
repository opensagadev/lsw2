// from saga-pc src/legoapi/world/missions.h and mission.h
#pragma once

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "gameapi/gui/gamemenu/apimenu.h"
#ifdef __cplusplus
}
#endif
#include "legoapi/timing.h"

/* MissionMode */
#define MISSION_STATE_NONE 0
#define MISSION_STATE_ACTIVE 1
#define MISSION_STATE_COMPLETE 2 /* a player reached the mission's character */
#define MISSION_STATE_TIME_UP 3

typedef struct MISSIONDATA {
    i16 find_character;
    i16 level;
    i16 name_id;
    i16 text_id;
    int bounty;
    int alternate_bounty;
    i16 time;
    signed char index;
    unsigned char unknown_13[5];
} MISSIONDATA;

/* Who takes part in a menu of the hub, and who has chosen. */
typedef struct MISSIONMENUPACKET {
    i16 player_model[2];
    unsigned char active_player[2];
    char customise_other_player[2];
    char selected[2];
} MISSIONMENUPACKET;

#ifdef __cplusplus
extern "C" {
#endif
    extern MISSIONDATA Mission[10];
    extern MISSIONDATA *CurrentMission;
    extern TIMER MissionTimer;
    extern int MissionMode;
    extern MISSIONMENUPACKET MapPacket;

    void EndMissionsMenu(void);
    void MenuInitMissions(MENU *menu);
    void MenuDrawMissions(MENU *menu);
    void MenuUpdateMissions(MENU *menu);
    void MenuUpdateEndMission(MENU *menu);
    void MenuDrawEndMission(MENU *menu);
    void InitMission(int index);
    void EndMission(int state);
    struct GameObject_s *FindMissionTarget(unsigned int *mask);
    void CheckMissionEnd(void);
    int CountMissionsComplete(void);
#ifdef __cplusplus
}
#endif
