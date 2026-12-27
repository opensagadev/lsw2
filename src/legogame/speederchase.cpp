// from saga-pc src/legogame/speederchase.cpp
extern "C" {
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/levels.h"
#include "legoapi/world.h"
#include "legogame/game.h"
#include "legogame/hint.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nuvec.h"

    extern int FreePlay;
    extern int g_unk0066b91c;
    extern unsigned char LevSfxFlag[12];
    int GoingForwardsAlongNarrowSock(GAMEOBJECT *object);
}

void UpdateTrooperCannons(WORLDINFO *world);
#include "legogame/levels.h"
#include "legogame/speederchase.h"

int players_going_forward = 1;

void SpeederChaseA_Reset(WORLDINFO *world) {
    ResetTrooperCannons(world, 0xf);
    InitBikeParts();
    LevAIMessage[0] = CheckAIMessage(gizaimessagesys, "SpeedersToKill", NULL);
    LevAIMessage[1] = CheckAIMessage(gizaimessagesys, "SpeedersKilled", NULL);
    LevAIMessage[2] = CheckAIMessage(gizaimessagesys, "Stage", NULL);
    LevAIMessage[3] = CheckAIMessage(gizaimessagesys, "Phase", NULL);
    LevAIMessage[4] = CheckAIMessage(gizaimessagesys, "KeepPlayersOnSpeeders", NULL);
    LevAIMessage[5] = CheckAIMessage(gizaimessagesys, "SpeederMode", NULL);
    players_going_forward = 1;
}

void SpeederChaseA_Update(WORLDINFO *world) {
    NUINSTANIM *animation;
    NUANIMDATA *data;
    NUVEC *position;
    int i;

    if (FreePlay != 0) {
        FinishObstCompleteLevel(0, 0, 1, 3.0f);
    } else {
        FinishObstPlayCutScene(0, 0, 1, 3.0f, "speederchase_outro");
    }
    UpdateTrooperCannons(world);
    if (LevAIMessage[4] != NULL && LevAIMessage[4]->val == 1.0f) {
        g_unk0066b91c = 1;
    } else {
        g_unk0066b91c = 0;
    }
    players_going_forward = 1;
    for (i = 0; i < 2; ++i) {
        if (Player[i] != NULL && Player[i]->player_controlled) {
            if (GoingForwardsAlongNarrowSock(Player[i]) == 0 || Player[i]->player.character_context == 0x2b) {
                players_going_forward = 0;
                break;
            }
        }
    }
    for (i = 0; i < 9; ++i) {
        animation = NuSpecialGetInstAnim(&LevHSpecial[i]);
        position = NuSpecialGetDrawPos(&LevHSpecial[i]);
        if (animation != NULL) {
            data = WORLD->current_gscn->instanimdata[animation->anim_ix];
            if (LevSfxFlag[i] == 0) {
                if (animation->ltime > 0.0f && animation->ltime != NuAnimEndFrameOld(data)) {
                    PlaySfx("env_laser_gate_on", position);
                    LevSfxFlag[i] = 1;
                }
            } else if (!animation->playing && animation->ltime == NuAnimEndFrameOld(data)) {
                PlaySfx("env_laser_gate_off", position);
                LevSfxFlag[i] = 0;
            } else {
                PlaySfx("env_laser_gate_lp", position);
            }
        }
    }
}

void SpeederChaseA_Panel(WORLDINFO *world) {
    i16 targets[10];
    unsigned char defeated[10] = {0};
    int count;
    int killed;
    int i;

    if (LevAIMessage[0] == NULL || LevAIMessage[1] == NULL || LevAIMessage[3] == NULL || LevAIMessage[3]->val != 1.0f ||
        !(LevAIMessage[0]->val > 0.0f)) {
        return;
    }
    count = (int)LevAIMessage[0]->val;
    if (count > 10) {
        count = 10;
    }
    killed = (int)LevAIMessage[1]->val;
    for (i = 0; i < count; ++i) {
        targets[i] = 0x19;
        if (i >= count - killed) {
            defeated[i] = 1;
        }
    }
    SpeederChase_DrawMeleeTargets(targets, defeated, count);
}

extern "C" {

    int ObjIsTargetSpeeder(GAMEOBJECT *object) {
        if (object->id != 0x19 || WORLD->level_idx != LEVEL_SPEEDERCHASEA || object->player.rider == NULL) {
            return 0;
        }
        return object->player_index == -1;
    }

    int SpeedersDroppedBack(void) {
        if (WORLD->level_idx == LEVEL_SPEEDERCHASEA && disable_narrow_socks == 0 && g_unk036f7b04 == 2) {
            return 1;
        }
        return 0;
    }

    float SpeederChaseATATInOutMul(NUVEC *start, NUVEC *end) {
        float multiplier = NuVecXZDist(start, end, NULL) * 0.125f;

        if (multiplier > 1.0f) {
            multiplier = 1.0f;
        } else if (multiplier < 0.1f) {
            multiplier = 0.1f;
        }
        return multiplier;
    }
}
