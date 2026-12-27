// from saga-pc src/legoapi/hint.cpp
#include "legogame/hint.h"

#include "legoapi/gamemessages.h"
#include "legoapi/levels.h"
#include "legoapi/minikits.h"
#include "legoapi/obstacles.h"
#include "legoapi/pushblocks.h"
#include "legoapi/text.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/levels.h"
#include "legogame/missions.h"
#include "legogame/panel.h"
#include "legogame/pcstarwars.h"
#include "legogame/players.h"
#include "legogame/speederchase.h"
#include "legogame/torpedo.h"

extern "C" {
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/utilities.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"

    extern float Fade;
    extern float KITPOSY;
    extern float smarttextex_longestwidth;
    extern int Done_AnyToggle;
    extern int Done_AnyBuildIt;
    extern int Done_AnyForce;
    extern int Done_AnyVehicleTakeOver;
    extern int Done_AnyBeastTakeOver;
    extern int Done_ATATTakeOver;
    extern int Done_AnyGrabberTakeOver;
    extern int Done_AnyGetOut;
    extern int Done_AnyGrab;
    extern int Done_AnyDroidPanel;
    extern int Done_AnyBHDroidPanel;
    extern int Done_AnyStormTrooperPanel;
    extern int Done_AnyBountyHunterPanel;
    extern int Done_AnyZipUp;
    extern int Done_AnyTag;
    extern int Done_FirstTag;
    extern int Done_AnyPush;
    extern int Done_YodaTakeOver;
    extern int Done_AnyTowCable;
    extern int Done_AnyTeleport;
    extern int Done_AnyLever;
    extern int Done_AnyTorpedo;
    extern int Done_AnyBHHatThrow;
    extern int CUTSTOPGAME;
    extern int CanDrawZipUpSwirls;
    extern int dagobah_training;
    extern int g_unk0066a890;
    extern int g_unk037007e4;
    extern int g_unk037060b0; /* a player is at a storm trooper panel */
    extern int g_unk037060b4; /* a player is at a droid panel */
    extern int g_unk037060b8; /* a player is at a lever */
    extern int g_unk037060bc; /* a player is at a bounty hunter panel */
    extern int g_unk037063d4;
    extern int g_unk037063e8;
    extern int g_unk037063f0;
    extern int g_unk03706408;
    extern int g_unk03707768;
    int AvailableToPlayer(unsigned int flags, int variant, int unknown, int all);
    struct GIZBUILDIT *BuildIt_AnyReacting(WORLDINFO *world);
    struct TELEPORT_CONFIG *FindTeleport(GAMEOBJECT *object, float range);
    void Move_BEAST(GAMEOBJECT *object);
}

int GetMenuID(void);

#define HINT_DONE(hint) (Game.hints_done[((hint) - HintData) / 32] & 1 << (((hint) - HintData) & 31))
#define SET_HINT_DONE(hint) (Game.hints_done[((hint) - HintData) / 32] |= 1 << (((hint) - HintData) & 31))

