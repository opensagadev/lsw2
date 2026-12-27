// from saga-pc src/legoapi/gamemessages.cpp
extern "C" {
#include <stdio.h>
#include "gameapi/gamelib/audio.h"
#include "gameapi/gui/gamemenu/apimenu.h"
#include "gameapi/gui/gamemenu/apitext.h"
#include "legoapi/gameobject.h"
#include "legoapi/gamepads.h"
#include "legoapi/utilities.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/numath.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"
}
#include "legoapi/audio.h"
#include "legoapi/cheats.h"
#include "legoapi/fx.h"
#include "legoapi/gamemessages.h"
#include "legoapi/timing.h"
#include "legogame/game.h"
#include "legogame/gamecam.h"
#include "legogame/gizmopickup.h"
#include "legogame/panel.h"
#include "legogame/players.h"

extern "C" {
    extern NUVEC v001;
    extern int BonusArea;
    extern int VehicleArea;
    extern int AreaRedBrick;
    extern int BonusWinner;
    extern int BonusWinFlag;
    extern unsigned int BonusCoinTotal;
    extern unsigned int BonusCoinTarget;
    extern unsigned int SuperStoryScore;
    extern int DoubleScore;
    extern float DoubleScoreTime;

    void NuVecNeg(NUVEC *out, NUVEC *vector);
    void SetBonusWinner(int player);
    void NewStatusRumbleBuzz(int player, int a2, int a3, int a4);
    int AddGameDebris(APIDEBRISSYS *system, int type, NUVEC *position);
    void RotateGameMatrix(NUMTX *matrix, int order, u16 x, u16 y, u16 z);
}

int gamemsg_i_obj = -1;
int gamemsg_i_player = -1;
float TGM_MUL = 0.525f;
float TORPEDOTARGETMSGDX = 0.25f;
float TORPEDOTARGETMSGDY = 0.3f;
float DRAGBOMBTARGETMSGDX = 0.25f;
float DRAGBOMBTARGETMSGDY = 0.3f;

static int i_gamemsg;
int gamemsg_align = 0;
int gamemsg_score = 0;
float gamemsg_panel_xadjust = 0.0f;
float gamemsg_panel_zadjust = 0.0f;

extern "C" int DrawPanel3DObject(float x, float y, float z, float x_scale, float y_scale, float z_scale, u16 x_rotation, u16 y_rotation,
                                 u16 z_rotation, NUHSPECIAL *special, int order, float alpha) {
    NUVEC scale;
    NUMTX matrix;
    if (alpha > 0.0f && special && NuSpecialExistsFn(special) && (x_scale != 0.0f || y_scale != 0.0f || z_scale != 0.0f)) {
        scale.x = x_scale;
        scale.y = y_scale;
        scale.z = z_scale;
        NuMtxSetScale(&matrix, &scale);
        RotateGameMatrix(&matrix, order, x_rotation, y_rotation, z_rotation);
        matrix._30 = x * PANEL3DMULX;
        matrix._31 = y * PANEL3DMULY;
        matrix._32 = z;
        NuMtxMulVU0(&matrix, &matrix, NuCameraGetMtx());
        NuSpecialDrawAtAlpha(special, &matrix, alpha);
    }
    return 0;
}

extern "C" int DrawPanel3DObjectNoAlpha(float x, float y, float z, float x_scale, float y_scale, float z_scale, u16 x_rotation,
                                        u16 y_rotation, u16 z_rotation, NUHSPECIAL *special, int order) {
    NUVEC scale;
    NUMTX matrix;
    if (special && NuSpecialExistsFn(special) && (x_scale != 0.0f || y_scale != 0.0f || z_scale != 0.0f)) {
        scale.x = x_scale;
        scale.y = y_scale;
        scale.z = z_scale;
        NuMtxSetScale(&matrix, &scale);
        RotateGameMatrix(&matrix, order, x_rotation, y_rotation, z_rotation);
        matrix._30 = x * PANEL3DMULX;
        matrix._31 = y * PANEL3DMULY;
        matrix._32 = z;
        NuMtxMulVU0(&matrix, &matrix, NuCameraGetMtx());
        NuSpecialDrawAt(special, &matrix);
    }
    return 0;
}

extern "C" int DrawPanel3DObjectMtxNoAlpha(NUHSPECIAL *special, NUMTX *matrix) {
    if (special && NuSpecialExistsFn(special)) {
        NuMtxMulVU0(matrix, matrix, NuCameraGetMtx());
        return NuSpecialDrawAt(special, matrix);
    }
    return 0;
}

extern "C" void IncreaseScore(unsigned int *total, i64 amount, int cheats) {
    i64 sum;
    if (cheats && !BonusArea && WORLD->area_index != 0x1b) {
        if (ExtrasCheats[12].on) {
            amount *= 2;
        }
        if (ExtrasCheats[15].on) {
            amount *= 4;
        }
        if (ExtrasCheats[18].on) {
            amount *= 6;
        }
        if (ExtrasCheats[21].on) {
            amount *= 8;
        }
        if (ExtrasCheats[24].on) {
            amount *= 10;
        }
    }
    sum = *total + amount;
    if (sum > 4000000000) {
        sum = 4000000000;
    }
    *total = (unsigned int)sum;
}

extern "C" void ResetGameMessages(void) {
    GAMEMESSAGE *message = GameMessage;
    int i;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++, message++) {
        message->active = 0;
    }
}

static __inline float MessageFabs(float value) {
    float result;
    *(int *)&result = *(int *)&value & 0x7fffffff;
    return result;
}

/* The score of a message has reached its counter. */
static void EndScoreMessage(GAMEMESSAGE *message) {
    i64 score;
    if (WORLD->area_index == 0x1c || WORLD->area_index == 0x1b || (WORLD->current_level->flags & 0x40) || SuperStory) {
        if (message->i_obj != -1) {
            int i_obj = message->i_obj;
            if (i_obj >= 0x1d9 && i_obj <= 0x1dc) {
                i_obj -= 4;
            } else if (i_obj >= 0x1e1 && i_obj <= 0x1e4) {
                i_obj -= 4;
            } else if (i_obj >= 0x1e9 && i_obj <= 0x1ec) {
                i_obj -= 4;
            } else if (i_obj >= 0x1f5 && i_obj <= 0x1f8) {
                i_obj += 4;
            }
            cointotal_i_obj[message->i_player] = i_obj;
        }
        CoinTotalScale = 1.5f;
        if (SuperStory) {
            score = message->score;
            if (DoubleScore & (1 << message->i_player)) {
                score *= 2;
            }
            IncreaseScore(&SuperStoryScore, score, 0);
        } else if (WORLD->area_index == 0x1b) {
            if (BonusCoinTotal < BonusCoinTarget) {
                score = message->score;
                if (DoubleScore & (1 << message->i_player)) {
                    score *= 2;
                }
                IncreaseScore(&BonusCoinTotal, score, 0);
                if (BonusCoinTotal >= BonusCoinTarget) {
                    BonusCoinTotal = BonusCoinTarget;
                    SetBonusWinner(message->i_player);
                    BonusWinFlag = 0;
                    NewMenu(0x13, -1, -1);
                    PlaySfx("MK-Panel", NULL);
                    ResetGameMessages();
                }
            }
        } else {
            score = message->score;
            if (DoubleScore & (1 << message->i_player)) {
                score *= 2;
            }
            IncreaseScore(&Game.coins, score, 1);
            if (WORLD->current_level->flags & 0x40) {
                NewStatusRumbleBuzz(-1, 0, 0, 1);
            }
        }
    } else {
        GAMEOBJECT *player = Player[message->i_player];
        if (player && player->player.coin_packet) {
            if (message->i_obj != -1) {
                player->player.coin_packet->i_obj = message->i_obj;
            }
            if (BonusWinner == -1) {
                score = message->score;
                if (DoubleScore & (1 << message->i_player)) {
                    score *= 2;
                }
                IncreaseScore(&player->player.coin_packet->coins, score, 1);
                player->player.coin_packet->scale = 1.5f;
            }
            if (!BuildUpDone) {
                BuildUpScale = 1.5f;
            }
            if (BonusArea && BonusWinner == -1 && player->player.coin_packet->coins >= 1000000) {
                player->player.coin_packet->coins = 1000000;
                SetBonusWinner(message->i_player);
                BonusWinFlag = 0;
                NewMenu(0x12, -1, -1);
                PlaySfx("MK-Panel", NULL);
                ResetGameMessages();
            }
        }
    }
    if (DoubleScoreTime > 0.0f) {
        PlayRepeatSfx("Counter", -1, 0.0f, 2, 0.1f, NULL);
    } else {
        PlaySfx("Counter", NULL);
    }
}