HINT HintData[64] = {
    {600, 0, 0, 0, 7.5f, 15.0f, 0.0f},    {601, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {602, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {603, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {604, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {605, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {606, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {607, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {608, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {609, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {610, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {611, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {612, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {613, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {614, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {615, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {616, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {617, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {618, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {619, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {620, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {621, 1, 0, 0, 10.0f, 3.0f, 0.0f},
    {622, 1, 0, 0, 20.0f, 3.0f, 0.0f},    {623, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {624, 0, 0, 0, 7.5f, 0.0f, 0.0f},     {625, 0, 0, 0, 7.5f, 0.0f, 0.0f},
    {626, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {627, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {628, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {630, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {631, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {632, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {633, 0, 0, 0, 10.0f, 3.0f, 0.0f},    {634, 0, 0, 0, 10.0f, 3.0f, 0.0f},
    {635, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {636, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {637, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {638, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {639, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {640, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {641, 0, 0, 100, 10.0f, 3.0f, 0.0f},  {642, 0, 0, 100, 10.0f, 3.0f, 0.0f},
    {643, 0, 0, 1000, 10.0f, 3.0f, 0.0f}, {644, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {645, 0, 0, 0, 0.0f, 0.0f, 0.0f},     {646, 0, 0, 0, 0.0f, 0.0f, 0.0f},
    {647, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {648, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {649, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {650, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {651, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {652, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {653, 0, 0, 0, 5.0f, 10.0f, 0.0f},    {654, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {655, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {656, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {657, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {658, 0, 0, 0, 10.0f, 4.0f, 0.0f},
    {659, 0, 0, 0, 10.0f, 4.0f, 0.0f},    {696, 0, 0, 0, 6.0f, 4.0f, 0.0f},
    {697, 0, 0, 0, 6.0f, 4.0f, 0.0f},     {-1},
};
float HINTY = -0.7f;
float HINTMESSAGEX = 0.09f;
float HINTMESSAGESCALE = 0.5f;
float HINTICONSCALE = 0.5f;
unsigned char HintRGB[5][3] = {{255, 0, 0}, {0, 255, 0}, {0, 127, 255}, {127, 0, 255}, {255, 255, 0}};
int i_hintrgb = 2;
int g_unk0064dc2c = 2;
HINT *Hint;
static HINT *g_unk0066ac8c;
static HINT *g_unk0066ac90;
static HINT *g_unk0066ac94;
static HINT *g_unk0066ac98;
static HINT *g_unk0066ac9c;
static HINT *g_unk0066aca0;
static HINT *g_unk0066aca4;
static HINT *g_unk0066aca8;
static HINT *g_unk0066acac;
static HINT *g_unk0066acb0;
static HINT *g_unk0066acb4;
static HINT *g_unk0066acb8;
static HINT *g_unk0066acbc;
static HINT *g_unk0066acc0;
static HINT *g_unk0066acc4;
static HINT *g_unk0066acc8;
static HINT *g_unk0066accc;
static HINT *g_unk0066acd0;
static HINT *g_unk0066acd4;
static HINT *g_unk0066acd8;
static HINT *g_unk0066acdc;
static HINT *g_unk0066ace0;
static HINT *g_unk0066acf0;
static HINT *g_unk0066acf4;
static HINT *g_unk0066acf8;
static HINT *g_unk0066acfc;
float HintAlpha;

extern "C" HINT *FindHint(int id) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        if (hint->id == id) {
            return hint;
        }
    }
    return NULL;
}

extern "C" void ClearHintsAndDoneFlags(void) {
    int i;

    Done_AnyToggle = 0;
    Done_AnyBuildIt = 0;
    Done_AnyForce = 0;
    Done_AnyVehicleTakeOver = 0;
    Done_AnyBeastTakeOver = 0;
    Done_ATATTakeOver = 0;
    Done_AnyGrabberTakeOver = 0;
    Done_AnyGetOut = 0;
    Done_AnyGrab = 0;
    Done_AnyDroidPanel = 0;
    Done_AnyBHDroidPanel = 0;
    Done_AnyStormTrooperPanel = 0;
    Done_AnyBountyHunterPanel = 0;
    Done_AnyZipUp = 0;
    Done_AnyTag = 0;
    Done_FirstTag = 0;
    Done_AnyPush = 0;
    Done_YodaTakeOver = 0;
    Done_AnyTowCable = 0;
    Done_AnyTeleport = 0;
    Done_AnyLever = 0;
    Done_AnyTorpedo = 0;
    Done_AnyBHHatThrow = 0;
    for (i = 0; i < 64; i++) {
        HintData[i].flags &= ~2;
    }
}

extern "C" int CurrentHintId(void) {
    if (Hint != NULL) {
        return Hint->id;
    }
    return -1;
}

extern "C" float CurrentHintAlpha(void) {
    float alpha;
    float start;

    if (Hint == NULL) {
        return 0.0f;
    }
    alpha = 1.0f;
    if (Hint->duration > 0.0f) {
        start = Hint->duration - 0.5f;
        if (HintTime >= start) {
            alpha = 1.0f - (HintTime - start) / (Hint->duration - start);
            if (alpha <= 0.0f) {
                alpha = 0.0f;
            }
        }
    }
    return alpha * HintAlpha;
}

extern "C" void ResetHints(void) {
    HINT *hint;

    for (hint = HintData; hint->id != -1; hint++) {
        hint->wait = 0.0f;
    }
    i_hintrgb = 2;
    HintAlpha = 0.0f;
    HintTime = 0.0f;
    Hint = NULL;
}

extern "C" int HintAvailable(int id) {
    HINT *hint;
    int i;

    if (Hint != NULL && Hint->id == id) {
        return 0;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" int HintComplete(int id) {
    HINT *hint;
    int i;

    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (Game.hints_done[i / 32] & 1 << (i & 31)) {
                return 1;
            }
        }
    }
    return 0;
}

extern "C" void SetHintComplete(int id) {
    HINT *hint = FindHint(id);
    int i;

    if (hint != NULL) {
        i = hint - HintData;
        Game.hints_done[i / 32] |= 1 << (i & 31);
    }
}

extern "C" void SetHint(int id, int force) {
    HINT *hint;
    int i;
    int colour;

    if (Hint != NULL && Hint->id == id) {
        return;
    }
    if (id >= 0 && id < 0x621 && TTab[id] != NULL) {
        hint = FindHint(id);
        if (hint != NULL) {
            i = hint - HintData;
            if (force || (!(Game.hints_done[i / 32] & 1 << (i & 31)) && !(hint->wait > 0.0f))) {
                Hint = hint;
                HintTime = 0.0f;
                HintAlpha = 0.0f;
                if (!force && hint->flags & 1) {
                    Game.hints_done[i / 32] |= 1 << (i & 31);
                }
                do {
                    colour = qrand() / 16384;
                } while (colour == i_hintrgb);
                i_hintrgb = colour;
                Hint->wait = Hint->repeat_delay;
            }
        }
    } else {
        Hint = NULL;
    }
}

extern "C" void CancelHint(void) {
    float start;

    if (Hint != NULL) {
        if (Hint->duration != 0.0f) {
            start = Hint->duration - 0.5f;
            if (HintTime < start) {
                HintTime = start;
            }
        }
        Hint->wait = 0.0f;
    }
}

extern "C" void UpdateHints(void) {
    HINT *hint;
    GAMEOBJECT *object;
    int mission;
    int vehicle;
    int beast;
    int grabber;
    int found;
    int kind;
    int count;
    int characters;
    int i;

    if (g_unk0066acc8 == NULL || g_unk0066accc == NULL) {
        Done_AnyTag = 0;
    }
    if (g_unk0066acc8 == NULL) {
        Done_FirstTag = 0;
    }
    if (g_unk0066accc == NULL) {
        Done_AnyTag = 0;
    }
    if (CUTSTOPGAME == 0 && MiniCutCam != 1 && MiniCutCam != 2 && MiniCutCam != 3 && SuperStory == 0 && BonusArea == 0 && WORLD != NULL &&
        WORLD->area_index != 27 && WORLD->area != NULL && !(WORLD->area->flags & 4) &&
        (WORLD->level_idx != 0xb0 || (g_unk037063d4 == -1 && g_unk03706408 == -1 && g_unk037063f0 == -1 && g_unk037063e8 == -1)) &&
        GetMenuID() == -1 && Fade == -0.1f) {
        mission = 0;
        if (Hint == NULL && MissionMode != 0 && (g_unk0066acb0 != NULL || (g_unk0066acb0 = FindHint(697)) != NULL) &&
            !HINT_DONE(g_unk0066acb0)) {
            if (Done_AnyBHDroidPanel != 0) {
                SET_HINT_DONE(g_unk0066acb0);
            } else if (g_unk037060b4 != 0) {
                SetHint(g_unk0066acb0->id, 0);
            }
        }
        if (MissionMode != 0) {
            mission = 1;
        }
        if (Hint == NULL && mission == 0 && WORLD->level_idx == 0xb0) {
            g_unk0064dc2c = 2;
            if ((NewGoldBrickHint[2] != NULL || (NewGoldBrickHint[2] = FindHint(659)) != NULL) && g_unk0066a890 != 0) {
                SetHint(NewGoldBrickHint[2]->id, 0);
                g_unk0066a890 = 0;
            }
        }
        if (Hint == NULL && WORLD->level_idx == 0x8c && (g_unk0066acfc != NULL || (g_unk0066acfc = FindHint(647)) != NULL) &&
            !HINT_DONE(g_unk0066acfc)) {
            if (g_unk037007e4 != 0) {
                SET_HINT_DONE(g_unk0066acfc);
            } else if (SpeedersDroppedBack()) {
                SetHint(g_unk0066acfc->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ac94 != NULL || (g_unk0066ac94 = FindHint(601)) != NULL) &&
            !HINT_DONE(g_unk0066ac94)) {
            if (Done_AnyForce != 0) {
                SET_HINT_DONE(g_unk0066ac94);
            } else {
                found = 0;
                i = 0;
                while (!found && i < 2) {
                    if (Player[i] != NULL && Player[i]->player_controlled && Player[i]->player.glow_alpha > 0.0f &&
                        Player[i]->player.glow_object != NULL && Player[i]->player.glow_kind == 0) {
                        found = 1;
                    } else {
                        i++;
                    }
                }
                if (found) {
                    SetHint(g_unk0066ac94->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ac90 != NULL || (g_unk0066ac90 = FindHint(604)) != NULL) &&
            !HINT_DONE(g_unk0066ac90)) {
            if (Done_AnyBuildIt != 0) {
                SET_HINT_DONE(g_unk0066ac90);
            } else if (BuildIt_AnyReacting(WORLD) != NULL) {
                SetHint(g_unk0066ac90->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && dagobah_training != 0 && (g_unk0066acd4 != NULL || (g_unk0066acd4 = FindHint(652)) != NULL) &&
            !HINT_DONE(g_unk0066acd4)) {
            if (Done_YodaTakeOver != 0) {
                SET_HINT_DONE(g_unk0066acd4);
            } else {
                SetHint(g_unk0066acd4->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066ac98 == NULL) {
                g_unk0066ac98 = FindHint(605);
            }
            if (g_unk0066ac9c == NULL) {
                g_unk0066ac9c = FindHint(611);
            }
            if (g_unk0066aca0 == NULL) {
                g_unk0066aca0 = FindHint(650);
            }
            vehicle = g_unk0066ac98 != NULL && !HINT_DONE(g_unk0066ac98);
            beast = g_unk0066ac9c != NULL && !HINT_DONE(g_unk0066ac9c);
            grabber = g_unk0066aca0 != NULL && !HINT_DONE(g_unk0066aca0);
            if (vehicle || beast || grabber) {
                if (vehicle && Done_AnyVehicleTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066ac98);
                } else if (beast && Done_AnyBeastTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066ac9c);
                } else if (grabber && Done_AnyGrabberTakeOver != 0) {
                    SET_HINT_DONE(g_unk0066aca0);
                } else {
                    kind = 0;
                    for (i = 0, object = Obj; kind == 0 && i < HIGHGAMEOBJECT; i++, object++) {
                        if (object->flags_1fc_bit_0 && object->character && !object->dead &&
                            (object->id != 42 || WORLD->level_idx != 0x8c) && (object->player.flags_e24 & 0x40)) {
                            if (object->id == 130 || object->id == 159) {
                                if (grabber) {
                                    kind = 3;
                                }
                            } else if (object->character_data->move_fn == Move_BEAST) {
                                if (beast) {
                                    kind = 2;
                                }
                            } else if (vehicle) {
                                kind = 1;
                            }
                        }
                    }
                    if (kind == 1) {
                        SetHint(g_unk0066ac98->id, 0);
                    } else if (kind == 2) {
                        SetHint(g_unk0066ac9c->id, 0);
                    } else if (kind == 3) {
                        SetHint(g_unk0066aca0->id, 0);
                    }
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (WORLD->level_idx != 0x8c || players_cannot_exit_speeder == 0) &&
            (g_unk0066aca4 != NULL || (g_unk0066aca4 = FindHint(606)) != NULL) && !HINT_DONE(g_unk0066aca4)) {
            if (Done_AnyGetOut != 0) {
                SET_HINT_DONE(g_unk0066aca4);
            } else if ((Player[0] != NULL && Player[0]->player_controlled && Player[0]->player.takeover_source != NULL &&
                        Player[0]->id != 153) ||
                       (Player[1] != NULL && Player[1]->player_controlled && Player[1]->player.takeover_source != NULL &&
                        Player[1]->id != 153)) {
                SetHint(g_unk0066aca4->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && WORLD->level_idx != 0x24 && WORLD->level_idx != 0x29 &&
            (g_unk0066aca8 != NULL || (g_unk0066aca8 = FindHint(651)) != NULL) && !HINT_DONE(g_unk0066aca8)) {
            if (Done_AnyGrab != 0) {
                SET_HINT_DONE(g_unk0066aca8);
            } else if ((Player[0] != NULL && Player[0]->player_controlled && (Player[0]->id == 130 || Player[0]->id == 159)) ||
                       (Player[1] != NULL && Player[1]->player_controlled && (Player[1]->id == 130 || Player[1]->id == 159))) {
                SetHint(g_unk0066aca8->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && Done_FirstTag != 0 &&
            (g_unk0066acac != NULL || (g_unk0066acac = FindHint(607)) != NULL) && !HINT_DONE(g_unk0066acac)) {
            if (Done_AnyDroidPanel != 0) {
                SET_HINT_DONE(g_unk0066acac);
            } else if (g_unk037060b4 != 0) {
                SetHint(g_unk0066acac->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066acb4 == NULL) {
                g_unk0066acb4 = FindHint(608);
            }
            if (g_unk0066acb8 == NULL) {
                g_unk0066acb8 = FindHint(617);
            }
            if (AvailableToPlayer(0, 0, 5, 0)) {
                if (g_unk0066acb4 != NULL && !HINT_DONE(g_unk0066acb4)) {
                    if (Done_AnyStormTrooperPanel != 0) {
                        SET_HINT_DONE(g_unk0066acb4);
                        if (g_unk0066acb8 != NULL) {
                            SET_HINT_DONE(g_unk0066acb8);
                        }
                    } else if (g_unk037060b0 != 0) {
                        SetHint(g_unk0066acb4->id, 0);
                    }
                }
            } else if (g_unk0066acb8 != NULL && !HINT_DONE(g_unk0066acb8) && g_unk037060b0 != 0) {
                SetHint(g_unk0066acb8->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0) {
            if (g_unk0066acbc == NULL) {
                g_unk0066acbc = FindHint(609);
            }
            if (g_unk0066acc0 == NULL) {
                g_unk0066acc0 = FindHint(618);
            }
            if (AvailableToPlayer(0x1000000, -1, 6, 0)) {
                if (g_unk0066acbc != NULL && !HINT_DONE(g_unk0066acbc)) {
                    if (Done_AnyBountyHunterPanel != 0) {
                        SET_HINT_DONE(g_unk0066acbc);
                        if (g_unk0066acc0 != NULL) {
                            SET_HINT_DONE(g_unk0066acc0);
                        }
                    } else if (g_unk037060bc != 0) {
                        SetHint(g_unk0066acbc->id, 0);
                    }
                }
            } else if (g_unk0066acc0 != NULL && !HINT_DONE(g_unk0066acc0) && g_unk037060bc != 0) {
                SetHint(g_unk0066acc0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && WORLD->level_idx == 0x7e && Game.area_save[18].complete == 0 && LevGizObst[5] != NULL &&
            LevForceObj[5] != NULL && Obstacle_Finished(LevGizObst[5]) && !(LevForceObj[5]->flags & 0x101) &&
            ((player != NULL && NuVecDistSqr(&player->collision_position, &LevForceObj[5]->position, NULL) < 25.0f) ||
             (player2 != NULL && NuVecDistSqr(&player2->collision_position, &LevForceObj[5]->position, NULL) < 25.0f)) &&
            (g_unk0066acf4 != NULL || (g_unk0066acf4 = FindHint(643)) != NULL)) {
            SetHint(g_unk0066acf4->id, 0);
        }
        if (Hint == NULL && mission == 0 && WORLD->area_index == 18 && FreePlay == 0 &&
            ((player != NULL && player->helmet == 6) || (player2 != NULL && player2->helmet == 6)) &&
            (g_unk0066acf8 != NULL || (g_unk0066acf8 = FindHint(696)) != NULL) && !HINT_DONE(g_unk0066acf8)) {
            if (Done_AnyBHHatThrow != 0) {
                SET_HINT_DONE(g_unk0066acf8);
            } else {
                SetHint(g_unk0066acf8->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acc4 != NULL || (g_unk0066acc4 = FindHint(610)) != NULL) &&
            !HINT_DONE(g_unk0066acc4)) {
            if (Done_AnyZipUp != 0) {
                SET_HINT_DONE(g_unk0066acc4);
            } else if (CanDrawZipUpSwirls == 2) {
                SetHint(g_unk0066acc4->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acd0 != NULL || (g_unk0066acd0 = FindHint(615)) != NULL) &&
            !HINT_DONE(g_unk0066acd0)) {
            if (Done_AnyPush != 0) {
                SET_HINT_DONE(g_unk0066acd0);
            } else {
                found = 0;
                for (i = 0; !found && i < 2; i++) {
                    if (Player[i] != NULL && Player[i]->player_controlled && Player[i]->character_model->action_animations[84] != NULL &&
                        NearestPushBlock(WORLD, &Player[i]->collision_position, 2.0f) != NULL) {
                        found = 1;
                    }
                }
                if (found) {
                    SetHint(g_unk0066acd0->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea != 0 && (g_unk0066acf0 != NULL || (g_unk0066acf0 = FindHint(649)) != NULL) &&
            !HINT_DONE(g_unk0066acf0)) {
            if (Done_AnyTorpedo != 0) {
                SET_HINT_DONE(g_unk0066acf0);
            } else if ((Player[0] != NULL && Player[0]->player.torpedo != NULL && Player[0]->player.torpedo->count > 0) ||
                       (Player[1] != NULL && Player[1]->player.torpedo != NULL && Player[1]->player.torpedo->count > 0)) {
                SetHint(g_unk0066acf0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea != 0 && (g_unk0066acd8 != NULL || (g_unk0066acd8 = FindHint(654)) != NULL) &&
            !HINT_DONE(g_unk0066acd8)) {
            if (Done_AnyTowCable != 0) {
                SET_HINT_DONE(g_unk0066acd8);
            } else {
                found = 0;
                for (i = 0; !found && i < 2; i++) {
                    if (Player[i] != NULL && Player[i]->player_controlled && !Player[i]->dead && (Player[i]->player.flags_e24 & 0x4000)) {
                        found = 1;
                    }
                }
                if (found) {
                    SetHint(g_unk0066acd8->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066acdc != NULL || (g_unk0066acdc = FindHint(616)) != NULL) &&
            !HINT_DONE(g_unk0066acdc)) {
            if (Done_AnyTeleport != 0) {
                SET_HINT_DONE(g_unk0066acdc);
            } else if (WORLD->teleport_count > 0) {
                if (AvailableToPlayer(0x40000, -1, -1, 0) &&
                    ((Player[0] != NULL && ((Player[0]->player.flags_e24 & 0x8000) || FindTeleport(Player[0], 1.5625f) != NULL)) ||
                     (Player[1] != NULL && ((Player[1]->player.flags_e24 & 0x8000) || FindTeleport(Player[1], 1.5625f) != NULL)))) {
                    SetHint(g_unk0066acdc->id, 0);
                }
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && (g_unk0066ace0 != NULL || (g_unk0066ace0 = FindHint(656)) != NULL) &&
            !HINT_DONE(g_unk0066ace0)) {
            if (Done_AnyLever != 0) {
                SET_HINT_DONE(g_unk0066ace0);
            } else if (g_unk037060b8 != 0) {
                SetHint(g_unk0066ace0->id, 0);
            }
        }
        if (Hint == NULL && mission == 0 && VehicleArea == 0 && WORLD->area_index != 28 && (WORLD->area_index != 0 || g_unk03707768 != 0) &&
            !(player != NULL && player->player_controlled && player->player.takeover_source != NULL) &&
            !(player2 != NULL && player2->player_controlled && player2->player.takeover_source != NULL)) {
            characters = 0;
            count = 0;
            for (i = 0; i < 8; i++) {
                if (Player[i] != NULL) {
                    count++;
                    if (Player[i]->character && Player[i]->player_controlled) {
                        characters++;
                    }
                }
            }
            if (count != 2 || characters != count) {
                if ((g_unk0066acc8 != NULL || (g_unk0066acc8 = FindHint(602)) != NULL) && !HINT_DONE(g_unk0066acc8)) {
                    if (Done_AnyTag != 0) {
                        SET_HINT_DONE(g_unk0066acc8);
                        Done_AnyTag = 0;
                    } else if ((player != NULL && player->player.takeover_source == NULL) ||
                               (player2 != NULL && player2->player.takeover_source == NULL)) {
                        SetHint(g_unk0066acc8->id, 0);
                    }
                }
                if (Hint == NULL && (g_unk0066accc != NULL || (g_unk0066accc = FindHint(603)) != NULL) && !HINT_DONE(g_unk0066accc) &&
                    (g_unk0066acc8 == NULL || HINT_DONE(g_unk0066acc8))) {
                    if (Done_AnyTag != 0) {
                        SET_HINT_DONE(g_unk0066accc);
                    } else if ((player != NULL && player->player.takeover_source == NULL) ||
                               (player2 != NULL && player2->player.takeover_source == NULL)) {
                        SetHint(g_unk0066accc->id, 0);
                    }
                }
            }
        }
        if (Hint == NULL && mission == 0 && FreePlay != 0 &&
            !(player != NULL && player->player_controlled && player->player.takeover_source != NULL) &&
            !(player2 != NULL && player2->player_controlled && player2->player.takeover_source != NULL) &&
            (g_unk0066ac8c != NULL || (g_unk0066ac8c = FindHint(600)) != NULL) && !HINT_DONE(g_unk0066ac8c)) {
            if (Done_AnyToggle != 0) {
                SET_HINT_DONE(g_unk0066ac8c);
            } else {
                SetHint(g_unk0066ac8c->id, 0);
            }
        }
    }
    UpdateMiniHint();
    for (hint = HintData; hint->id != -1; hint++) {
        if (Hint != hint && hint->wait > 0.0f) {
            hint->wait -= FRAMETIME;
        }
    }
    HintAlpha = SeekLinearF(HintAlpha, minikittime > 0.0f ? 0.0f : 1.0f, FRAMETIME * 3.0f);
    if (Hint != NULL) {
        HintTime += FRAMETIME;
        if (Hint->duration > 0.0f && HintTime >= Hint->duration) {
            Hint = NULL;
        }
    }
}

extern "C" void ExpandHintMessage(char *input, char *output) {
    char token[256];
    char expanded[64];
    char *character;
    int length;

    *output = '\0';
    while (*input != '\0') {
        if (*input == '[') {
            token[0] = *input;
            length = 1;
            while (input[length] != '\0' && input[length] != ']') {
                token[length] = input[length];
                length++;
            }
            if (input[length] != '\0') {
                token[length++] = ']';
                token[length] = '\0';
                length = NuStrLen(token);
                if (length > 0 && ExpandButtonString(token, expanded) != 0) {
                    for (character = expanded; *character != '\0'; character++) {
                        *output = *character;
                        output[1] = '\0';
                        output++;
                    }
                    NuStrCat(output, expanded);
                    input += length;
                    continue;
                }
            }
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        } else {
            *output = *input;
            output[1] = '\0';
            output++;
            input++;
        }
    }
    *output = '\0';
}

extern "C" void SpeederChase_DrawMeleeTargets(i16 *targets, unsigned char *defeated, int count) {
    float size;
    float dx;
    float alpha;
    float columns;
    float slide;
    float left;
    float right;
    int half;
    int i;

    if (Fade != -0.1f || count <= 0) {
        return;
    }
    alpha = statstime;
    size = BOSSICONSIZE;
    dx = MELEEICONDX;
    slide = SuperStory ? 1.0f : minikittime;
    half = (count + 1) / 2;
    columns = (float)half;
    slide = 1.0f - (NU_SIN_LUT_F(slide * 32768.0f + 16384.0f) + 1.0f) * 0.5f;
    if (count & 1) {
        left = -((MELEEICONDX * 0.5f + 0.4f - columns * 0.05f) * slide);
        right = (0.4f - MELEEICONDX * 0.5f - (columns - 1.0f) * 0.05f) * slide + MELEEICONDX;
    } else {
        slide = (0.4f - columns * 0.05f) * slide;
        left = MELEEICONDX * -0.5f - slide;
        right = MELEEICONDX * 0.5f + slide;
    }
    alpha *= 1.0f - CurrentHintAlpha();
    for (i = 0; i < count; i++) {
        float icon_alpha = (defeated[i] ? 0.25f : 1.0f) * alpha;
        if (i < half) {
            DrawPlayerIcon(targets[i], left, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            left -= dx;
        } else {
            DrawPlayerIcon(targets[i], right, KITPOSY, 0.0f, size, 0x1c9, icon_alpha, icon_alpha, 1);
            right += dx;
        }
    }
}

extern "C" void DrawHint(int max_lines) {
    char text[1024];
    float alpha;
    float icon_x;
    NUVEC position;
    float phase;
    int align;
    int colour;
    int r;
    int g;
    int b;

    if (Hint == NULL || Fade != -0.1f) {
        return;
    }
    alpha = CurrentHintAlpha();
    if (!(alpha > 0.0f)) {
        return;
    }
    if (WORLD->current_level->flags & LEVEL_STATUS) {
        position.x = 0.0f;
        position.y = STATUSHINTY;
        align = 0;
    } else if (WORLD->level_idx == 0xb0 && ((Hint->id >= 0x272 && Hint->id <= 0x274) || (Hint->id >= 0x284 && Hint->id <= 0x286))) {
        position.x = 0.0f;
        position.y = HINTY;
        align = 0;
    } else {
        position.x = -ICONX;
        position.x += HINTMESSAGEX;
        position.y = HINTY;
        align = 2;
    }
    position.z = 1.0f;
    icon_x = -ICONX;
    if (TTab[Hint->id] != NULL) {
        ExpandHintMessage(TTab[Hint->id], text);
        phase = NuFmod(GlobalTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f;
        phase = NU_SIN_LUT_F(phase * 65536.0f) * 0.5f;
        phase += 0.5f;
        if ((NewGoldBrickHint[0] != NULL && Hint->id == NewGoldBrickHint[0]->id) ||
            (NewGoldBrickHint[1] != NULL && Hint->id == NewGoldBrickHint[1]->id) ||
            (NewGoldBrickHint[2] != NULL && Hint->id == NewGoldBrickHint[2]->id)) {
            colour = 4;
        } else {
            colour = i_hintrgb;
        }
        r = (int)(((HintRGB[colour][0] + 255.0f) * 0.5f - HintRGB[colour][0]) * phase + HintRGB[colour][0]);
        g = (int)(((HintRGB[colour][1] + 255.0f) * 0.5f - HintRGB[colour][1]) * phase + HintRGB[colour][1]);
        b = (int)(((HintRGB[colour][2] + 255.0f) * 0.5f - HintRGB[colour][2]) * phase + HintRGB[colour][2]);
        if (max_lines == -1) {
            max_lines = 3;
        }
        if (align == 0) {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 1.4f, max_lines, NULL, 0, (int)(alpha * 128.0f));
            icon_x = -(smarttextex_longestwidth * 0.5f) - 0.075f;
        } else {
            SmartTextEx((unsigned char *)text, position.x, position.y, position.z, HINTMESSAGESCALE, HINTMESSAGESCALE, HINTMESSAGESCALE,
                        align, r, g, b, 2.0f - (position.x + 1.0f) - 0.15f, max_lines, NULL, 0, (int)(alpha * 128.0f));
        }
    }
    if (WORLD->level_objects[500].active) {
        icon_x = (icon_x - -1.1f) * NU_SIN_LUT_F(alpha * 16384.0f);
        icon_x += -1.1f;
        DrawPanel3DObjectNoAlpha(icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                 (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special, 2);
        if (align == 0) {
            DrawPanel3DObjectNoAlpha(-icon_x, position.y, position.z, HINTICONSCALE, HINTICONSCALE, HINTICONSCALE, 0,
                                     (int)(65536.0f * (NuFmod(GameTimer.time_elapsed, 2.5f) / 2.5f)), 0, &WORLD->level_objects[500].special,
                                     2);
        }
    }
}