extern "C" GAMEMESSAGE *AddGameMessage(char *text, NUVEC *from, float from_scale, NUVEC *to, float to_scale, unsigned char r,
                                       unsigned char g, unsigned char b, int flags, float duration) {
    GAMEMESSAGE score_message;
    GAMEMESSAGE *message;
    int added = 0;
    int found = 0;
    int complete;
    float best_done = 1000000.0f;
    float done;
    int best = -1;
    int i_message = i_gamemsg;
    int i;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++) {
        message = &GameMessage[i_message];
        if (!message->active) {
            found = 1;
            break;
        }
        if (!(message->flags & GAMEMSG_KEEP)) {
            if (message->finished) {
                done = 1.0f;
            } else {
                done = NuFdiv(message->elapsed, message->duration);
            }
            if (best == -1 || done > best_done) {
                best_done = done;
                best = i_message;
            }
        }
        i_message++;
        if (i_message == GAMEMESSAGE_COUNT) {
            i_message = 0;
        }
    }
    if (!found && best == -1) {
        if (gamemsg_score && (gamemsg_i_player == 0 || gamemsg_i_player == 1)) {
            score_message.score = gamemsg_score;
            score_message.i_obj = gamemsg_i_obj;
            score_message.i_player = gamemsg_i_player;
            EndScoreMessage(&score_message);
        }
    } else {
        int length;
        int n;
        if (found) {
            i_gamemsg = i_message;
        } else {
            i_gamemsg = best;
        }
        message = &GameMessage[i_gamemsg];
        if (message->active && message->score && (message->i_player == 0 || message->i_player == 1)) {
            EndScoreMessage(message);
        }
        message->text = NULL;
        n = 0;
        complete = 0;
        if (gamemsg_i_obj != -1) {
            if (WORLD->level_objects[gamemsg_i_obj].active) {
                complete = 1;
            }
        } else if (text) {
            length = NuStrLen(text);
            if (flags & GAMEMSG_TEXT_POINTER) {
                if (length >= 1) {
                    message->text = text;
                    complete = 1;
                }
            } else {
                for (; n < 47 && n < length; n++) {
                    message->text_buffer[n] = text[n];
                }
                if (n) {
                    complete = 1;
                }
            }
        }
        if (complete) {
            message->text_buffer[n] = 0;
            message->position = *from;
            message->from = *from;
            message->from_scale = message->scale = from_scale;
            message->elapsed = 0.0f;
            message->duration = duration;
            message->red = r;
            message->green = g;
            message->blue = b;
            message->alpha = 0x80;
            message->flags = flags;
            if (to) {
                message->to = *to;
            } else {
                message->to = *from;
            }
            message->to_scale = to_scale;
            if (message->flags & GAMEMSG_WORLD_POSITION) {
                message->on_screen = 0;
            } else {
                message->screen_position = message->position;
                message->screen_scale = message->scale;
                message->on_screen = 1;
            }
            message->finished = 0;
            message->active = 1;
            message->align = gamemsg_align;
            message->i_obj = gamemsg_i_obj;
            message->i_player = gamemsg_i_player;
            message->score = gamemsg_score;
            message->panel_xadjust = gamemsg_panel_xadjust;
            message->panel_zadjust = gamemsg_panel_zadjust;
            message->x_rotation = 0;
            message->y_rotation = 0;
            message->z_rotation = 0;
            message->Update = gamemsg_Update;
            message->End = gamemsg_End;
            message->id = gamemsg_id;
            message->delay = gamemsg_delay;
            message->unknown_84 = 1.0f;
            added = 1;
        }
    }
    gamemsg_align = 0;
    gamemsg_i_obj = -1;
    gamemsg_i_player = -1;
    gamemsg_score = 0;
    gamemsg_panel_xadjust = 0.0f;
    gamemsg_panel_zadjust = 0.0f;
    gamemsg_End = NULL;
    gamemsg_id = -1;
    gamemsg_delay = 0.0f;
    return added ? message : NULL;
}

extern "C" void UpdateGameMessages(void) {
    GAMEMESSAGE *message = GameMessage;
    int i;
    float t;
    float angle;
    float random;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++, message++) {
        if (!message->active) {
            continue;
        }
        if (message->finished) {
            message->active = 0;
            if (message->End) {
                message->End(message);
            }
            continue;
        }
        if (message->flags & GAMEMSG_ONE_FRAME) {
            message->elapsed = message->duration = 1.0f;
            message->finished = 1;
        }
        if (message->delay > 0.0f) {
            message->delay -= FRAMETIME;
            if (message->delay <= 0.0f) {
                if (VehicleArea) {
                    DrawBuildUpTime = COINMSGTIME + 1.0f;
                } else if (message->id == 5) {
                    AddGameDebris(WORLD->game_debris_sys, 0x36, &message->from);
                    if (WORLD->area_index == 0x1b) {
                        random = qrand() * (1.0f / 65535.0f);
                        message->position.x += random * 0.2f - 0.1f;
                        random = qrand() * (1.0f / 65535.0f);
                        message->position.y += random * 0.2f - 0.1f;
                        random = qrand() * (1.0f / 65535.0f);
                        message->position.z += random * 0.2f - 0.1f;
                        message->on_screen = 0;
                    }
                }
            }
            continue;
        }
        if (message->elapsed < message->duration) {
            message->elapsed += FRAMETIME;
            if (message->elapsed >= message->duration) {
                message->elapsed = message->duration;
                message->finished = 1;
                if (message->score > 0 && (message->i_player == 0 || message->i_player == 1)) {
                    EndScoreMessage(message);
                } else if (message->i_obj == 0x1f0 || message->i_obj == 0x1f1) {
                    MiniKitScale = 2.0f;
                    if (WORLD->area && message->i_obj == 0x1f0) {
                        drawn_minipieces++;
                        if (drawn_minipieces > Game.area_save[WORLD->area_index].minikit_count) {
                            drawn_minipieces = Game.area_save[WORLD->area_index].minikit_count;
                        }
                    }
                    PlaySfx("MK-Panel", NULL);
                    NewRumbleAllPlayers(0.6f, 0.0f, 0);
                    GameCam_Judder(GameCam, -0.2f, 0, NULL);
                } else if (message->i_obj == 0x1f2) {
                    if (AreaRedBrick) {
                        AreaRedBrick = 2;
                    }
                    RedBrickScale = 2.0f;
                    PlaySfx("MK-Panel", NULL);
                    NewRumbleAllPlayers(0.6f, 0.0f, 0);
                    GameCam_Judder(GameCam, -0.2f, 0, NULL);
                }
            }
            if (message->flags & (GAMEMSG_MOVE | GAMEMSG_SCALE)) {
                t = message->elapsed / message->duration;
                if (message->flags & GAMEMSG_EASE_IN) {
                    angle = t * 16384.0f;
                    t = 1.0f - NU_COS_LUT_F(angle);
                } else if (message->flags & GAMEMSG_EASE_OUT) {
                    t = NU_SIN_LUT_F(t * 16384.0f);
                } else if (message->flags & GAMEMSG_ARC) {
                    t = NU_SIN_LUT_F(t * 32768.0f);
                } else if (message->flags & GAMEMSG_DIP) {
                    t = 1.0f - NU_SIN_LUT_F(t * 32768.0f);
                }
                if (message->flags & GAMEMSG_MOVE) {
                    message->position.x = (message->to.x - message->from.x) * t + message->from.x;
                    message->position.y = (message->to.y - message->from.y) * t + message->from.y;
                    message->position.z = (message->to.z - message->from.z) * t + message->from.z;
                }
                if (message->flags & GAMEMSG_SCALE) {
                    message->scale = (message->to_scale - message->from_scale) * t + message->from_scale;
                }
            }
            if (message->flags & GAMEMSG_FADE) {
                message->alpha = (int)((1.0f - message->elapsed / message->duration) * 128.0f);
            }
            if (message->Update) {
                message->Update(message);
            }
        }
    }
}

extern "C" void TransformGameMessages(void) {
    GAMEMESSAGE *message = GameMessage;
    NUVEC edge;
    NUVEC screen_edge;
    int i;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++, message++) {
        if (message->active && !message->on_screen) {
            NuCameraTransformScreenClip(&message->screen_position, &message->position, 1, NULL);
            if ((message->position.y - GameCam->position.y) * GameCam->dir.y +
                    ((message->position.x - GameCam->position.x) * GameCam->dir.x +
                     (message->position.z - GameCam->position.z) * GameCam->dir.z) <=
                0.0f) {
                message->behind_camera = 1;
            } else {
                message->behind_camera = 0;
                if (message->flags & GAMEMSG_WORLD_SCALE) {
                    edge.x = message->position.x + GameCam->shaken_right.x * message->scale;
                    edge.y = message->position.y + GameCam->shaken_right.y * message->scale;
                    edge.z = message->position.z + GameCam->shaken_right.z * message->scale;
                    NuCameraTransformScreenClip(&screen_edge, &edge, 1, NULL);
                    message->screen_scale = MessageFabs(message->screen_position.x - screen_edge.x) * TGM_MUL;
                }
            }
            if (!(message->flags & GAMEMSG_FOLLOW)) {
                message->on_screen = 1;
            }
            message->screen_position.z = 1.0f;
        }
    }
}

extern "C" void DrawGameMessages(void) {
    GAMEMESSAGE *message = GameMessage;
    int i;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++, message++) {
        float ratio;
        float t;
        float angle;
        float scale;
        NUVEC position;
        if (!message->active) {
            continue;
        }
        if (message->behind_camera && message->id != 7) {
            continue;
        }
        if (message->delay > 0.0f) {
            continue;
        }
        if (!(message->elapsed < message->duration) && !message->finished) {
            continue;
        }
        ratio = message->elapsed / message->duration;
        if (message->flags & GAMEMSG_EASE_IN) {
            angle = ratio * 16384.0f;
            t = 1.0f - NU_COS_LUT_F(angle);
        } else if (message->flags & GAMEMSG_EASE_OUT) {
            t = NU_SIN_LUT_F(ratio * 16384.0f);
        } else if (message->flags & GAMEMSG_ARC) {
            t = NU_SIN_LUT_F(ratio * 32768.0f);
        } else if (message->flags & GAMEMSG_DIP) {
            t = 1.0f - NU_SIN_LUT_F(ratio * 32768.0f);
        } else {
            t = ratio;
        }
        if ((message->flags & (GAMEMSG_WORLD_POSITION | GAMEMSG_WORLD_SCALE)) == (GAMEMSG_WORLD_POSITION | GAMEMSG_WORLD_SCALE)) {
            scale = message->screen_scale;
        } else {
            scale = message->scale;
        }
        position = message->screen_position;
        if (message->id == 7) {
            int off_screen = 0;
            float distance = 1000000000.0f;
            float range;
            float fade;
            int alpha;
            if (message->behind_camera) {
                NuVecNeg(&position, &position);
                off_screen = 1;
                position.x = position.x < 0.0f ? -0.825f : 0.825f;
                position.y = position.y < 0.0f ? -0.825f : 0.825f;
            }
            if (position.x >= 0.825f) {
                distance = position.x - 0.825f;
                position.x = 0.825f;
                off_screen = 1;
                NuStrCpy(message->text_buffer, ">");
            } else if (position.x <= -0.825f) {
                distance = -0.825f - position.x;
                position.x = -0.825f;
                off_screen = 1;
                NuStrCpy(message->text_buffer, "<");
            }
            if (position.y >= 0.825f) {
                float y_distance = position.y - 0.825f;
                position.y = 0.825f;
                if (!off_screen || (distance != 1000000000.0f && y_distance > distance)) {
                    off_screen = 1;
                    NuStrCpy(message->text_buffer, "\xc2\xac");
                }
            } else if (position.y <= -0.825f) {
                float y_distance = -0.825f - position.y;
                position.y = -0.825f;
                if (!off_screen || (distance != 1000000000.0f && y_distance > distance)) {
                    off_screen = 1;
                    NuStrCpy(message->text_buffer, "\xc2\xa3");
                }
            }
            range = NuVecDist(&message->position, &GameCam->position, NULL);
            ratio = range / (float)WORLD->current_level->reflection_range;
            if (ratio > 1.0f) {
                alpha = 0x40;
            } else if (ratio < 0.25f) {
                alpha = 0x80;
            } else if (ratio < 0.75f) {
                fade = (1.0f - (ratio - 0.25f) * 2.0f) * 64.0f;
                alpha = (int)(fade + 64.0f);
            } else {
                alpha = 0x40;
            }
            if (off_screen) {
                message->red = 0xff;
                if (message->behind_camera) {
                    message->green = message->blue = 0;
                } else {
                    message->green = message->blue = 0xff;
                }
                message->alpha = alpha;
                message->align = 0;
            } else {
                message->red = 0;
                message->green = 0xff;
                message->blue = 0;
                message->alpha = alpha;
                message->align = 4;
            }
        } else if (message->id == 10 && !message->behind_camera) {
            if (position.x < -0.75f) {
                position.x = -0.75f;
            } else if (position.x > 0.75f) {
                position.x = 0.75f;
            }
            if (position.y < -0.75f) {
                position.y = -0.75f;
            } else if (position.y > 0.75f) {
                position.y = 0.75f;
            }
        }
        if (message->flags & GAMEMSG_DRAW_MOVE) {
            if (message->id == 5) {
                message->to.x = cointotal_x[message->i_player];
            }
            position.x += (message->to.x - position.x) * t;
            position.y += (message->to.y - position.y) * t;
            position.z += (message->to.z - position.z) * t;
        }
        if (message->flags & GAMEMSG_DRAW_SCALE) {
            scale += (message->to_scale - scale) * t;
        }
        position.x += message->panel_xadjust;
        position.z += message->panel_zadjust;
        if (message->i_obj != -1) {
            switch (message->i_obj) {
                case 0x1d9:
                case 0x1da:
                case 0x1db:
                case 0x1dc:
                case 0x1e1:
                case 0x1e2:
                case 0x1e3:
                case 0x1e4:
                case 0x1e9:
                case 0x1ea:
                case 0x1eb:
                case 0x1ec:
                case 0x1f0:
                case 0x1f1:
                case 0x1f2:
                case 0x1f4:
                case 0x1f5:
                case 0x1f6:
                case 0x1f7:
                case 0x1f8:
                    DrawPanel3DObjectNoAlpha(position.x, position.y, position.z, scale, scale, scale, message->x_rotation,
                                             message->y_rotation, message->z_rotation, &WORLD->level_objects[message->i_obj].special, 2);
                    break;
                default:
                    if (message->i_obj < 0x220) {
                        float alpha;
                        if (message->flags & GAMEMSG_OBJECT_ALPHA) {
                            alpha = message->alpha * 0.0078125f;
                        } else {
                            alpha = 1.0f;
                        }
                        DrawPanel3DObject(position.x, position.y, position.z, scale, scale, scale, message->x_rotation, message->y_rotation,
                                          message->z_rotation, &WORLD->level_objects[message->i_obj].special, 2, alpha);
                    }
                    break;
            }
        } else if (message->id >= 8 && message->id <= 9) {
            float dx;
            float dy;
            float phase;
            int alpha;
            if (message->id == 8) {
                dx = TORPEDOTARGETMSGDX;
                dy = TORPEDOTARGETMSGDY;
            } else {
                dx = DRAGBOMBTARGETMSGDX;
                dy = DRAGBOMBTARGETMSGDY;
            }
            phase = NuFmod(GameTimer.time_elapsed_mod_seconds, 0.25f) * 4.0f;
            alpha = (int)((NU_SIN_LUT_F(phase * 65536.0f) * 0.2f + 0.8f) * message->alpha);
            Text3DEx((unsigned char *)"\xc2\xa3", position.x, position.y + dy * scale, position.z, scale, scale, scale, 0, message->red,
                     message->green, message->blue, alpha);
            Text3DEx((unsigned char *)"\xc2\xac", position.x, position.y - dy * scale, position.z, scale, scale, scale, 0, message->red,
                     message->green, message->blue, alpha);
            Text3DEx((unsigned char *)">", position.x - dx * scale, position.y, position.z, scale, scale, scale, 0, message->red,
                     message->green, message->blue, alpha);
            Text3DEx((unsigned char *)"<", position.x + dx * scale, position.y, position.z, scale, scale, scale, 0, message->red,
                     message->green, message->blue, alpha);
        } else {
            char *text = message->text;
            if (!text) {
                text = message->text_buffer;
            }
            Text3DEx((unsigned char *)text, position.x, position.y, position.z, scale, scale, scale, message->align, message->red,
                     message->green, message->blue, message->alpha);
        }
    }
}

extern "C" int FindGameMsgsWithID(int id, int remove) {
    GAMEMESSAGE *message = GameMessage;
    int count = 0;
    int i;
    for (i = 0; i < GAMEMESSAGE_COUNT; i++, message++) {
        if (message->active && message->id == id) {
            count++;
            if (remove) {
                message->active = 0;
            }
        }
    }
    return count;
}

extern "C" void AddGameMsgCount(NUVEC *position, int count, int total, unsigned char r, unsigned char g, unsigned char b) {
    char text[32];
    GAMEMESSAGE *message;
    sprintf(text, "%i/%i", count, total);
    if (position) {
        message = AddGameMessage(text, position, 0.6f, NULL, 0.8f, r, g, b, 0x4023, 1.0f);
    } else {
        message = AddGameMessage(text, &v001, 0.6f, NULL, 0.8f, r, g, b, 0x4020, 1.0f);
    }
    if (message) {
        message->id = 10;
    }
}

extern "C" void AddFancyMessage(char *text, float x, float y, float scale, float duration, int fanfare, int white) {
    NUVEC position;
    float size;
    float half;
    int r;
    int g;
    int b;
    if (fanfare) {
        PlaySfx("TrueJedi_100pc", NULL);
        PlaySfx("MK-Panel", NULL);
        NewRumbleAllPlayers(0.7f, 0.0f, 0);
        GameCam_NewShake(GameCam, 1.0f, 1.0f, 1.0f);
    }
    size = scale + scale;
    position.x = x;
    position.y = y;
    position.z = 1.0f;
    if (white) {
        r = g = b = 0xff;
    } else {
        r = 0xff;
        g = 0xbf;
        b = 0;
    }
    half = size * 0.5f;
    AddGameMessage(text, &position, size, &position, size + half, r, g, b, 0x4020, duration);
    AddGameMessage(text, &position, size, &position, size - half, r, g, b, 0x4020, duration);
}
