// from matohero src/gameapi/ai/aisys/aiscript.c
#include "gameapi/ai/aisys/aisys.h"
#include "gameapi/gamelib/apiobject.h"
#include "legoapi/characters.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nucore/nufpar.h"
#include "nu2api/nucore/nulist.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nurand.h"
#include "nu2api/nucore/nurdp.h"
#include "nu2api/nucore/nufilepak.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/numem.h"
#include <string.h>
#include <stdio.h>
#include <float.h>

/* The start of a character's description. */
/* The AI script interpreter (PS2: gameapi/ai/aisys/aiscript.c): parses the .scp script
 * files into states of conditions and actions, and runs them for each creature. */

static VARIPTR *load_buff;

static VARIPTR *load_endbuff;

static AISCRIPT *load_aiscript;

static AISTATE *load_aistate;

static AICONDITIONDEF *game_aiconditiondefs;

static AIACTIONDEF *game_aiactiondefs;

static NULISTHDR *load_refscripthdr;

static NULISTHDR *load_conditionshdr;

static int condition_has_no_goto;

static char *load_path;

static void *load_pakfile;

static int ScriptErrorLevel;

static int ExpressionRequiredNameLookup;

static int ExpressionNameLookupFailed;

int AiParseExpressionFailed;

int AiEvalExpressionFailed;

static AIPACKET *AiEvalExpressionPacket;

static AISCRIPTPROCESS *AiEvalExpressionProcessor;

NULISTHDR global_aiscripts;

static void xState(NUFPAR *fp);
static void xParam(NUFPAR *fp);
static void xDeriveFromScript(NUFPAR *fp);
static void xInclude(NUFPAR *fp);
static void xConditions(NUFPAR *fp);
static void xActions(NUFPAR *fp);
static void xRefScript(NUFPAR *fp);
static void xEndState(NUFPAR *fp);

static NUFPCOMJMP cfgtab_State[] = {
    {"CONDITIONS", xConditions}, {"ACTIONS", xActions}, {"REFERENCESCRIPT", xRefScript}, {"}", xEndState}, {NULL, NULL},
};

static NUFPCOMJMP cfgtab_Script[] = {
    {"STATE", xState},     {"PARAM", xParam}, {"REFERENCESCRIPT", xRefScript}, {"DERIVEFROMSCRIPT", xDeriveFromScript},
    {"INCLUDE", xInclude}, {NULL, NULL},
};

static float Condition_Timer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_Random(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static void *Condition_AlwaysTrueInit(AISYS *aisys, char *arg);
static float Condition_AlwaysTrue(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static void *Condition_LocatorInit(AISYS *aisys, char *arg);
static float Condition_LocatorRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_LocatorRangeXZ(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_LocatorRangeY(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_GotLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerOnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentOnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_TimeOffPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_CurrentLocatorIs(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
void *Condition_TriggerAreaInit(AISYS *aisys, char *arg);
static float Condition_InTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_NearestPlayerRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_NearestPlayerXZRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static void *Condition_InLevelNodeInit(AISYS *aisys, char *arg);
static float Condition_InLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerInLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_EitherPlayerInLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_NodeRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_GotTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_Player2InTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_EitherPlayerInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_BaddyInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_GoodyInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_GotOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentIsAThreat(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentOnSamePath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_NearestOpponentRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_YawToOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentBelow(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OriginRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentToLocatorXZ(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_OpponentToLocatorY(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PlayerToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_NearestPlayerToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_PathBlocked(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_InterruptID(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
/* The linker folded its body into an identical condition of the game (GetNamedAPIObjectFn of the argument). */
void *Condition_IAmInit(AISYS *aisys, char *arg);
static float Condition_IAm(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_StuckTime(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);
static float Condition_Param(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg);

static int Action_Idle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetState(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_ResetTimer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_RetreatFromNearestOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                             float dt);
static int Action_RetreatFromOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                      float dt);
static int Action_MoveAwayFromPlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt);
static int Action_MoveAwayFromPlayer2(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                      float dt);
static int Action_SetCircleDirection(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt);
static int Action_Circle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_CircleOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_CirclePlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_FollowPlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_MoveAwayFromOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                       float dt);
static int Action_FollowOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_FacePlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_FaceOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_IgnoreWallSplines(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_CheckWallSplines(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_NoTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_FlatTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_ShadowTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_DontUseShadowTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                       float dt);
static int Action_DontPush(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_CanSeeBehind(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_RequiresLOS(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetFullPathSearch(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetViewDistance(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetMaxViewHeight(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetMinViewHeight(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetHearDistance(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetMoveRadius(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_GoToNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_GoToNodeRandom(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_GoToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_GoToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetRespawnLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_FollowPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_MoveAwayFromNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_BlockPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_PathConnectionObstacle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                         float dt);
static int Action_PathConnectionMaxLength(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                          float dt);
static int Action_NoLosCheck(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_ResetToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetInterrupt(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_ClearInterrupt(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetIgnoreAntinodes(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt);
static int Action_NoShadows(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
static int Action_SetParam(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);
/* Bionicle.ps2/gameaiscript.cpp: the game's own action. */
int Action_OverrideAnimation(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt);

AICONDITIONDEF api_aiconditiondefs[] = {
    {"PreviousResult", NULL, NULL},
    {"AlwaysTrue", Condition_AlwaysTrue, Condition_AlwaysTrueInit},
    {"LocatorRange", Condition_LocatorRange, Condition_LocatorInit},
    {"LocatorRangeXZ", Condition_LocatorRangeXZ, Condition_LocatorInit},
    {"LocatorRangeY", Condition_LocatorRangeY, Condition_LocatorInit},
    {"Timer", Condition_Timer, NULL},
    {"Random", Condition_Random, NULL},
    {"GotLocator", Condition_GotLocator, NULL},
    {"CurrentLocatorIs", Condition_CurrentLocatorIs, Condition_LocatorInit},
    {"InTriggerArea", Condition_InTriggerArea, Condition_TriggerAreaInit},
    {"PlayerRange", Condition_PlayerRange, NULL},
    {"NearestPlayerRange", Condition_NearestPlayerRange, NULL},
    {"NearestPlayerXZRange", Condition_NearestPlayerXZRange, NULL},
    {"InLevelNode", Condition_InLevelNode, Condition_InLevelNodeInit},
    {"PlayerInLevelNode", Condition_PlayerInLevelNode, Condition_InLevelNodeInit},
    {"EitherPlayerInLevelNode", Condition_EitherPlayerInLevelNode, Condition_InLevelNodeInit},
    {"NodeRange", Condition_NodeRange, Condition_InLevelNodeInit},
    {"GotTriggerArea", Condition_GotTriggerArea, NULL},
    {"PlayerInTriggerArea", Condition_PlayerInTriggerArea, Condition_TriggerAreaInit},
    {"Player2InTriggerArea", Condition_Player2InTriggerArea, Condition_TriggerAreaInit},
    {"EitherPlayerInTriggerArea", Condition_EitherPlayerInTriggerArea, Condition_TriggerAreaInit},
    {"BaddyInTriggerArea", Condition_BaddyInTriggerArea, Condition_TriggerAreaInit},
    {"GoodyInTriggerArea", Condition_GoodyInTriggerArea, Condition_TriggerAreaInit},
    {"OpponentInTriggerArea", Condition_OpponentInTriggerArea, Condition_TriggerAreaInit},
    {"GotOpponent", Condition_GotOpponent, NULL},
    {"OpponentIsAThreat", Condition_OpponentIsAThreat, NULL},
    {"OpponentOnSamePath", Condition_OpponentOnSamePath, NULL},
    {"OpponentRange", Condition_OpponentRange, NULL},
    {"NearestOpponentRange", Condition_NearestOpponentRange, NULL},
    {"YawToOpponent", Condition_YawToOpponent, NULL},
    {"OpponentBelow", Condition_OpponentBelow, NULL},
    {"OriginRange", Condition_OriginRange, NULL},
    {"OpponentToOrigin", Condition_OpponentToOrigin, NULL},
    {"PlayerToOrigin", Condition_PlayerToOrigin, NULL},
    {"OpponentToLocator", Condition_OpponentToLocator, Condition_LocatorInit},
    {"OpponentToLocatorXZ", Condition_OpponentToLocatorXZ, Condition_LocatorInit},
    {"OpponentToLocatorY", Condition_OpponentToLocatorY, Condition_LocatorInit},
    {"PlayerToLocator", Condition_PlayerToLocator, Condition_LocatorInit},
    {"NearestPlayerToLocator", Condition_NearestPlayerToLocator, Condition_LocatorInit},
    {"OnPath", Condition_OnPath, NULL},
    {"PlayerOnPath", Condition_PlayerOnPath, NULL},
    {"OpponentOnPath", Condition_OpponentOnPath, NULL},
    {"TimeOffPath", Condition_TimeOffPath, NULL},
    {"PathBlocked", Condition_PathBlocked, NULL},
    {"InterruptID", Condition_InterruptID, NULL},
    {"IAm", Condition_IAm, Condition_IAmInit},
    {"StuckTime", Condition_StuckTime, NULL},
    {"Param", Condition_Param, NULL},
    {NULL, NULL, NULL},
};

AIACTIONDEF api_aiactiondefs[] = {
    {"Idle", Action_Idle},
    {"SetState", Action_SetState},
    {"ResetTimer", Action_ResetTimer},
    {"RetreatFromNearestOpponent", Action_RetreatFromNearestOpponent},
    {"RetreatFromOpponent", Action_RetreatFromOpponent},
    {"MoveAwayFromPlayer", Action_MoveAwayFromPlayer},
    {"MoveAwayFromPlayer2", Action_MoveAwayFromPlayer2},
    {"SetCircleDirection", Action_SetCircleDirection},
    {"Circle", Action_Circle},
    {"CircleOpponent", Action_CircleOpponent},
    {"CirclePlayer", Action_CirclePlayer},
    {"FollowPlayer", Action_FollowPlayer},
    {"MoveAwayFromOpponent", Action_MoveAwayFromOpponent},
    {"FollowOpponent", Action_FollowOpponent},
    {"FacePlayer", Action_FacePlayer},
    {"FaceOpponent", Action_FaceOpponent},
    {"IgnoreWallSplines", Action_IgnoreWallSplines},
    {"CheckWallSplines", Action_CheckWallSplines},
    {"NoTerrain", Action_NoTerrain},
    {"FlatTerrain", Action_FlatTerrain},
    {"ShadowTerrain", Action_ShadowTerrain},
    {"DontUseShadowTerrain", Action_DontUseShadowTerrain},
    {"DontPush", Action_DontPush},
    {"CanSeeBehind", Action_CanSeeBehind},
    {"RequiresLOS", Action_RequiresLOS},
    {"SetFullPathSearch", Action_SetFullPathSearch},
    {"SetViewDistance", Action_SetViewDistance},
    {"SetMaxViewHeight", Action_SetMaxViewHeight},
    {"SetMinViewHeight", Action_SetMinViewHeight},
    {"SetHearDistance", Action_SetHearDistance},
    {"SetMoveRadius", Action_SetMoveRadius},
    {"GoToNode", Action_GoToNode},
    {"GoToNodeRandom", Action_GoToNodeRandom},
    {"GoToOrigin", Action_GoToOrigin},
    {"GoToLocator", Action_GoToLocator},
    {"SetLocator", Action_SetLocator},
    {"SetRespawnLocator", Action_SetRespawnLocator},
    {"FollowPath", Action_FollowPath},
    {"MoveAwayFromNode", Action_MoveAwayFromNode},
    {"OverrideAnimation", Action_OverrideAnimation},
    {"BlockPath", Action_BlockPath},
    {"PathConnectionObstacle", Action_PathConnectionObstacle},
    {"PathConnectionMaxLength", Action_PathConnectionMaxLength},
    {"NoLosCheck", Action_NoLosCheck},
    {"ResetToOrigin", Action_ResetToOrigin},
    {"SetInterrupt", Action_SetInterrupt},
    {"ClearInterrupt", Action_ClearInterrupt},
    {"SetIgnoreAntinodes", Action_SetIgnoreAntinodes},
    {"NoShadows", Action_NoShadows},
    {"SetParam", Action_SetParam},
    {NULL, NULL},
};

static __inline void *AIScriptAlloc(VARIPTR *buff, VARIPTR *endbuff, int size) {
    void *ret = NULL;

    if (buff != NULL && endbuff != NULL) {
        if (buff->intaddr + size < endbuff->intaddr) {
            ret = (void *)((buff->intaddr + 0xf) & ~0xf);
            buff->intaddr = ((buff->intaddr + 0xf) & ~0xf) + size;
        }
    }
    return ret;
}

/* Sets the script error level (0 to 2); any other value is ignored. */
void SetScriptErrorLevel(int level) {
    if (level >= 0 && level <= 2) {
        ScriptErrorLevel = level;
    }
}

/* The registered game conditions (RegisterAIScriptConditions) before the built-in ones. */
static AICONDITIONDEF *AIConditionDefFind(char *name) {
    AICONDITIONDEF *def;

    if (game_aiconditiondefs != NULL) {
        for (def = game_aiconditiondefs; def->name != NULL; def++) {
            if (NuStrICmp(name, def->name) == 0) {
                return def;
            }
        }
    }
    for (def = api_aiconditiondefs; def->name != NULL; def++) {
        if (NuStrICmp(name, def->name) == 0) {
            return def;
        }
    }
    return NULL;
}

static AIACTIONDEF *AIActionDefFind(char *name) {
    AIACTIONDEF *def;

    if (game_aiactiondefs != NULL) {
        for (def = game_aiactiondefs; def->name != NULL; def++) {
            if (NuStrICmp(name, def->name) == 0) {
                return def;
            }
        }
    }
    for (def = api_aiactiondefs; def->name != NULL; def++) {
        if (NuStrICmp(name, def->name) == 0) {
            return def;
        }
    }
    return NULL;
}

void RegisterAIScriptActions(AIACTIONDEF *def) {
    game_aiactiondefs = def;
}

void RegisterAIScriptConditions(AICONDITIONDEF *def) {
    game_aiconditiondefs = def;
}

AISTATE *AIStateFind(char *name, AISCRIPT *aiscript) {
    AISTATE *aistate = (AISTATE *)NuListGetHead(&aiscript->states);

    if (name != NULL) {
        for (; aistate != NULL; aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
            if (NuStrICmp(name, aistate->name) == 0) {
                goto end;
            }
        }
    }
    aistate = NULL;
end:
    return aistate;
}

AISCRIPT *AIScriptFind(AISYS *aisys, char *name, int can_use_default, int look_on_level_list, int look_on_global_list) {
    AISCRIPT *aiscript;

    if (name != NULL) {
        if (look_on_level_list && aisys != NULL) {
            for (aiscript = (AISCRIPT *)NuListGetHead(&aisys->aiscripts); aiscript != NULL;
                 aiscript = (AISCRIPT *)NuListGetNext(&aisys->aiscripts, &aiscript->lnk)) {
                if (NuStrICmp(name, aiscript->name) == 0) {
                    return aiscript;
                }
            }
        }
        if (look_on_global_list) {
            for (aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts); aiscript != NULL;
                 aiscript = (AISCRIPT *)NuListGetNext(&global_aiscripts, &aiscript->lnk)) {
                if (NuStrICmp(name, aiscript->name) == 0) {
                    return aiscript;
                }
            }
        }
    }
    if (can_use_default) {
        for (aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts); aiscript != NULL;
             aiscript = (AISCRIPT *)NuListGetNext(&global_aiscripts, &aiscript->lnk)) {
            if (NuStrICmp("default", aiscript->name) == 0) {
                return aiscript;
            }
        }
    }
    return NULL;
}

/* Copy str into the load buffer; NULL for an empty string. */
static char *AIScriptCopyString(char *str, VARIPTR *buff, VARIPTR *endbuff) {
    char *copystr = NULL;
    int size;

    if (str != NULL) {
        size = NuStrLen(str);
        if (size != 0) {
            copystr = AIScriptAlloc(buff, endbuff, size + 1);
            NuStrCpy(copystr, str);
        }
    }
    return copystr;
}

static int AiParseExpressionNameLoopup(char *varname, float *f, int *i) {
    float param;

    ExpressionRequiredNameLookup = 1;
    ExpressionNameLookupFailed = 1;
    param = 0.0f;
    if (GameParamToFloatFn != NULL) {
        if (GameParamToFloatFn(NULL, NULL, varname, &param)) {
            ExpressionNameLookupFailed = 0;
        }
    }
    if (f != NULL) {
        *f = param;
    }
    if (i != NULL) {
        *i = (int)param;
    }
    return 0;
}

float AiParseExpression(char *arg) {
    float val;

    ExpressionRequiredNameLookup = 0;
    ExpressionNameLookupFailed = 0;
    AiParseExpressionFailed = 0;
    val = NuRDPFVar(arg, AiParseExpressionNameLoopup);
    if (ExpressionNameLookupFailed) {
        AiParseExpressionFailed = 1;
    }
    return val;
}

static void xConditions(NUFPAR *fp) {
    int complexparamix = 0;
    AICONDITIONDEF *aiconditiondef;
    AICONDITION *aicondition;
    char *c;
    int ix;

    while (NuFParGetLine(fp)) {
        NuFParGetWord(fp);
        if (NuStrICmp(fp->wbuff, "}") == 0) {
            return;
        }
        if (NuStrICmp(fp->wbuff, "IF") == 0) {
            NuFParGetWord(fp);
            aiconditiondef = AIConditionDefFind(fp->wbuff);
            if (aiconditiondef != NULL) {
                aicondition = AIScriptAlloc(load_buff, load_endbuff, sizeof(AICONDITION));
                if (aicondition != NULL) {
                    memset(aicondition, 0, sizeof(AICONDITION));
                    NuListAppend(load_conditionshdr, &aicondition->lnk);
                    aicondition->conditiondef = aiconditiondef;
                    NuFParGetWord(fp);
                    if (NuStrICmp(fp->wbuff, "=") == 0 || NuStrICmp(fp->wbuff, "==") == 0) {
                        aicondition->type = 0;
                    } else if (NuStrICmp(fp->wbuff, "<") == 0) {
                        aicondition->type = 1;
                    } else if (NuStrICmp(fp->wbuff, ">") == 0) {
                        aicondition->type = 2;
                    } else if (NuStrICmp(fp->wbuff, "<=") == 0) {
                        aicondition->type = 3;
                    } else if (NuStrICmp(fp->wbuff, ">=") == 0) {
                        aicondition->type = 4;
                    } else if (NuStrICmp(fp->wbuff, "!=") == 0) {
                        aicondition->type = 5;
                    } else {
                        aicondition->arg = AIScriptCopyString(fp->wbuff, load_buff, load_endbuff);
                        NuFParGetWord(fp);
                        if (NuStrICmp(fp->wbuff, "=") == 0 || NuStrICmp(fp->wbuff, "==") == 0) {
                            aicondition->type = 0;
                        } else if (NuStrICmp(fp->wbuff, "<") == 0) {
                            aicondition->type = 1;
                        } else if (NuStrICmp(fp->wbuff, ">") == 0) {
                            aicondition->type = 2;
                        } else if (NuStrICmp(fp->wbuff, "<=") == 0) {
                            aicondition->type = 3;
                        } else if (NuStrICmp(fp->wbuff, ">=") == 0) {
                            aicondition->type = 4;
                        } else if (NuStrICmp(fp->wbuff, "!=") == 0) {
                            aicondition->type = 5;
                        }
                    }
                    NuFParGetWord(fp);
                    c = NuStrIStr(fp->wbuff, "param");
                    if (c != NULL) {
                        aicondition->paramix = NuAToI(c);
                        if (aicondition->paramix >= 0 && aicondition->paramix < 4) {
                            aicondition->useparamix = 1;
                        }
                    } else {
                        for (ix = 0; ix < 4; ix++) {
                            if (load_aiscript->scriptparams[ix].name != NULL &&
                                NuStrICmp(load_aiscript->scriptparams[ix].name, fp->wbuff) == 0) {
                                aicondition->paramix = ix;
                                aicondition->useparamix = 1;
                                break;
                            }
                        }
                    }
                    if (!aicondition->useparamix) {
                        aicondition->param = AiParseExpression(fp->wbuff);
                        if (AiParseExpressionFailed) {
                            aicondition->complexparam = 1;
                            aicondition->paramix = complexparamix;
                            complexparamix++;
                            aicondition->paramarg = AIScriptCopyString(fp->wbuff, load_buff, load_endbuff);
                        }
                    }
                    NuFParGetWord(fp);
                    if (NuStrICmp(fp->wbuff, "goto") == 0) {
                        NuFParGetWord(fp);
                        aicondition->nextstatename = AIScriptCopyString(fp->wbuff, load_buff, load_endbuff);
                    } else if (NuStrICmp(fp->wbuff, "and") == 0) {
                        aicondition->_and = 1;
                    }
                }
            }
        } else {
            NuStrChr(fp->wbuff, '{');
        }
    }
}

static void xActions(NUFPAR *fp) {
    char params[16][64];
    int nparams;
    int i;
    AIACTIONDEF *aiactiondef;
    AIACTION *aiaction;

    while (NuFParGetLine(fp)) {
        NuFParGetWord(fp);
        if (NuStrICmp(fp->wbuff, "}") == 0) {
            return;
        }
        aiactiondef = AIActionDefFind(fp->wbuff);
        if (aiactiondef != NULL) {
            aiaction = AIScriptAlloc(load_buff, load_endbuff, sizeof(AIACTION));
            if (aiaction != NULL) {
                memset(aiaction, 0, sizeof(AIACTION));
                NuListAppend(&load_aistate->actions, &aiaction->lnk);
                aiaction->actiondef = aiactiondef;
                nparams = 0;
                while (NuFParGetWord(fp)) {
                    if (NuStrCmp(fp->wbuff, "\\") == 0) {
                        NuFParGetLine(fp);
                    } else {
                        NuStrCpy(params[nparams], fp->wbuff);
                        nparams++;
                    }
                }
                if (nparams != 0) {
                    aiaction->params = AIScriptAlloc(load_buff, load_endbuff, nparams * sizeof(char *));
                    if (aiaction->params != NULL) {
                        aiaction->nparams = nparams;
                        for (i = 0; i < nparams; i++) {
                            aiaction->params[i] = AIScriptCopyString(params[i], load_buff, load_endbuff);
                        }
                    }
                }
            }
        } else {
            NuStrChr(fp->wbuff, '{');
        }
    }
}

/* The "}" of a state: the exe folded this with an identical function elsewhere (0x434670). */
static void xEndState(NUFPAR *fp) {
    NuFParPopCom(fp);
}

/* Open the script name (in the pak file when there is one) for parsing. */
static NUFPAR *AIScriptOpenParser(void *pakfile, char *name, char *path) {
    char scriptname[64];
    char tbuf[128];
    char *c;
    int hndl;
    int fh;
    void *addr;
    int size;
    NUFPAR *fp;

    fp = NULL;
    NuStrCpy(scriptname, name);
    c = NuStrIStr(scriptname, ".scp");
    if (c != NULL) {
        *c = 0;
        sprintf(tbuf, "%s\\%s", path, name);
        if (pakfile != NULL) {
            hndl = NuFilePakGetItem(pakfile, name);
            if (hndl != 0) {
                NuFilePakGetItemInfo(pakfile, hndl, &addr, &size);
                fh = NuMemFileOpen(addr, size, 0);
                if (fh != 0) {
                    fp = NuFParOpen(fh);
                    goto end;
                }
            }
        }
        fp = NuFParCreate(tbuf);
    }
end:
    return fp;
}

static void xState(NUFPAR *fp) {
    if (load_aiscript != NULL) {
        if (NuFParGetWord(fp)) {
            load_aistate = AIScriptAlloc(load_buff, load_endbuff, sizeof(AISTATE));
            load_refscripthdr = &load_aistate->refscripts;
            if (load_aistate != NULL) {
                memset(load_aistate, 0, sizeof(AISTATE));
                load_aistate->name = AIScriptCopyString(fp->wbuff, load_buff, load_endbuff);
                if (NuStrICmp(load_aistate->name, "Base") == 0) {
                    NuListInsert(&load_aiscript->states, &load_aistate->lnk);
                } else {
                    NuListAppend(&load_aiscript->states, &load_aistate->lnk);
                }
                NuFParPushCom(fp, cfgtab_State);
                while (NuFParGetLine(fp)) {
                    NuFParGetWord(fp);
                    load_conditionshdr = &load_aistate->conditions;
                    NuFParInterpretWord(fp);
                }
                NuFParPopCom(fp);
                load_refscripthdr = NULL;
                load_aistate = NULL;
                load_conditionshdr = NULL;
            }
        }
    }
}

static void xParam(NUFPAR *fp) {
    int i;

    if (load_aiscript != NULL) {
        i = NuFParGetInt(fp);
        if (i >= 0 && i < 4) {
            if (NuFParGetWord(fp)) {
                load_aiscript->scriptparams[i].name = AIScriptCopyString(fp->wbuff, load_buff, load_endbuff);
                load_aiscript->scriptparams[i].default_value = NuFParGetFloat(fp);
            }
        }
    }
}

static void AIScriptParseCommands(NUFPAR *fp, AISCRIPT *aiscript, VARIPTR *buff, VARIPTR *endbuff) {
    if (aiscript != NULL) {
        load_buff = buff;
        load_endbuff = endbuff;
        load_aiscript = aiscript;
        NuFParPushCom(fp, cfgtab_Script);
        while (NuFParGetLine(fp)) {
            NuFParGetWord(fp);
            load_refscripthdr = &aiscript->refscripts;
            NuFParInterpretWord(fp);
        }
        load_buff = NULL;
        load_endbuff = NULL;
        load_aiscript = NULL;
        load_refscripthdr = NULL;
    }
}

static void xDeriveFromScript(NUFPAR *fp) {
    char *c;
    int finished;

    if (load_aiscript != NULL && load_aiscript->derived_from == NULL) {
        load_aiscript->derived_from_level_script = 0;
        finished = 0;
        while (!finished && NuFParGetLine(fp)) {
            while (!finished && NuFParGetWord(fp)) {
                if (NuStrICmp(fp->wbuff, "}") == 0) {
                    finished = 1;
                } else if ((c = NuStrIStr(fp->wbuff, "Script")) != NULL) {
                    c += 7;
                    load_aiscript->derived_from = AIScriptCopyString(c, load_buff, load_endbuff);
                } else if (NuStrIStr(fp->wbuff, "Source")) {
                    if (NuStrIStr(fp->wbuff, "Global")) {
                        load_aiscript->derived_from_level_script = 0;
                    } else if (NuStrIStr(fp->wbuff, "Level")) {
                        load_aiscript->derived_from_level_script = 1;
                    }
                }
            }
        }
        if (load_aiscript->derived_from != NULL) {
            load_aiscript->needs_deriving = 1;
        }
    }
}

static void xRefScript(NUFPAR *fp) {
    VARIPTR buff;
    AIREFSCRIPT *refscript;
    char *c;
    int finished;

    if (load_refscripthdr != NULL) {
        buff = *load_buff;
        if (load_endbuff != NULL) {
            refscript = AIScriptAlloc(load_buff, load_endbuff, sizeof(AIREFSCRIPT));
            if (refscript != NULL) {
                memset(refscript, 0, sizeof(AIREFSCRIPT));
                finished = 0;
                while (!finished && NuFParGetLine(fp)) {
                    while (!finished && NuFParGetWord(fp)) {
                        if (NuStrICmp(fp->wbuff, "}") == 0) {
                            finished = 1;
                            break;
                        }
                        c = NuStrIStr(fp->wbuff, "Script");
                        if (c != NULL) {
                            c += 7;
                            refscript->name = AIScriptCopyString(c, load_buff, load_endbuff);
                        } else if ((c = NuStrIStr(fp->wbuff, "ReturnState")) != NULL) {
                            c += 12;
                            refscript->returnstatename = AIScriptCopyString(c, load_buff, load_endbuff);
                        } else if (NuStrICmp(fp->wbuff, "CONDITIONS") == 0) {
                            load_conditionshdr = &refscript->conditions;
                            condition_has_no_goto = 1;
                            xConditions(fp);
                            load_conditionshdr = NULL;
                            condition_has_no_goto = 0;
                        } else if (NuStrIStr(fp->wbuff, "Source")) {
                            if (NuStrIStr(fp->wbuff, "Global")) {
                                refscript->checkglobalscripts |= 1;
                            } else if (NuStrIStr(fp->wbuff, "Level")) {
                                refscript->checklevelscripts |= 1;
                            }
                        }
                    }
                }
                if (refscript->name != NULL) {
                    if (!refscript->checkglobalscripts && !refscript->checklevelscripts) {
                        refscript->checkglobalscripts = 1;
                        refscript->checklevelscripts = 1;
                    }
                    NuListAppend(load_refscripthdr, &refscript->lnk);
                } else {
                    *load_buff = buff;
                }
            }
        }
    }
}

static AISTATE *AIScriptCopyState(AISTATE *source_state, VARIPTR *buff, VARIPTR *endbuff) {
    AISTATE *aistate = NULL;
    AICONDITION *source_condition;
    AICONDITION *aicondition;
    AICONDITION *ref_condition;
    AIACTION *source_action;
    AIACTION *aiaction;
    AIREFSCRIPT *source_ref;
    AIREFSCRIPT *refscript;
    int i;
    NULISTHDR *list;

    aistate = AIScriptAlloc(buff, endbuff, sizeof(AISTATE));
    if (aistate != NULL) {
        aistate->name = AIScriptCopyString(source_state->name, buff, endbuff);
        list = &source_state->conditions;
        for (source_condition = (AICONDITION *)NuListGetHead(list); source_condition != NULL;
             source_condition = (AICONDITION *)NuListGetNext(list, &source_condition->lnk)) {
            aicondition = AIScriptAlloc(buff, endbuff, sizeof(AICONDITION));
            if (aicondition != NULL) {
                aicondition->param = source_condition->param;
                aicondition->type = source_condition->type;
                aicondition->paramix = source_condition->paramix;
                aicondition->_and = source_condition->_and;
                aicondition->useparamix = source_condition->useparamix;
                aicondition->arg = AIScriptCopyString(source_condition->arg, buff, endbuff);
                aicondition->varg = source_condition->varg;
                aicondition->conditiondef = source_condition->conditiondef;
                aicondition->nextstatename = AIScriptCopyString(source_condition->nextstatename, buff, endbuff);
                aicondition->nextstate = source_condition->nextstate;
                NuListAppend(&aistate->conditions, &aicondition->lnk);
            }
        }
        for (source_action = (AIACTION *)NuListGetHead(&source_state->actions); source_action != NULL;
             source_action = (AIACTION *)NuListGetNext(&source_state->actions, &source_action->lnk)) {
            aiaction = AIScriptAlloc(buff, endbuff, sizeof(AIACTION));
            if (aiaction != NULL) {
                aiaction->params = AIScriptAlloc(buff, endbuff, source_action->nparams * sizeof(char *));
                aiaction->nparams = source_action->nparams;
                for (i = 0; i < aiaction->nparams; i++) {
                    aiaction->params[i] = AIScriptCopyString(source_action->params[i], buff, endbuff);
                }
                aiaction->actiondef = source_action->actiondef;
                NuListAppend(&aistate->actions, &aiaction->lnk);
            }
        }
        for (source_ref = (AIREFSCRIPT *)NuListGetHead(&source_state->refscripts); source_ref != NULL;
             source_ref = (AIREFSCRIPT *)NuListGetNext(&source_state->refscripts, &source_ref->lnk)) {
            refscript = AIScriptAlloc(buff, endbuff, sizeof(AIREFSCRIPT));
            if (refscript != NULL) {
                refscript->name = AIScriptCopyString(source_ref->name, buff, endbuff);
                refscript->returnstatename = AIScriptCopyString(source_ref->returnstatename, buff, endbuff);
                refscript->checkglobalscripts = source_ref->checkglobalscripts;
                refscript->checklevelscripts = source_ref->checklevelscripts;
                for (ref_condition = (AICONDITION *)NuListGetHead(&source_ref->conditions); ref_condition != NULL;
                     ref_condition = (AICONDITION *)NuListGetNext(&source_ref->conditions, &ref_condition->lnk)) {
                    aicondition = AIScriptAlloc(buff, endbuff, sizeof(AICONDITION));
                    if (aicondition != NULL) {
                        aicondition->param = ref_condition->param;
                        aicondition->type = ref_condition->type;
                        aicondition->paramix = ref_condition->paramix;
                        aicondition->_and = ref_condition->_and;
                        aicondition->useparamix = ref_condition->useparamix;
                        aicondition->arg = AIScriptCopyString(ref_condition->arg, buff, endbuff);
                        aicondition->varg = ref_condition->varg;
                        aicondition->conditiondef = ref_condition->conditiondef;
                        aicondition->nextstatename = AIScriptCopyString(ref_condition->nextstatename, buff, endbuff);
                        aicondition->nextstate = ref_condition->nextstate;
                        NuListAppend(&refscript->conditions, &aicondition->lnk);
                    }
                }
                NuListAppend(&aistate->refscripts, &refscript->lnk);
            }
        }
    }
    return aistate;
}

/* Fill in a script that derives from another one: the states and parameters it doesn't
 * have itself. 0 when the script it derives from still has to be built first. */
static int AIScriptBuildDerivedScript(AISCRIPT *script, VARIPTR *buff, VARIPTR *endbuff, AISYS *aisys) {
    AISCRIPT *derived;
    AISTATE *source_state;
    AISTATE *aistate;
    AISTATE *newstate;
    AICONDITION *aicondition;
    int i;

    if (script != NULL && script->derived_from != NULL && script->needs_deriving) {
        derived = AIScriptFind(aisys, script->derived_from, 0, script->derived_from_level_script, !script->derived_from_level_script);
        if (derived != NULL && derived != script) {
            if (derived->needs_deriving) {
                return 0;
            }
            for (source_state = (AISTATE *)NuListGetHead(&derived->states); source_state != NULL;
                 source_state = (AISTATE *)NuListGetNext(&derived->states, &source_state->lnk)) {
                for (aistate = (AISTATE *)NuListGetHead(&script->states); aistate != NULL;
                     aistate = (AISTATE *)NuListGetNext(&script->states, &aistate->lnk)) {
                    if (NuStrICmp(source_state->name, aistate->name) == 0) {
                        break;
                    }
                }
                if (aistate == NULL) {
                    newstate = AIScriptCopyState(source_state, buff, endbuff);
                    if (newstate != NULL) {
                        NuListAppend(&script->states, &newstate->lnk);
                    }
                }
            }
            for (i = 0; i < 4; i++) {
                if (derived->scriptparams[i].name != NULL && script->scriptparams[i].name == NULL) {
                    script->scriptparams[i].name = AIScriptCopyString(derived->scriptparams[i].name, buff, endbuff);
                    script->scriptparams[i].default_value = derived->scriptparams[i].default_value;
                }
            }
            for (aistate = (AISTATE *)NuListGetHead(&script->states); aistate != NULL;
                 aistate = (AISTATE *)NuListGetNext(&script->states, &aistate->lnk)) {
                for (aicondition = (AICONDITION *)NuListGetHead(&aistate->conditions); aicondition != NULL;
                     aicondition = (AICONDITION *)NuListGetNext(&aistate->conditions, &aicondition->lnk)) {
                    aicondition->nextstate = AIStateFind(aicondition->nextstatename, script);
                }
            }
        }
        script->needs_deriving = 0;
    }
    return 1;
}

void AIScriptFindRefScripts(AISYS *aisys, AISCRIPT *aiscript) {
    AIREFSCRIPT *refscript;
    AIREFSCRIPT *next;
    AISTATE *aistate;
    AICONDITION *aicondition;

    if (aisys != NULL && aiscript != NULL) {
        for (refscript = (AIREFSCRIPT *)NuListGetHead(&aiscript->refscripts); refscript != NULL; refscript = next) {
            next = (AIREFSCRIPT *)NuListGetNext(&aiscript->refscripts, &refscript->lnk);
            refscript->script = AIScriptFind(aisys, refscript->name, 1, refscript->checklevelscripts, refscript->checkglobalscripts);
            if (refscript->script != NULL && refscript->script != aiscript) {
                refscript->returnstate = AIStateFind(refscript->returnstatename, aiscript);
                for (aicondition = (AICONDITION *)NuListGetHead(&refscript->conditions); aicondition != NULL;
                     aicondition = (AICONDITION *)NuListGetNext(&refscript->conditions, &aicondition->lnk)) {
                    if (aicondition->conditiondef->init != NULL) {
                        aicondition->varg = aicondition->conditiondef->init(aisys, aicondition->arg);
                    }
                }
            } else {
                NuListRemove(&aiscript->refscripts, &refscript->lnk);
            }
        }
        for (aistate = (AISTATE *)NuListGetHead(&aiscript->states); aistate != NULL;
             aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
            for (refscript = (AIREFSCRIPT *)NuListGetHead(&aistate->refscripts); refscript != NULL; refscript = next) {
                next = (AIREFSCRIPT *)NuListGetNext(&aistate->refscripts, &refscript->lnk);
                refscript->script = AIScriptFind(aisys, refscript->name, 1, refscript->checklevelscripts, refscript->checkglobalscripts);
                if (refscript->script == NULL) {
                    NuListRemove(&aiscript->refscripts, &refscript->lnk);
                } else if (refscript->script == aiscript) {
                    NuListRemove(&aiscript->refscripts, &refscript->lnk);
                }
                refscript->returnstate = AIStateFind(refscript->returnstatename, aiscript);
                for (aicondition = (AICONDITION *)NuListGetHead(&refscript->conditions); aicondition != NULL;
                     aicondition = (AICONDITION *)NuListGetNext(&refscript->conditions, &aicondition->lnk)) {
                    if (aicondition->conditiondef->init != NULL) {
                        aicondition->varg = aicondition->conditiondef->init(aisys, aicondition->arg);
                    }
                }
            }
        }
    }
}

void AIScriptInitConditions(AISYS *aisys) {
    AISCRIPT *aiscript;
    AISTATE *aistate;
    AICONDITION *aicondition;

    aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts);
    if (aisys != NULL) {
        for (aiscript = (AISCRIPT *)NuListGetHead(&aisys->aiscripts); aiscript != NULL;
             aiscript = (AISCRIPT *)NuListGetNext(&aisys->aiscripts, &aiscript->lnk)) {
            for (aistate = (AISTATE *)NuListGetHead(&aiscript->states); aistate != NULL;
                 aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
                for (aicondition = (AICONDITION *)NuListGetHead(&aistate->conditions); aicondition != NULL;
                     aicondition = (AICONDITION *)NuListGetNext(&aistate->conditions, &aicondition->lnk)) {
                    if (aicondition->conditiondef->init != NULL) {
                        aicondition->varg = aicondition->conditiondef->init(aisys, aicondition->arg);
                    }
                }
            }
            aiscript->base = AIStateFind("Base", aiscript);
            AIScriptFindRefScripts(aisys, aiscript);
        }
    }
    for (aiscript = (AISCRIPT *)NuListGetHead(&global_aiscripts); aiscript != NULL;
         aiscript = (AISCRIPT *)NuListGetNext(&global_aiscripts, &aiscript->lnk)) {
        for (aistate = (AISTATE *)NuListGetHead(&aiscript->states); aistate != NULL;
             aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
            for (aicondition = (AICONDITION *)NuListGetHead(&aistate->conditions); aicondition != NULL;
                 aicondition = (AICONDITION *)NuListGetNext(&aistate->conditions, &aicondition->lnk)) {
                if (aicondition->conditiondef->init != NULL) {
                    aicondition->varg = aicondition->conditiondef->init(aisys, aicondition->arg);
                }
            }
        }
        aiscript->base = AIStateFind("Base", aiscript);
        AIScriptFindRefScripts(aisys, aiscript);
    }
}

static int AIScriptNextAction(AISCRIPTPROCESS *processor) {
    NULISTLNK *lnk;

    if (processor != NULL) {
        if (processor->aiactionlnk != NULL) {
            lnk = NuListGetNext(&processor->aistate->actions, processor->aiactionlnk);
        } else {
            lnk = NuListGetHead(&processor->aistate->actions);
        }
        if (lnk != NULL) {
            processor->aiactionlnk = lnk;
            processor->firsttimeaction |= 1;
        } else {
            processor->aiactionlnk = NULL;
        }
        return 1;
    }
    return 0;
}

void AIScriptSetState(AISCRIPTPROCESS *processor, AISTATE *aistate) {
    if (processor != NULL && aistate != NULL) {
        processor->aistate = aistate;
        processor->aiactionlnk = NULL;
        processor->new_aistate = NULL;
        processor->paramstack[0].firsttimestate = 1;
        AIScriptNextAction(processor);
    }
}

int AIScriptSetStateByName(AISCRIPTPROCESS *processor, char *name) {
    AISTATE *aistate;

    if (name != NULL && processor != NULL && processor->aiscript != NULL) {
        aistate = AIStateFind(name, processor->aiscript);
        if (aistate != NULL) {
            AIScriptSetState(processor, aistate);
            return 1;
        }
    }
    return 0;
}

void AIScriptProcessorInit(AISYS *aisys, AIPACKET *ai, AISCRIPTPROCESS *processor, AICREATURE *aicreat, char *scriptname,
                           char *startstatename, int can_use_default_script, AISCRIPT *aiscript, AISTATE *startstate) {
    int i;

    if (processor != NULL) {
        if (aiscript != NULL || (aiscript = AIScriptFind(aisys, scriptname, can_use_default_script, 1, 1)) != NULL) {
            processor->aiscript = aiscript;
            processor->new_aistate = NULL;
            if (processor->base_aiscript == NULL) {
                processor->base_aiscript = aiscript;
            }
            if (aicreat != NULL) {
                for (i = 0; i != 4; i++) {
                    processor->scriptparams[i] = aicreat->scriptparams[i];
                }
                i = 0;
                do {
                    if ((((u64)2 << i) & aicreat->flags) == 0) {
                        processor->scriptparams[i] = aiscript->scriptparams[i].default_value;
                    }
                    i++;
                } while (i < 4);
            } else {
                for (i = 0; i != 4; i++) {
                    processor->scriptparams[i] = aiscript->scriptparams[i].default_value;
                }
            }
            if (startstate != NULL || (startstatename != NULL && (startstate = AIStateFind(startstatename, aiscript)) != NULL) ||
                (processor->aiscript != NULL && (startstate = AIStateFind("Base", processor->aiscript)) != NULL)) {
                // Exact, but this spelling is a guess: AIScriptSetState stores in the other order
                if (startstate != NULL) {
                    processor->paramstack[0].firsttimestate = 1;
                    processor->new_aistate = NULL;
                    processor->aiactionlnk = NULL;
                    processor->aistate = startstate;
                    AIScriptNextAction(processor);
                }
            }
        }
        processor->interrupt_priority = 0;
        processor->interrupt_id = 0;
        processor->interrupt_timer = 0.0f;
        processor->interrupt_state = NULL;
    }
}

float AIParamToFloat(AISCRIPTPROCESS *processor, char *param) {
    char *c;
    int ix;

    if (param != NULL) {
        if (processor != NULL) {
            c = NuStrIStr(param, "param");
            if (c != NULL) {
                ix = NuAToI(c);
                if (ix >= 0 && ix < 4) {
                    return processor->scriptparams[ix];
                }
            } else if (processor->aiscript != NULL) {
                for (ix = 0; ix < 4; ix++) {
                    if (processor->aiscript->scriptparams[ix].name != NULL &&
                        NuStrICmp(processor->aiscript->scriptparams[ix].name, param) == 0) {
                        return processor->scriptparams[ix];
                    }
                }
            }
        }
        return NuAToF(param);
    }
    return 0.0f;
}

static int AiEvalExpressionNameLoopup(char *varname, float *f, int *i) {
    float param = 0.0f;

    if (NuStrICmp(varname, "Rand") == 0) {
        param = NuRandFloat();
    } else if (NuStrICmp(varname, "false") == 0) {
        param = 0.0f;
    } else if (NuStrICmp(varname, "true") == 0) {
        param = 1.0f;
    } else if (GameParamToFloatFn == NULL || !GameParamToFloatFn(AiEvalExpressionPacket, AiEvalExpressionProcessor, varname, &param)) {
        param = AIParamToFloat(AiEvalExpressionProcessor, varname);
    }
    if (f != NULL) {
        *f = param;
    }
    if (i != NULL) {
        *i = (int)param;
    }
    return 0;
}

float AIParamToFloatEx(AIPACKET *ai, AISCRIPTPROCESS *processor, char *param) {
    char *c;
    int isnumber;
    float val;

    isnumber = 1;
    for (c = param; *c != 0; c++) {
        if (*c < -0x2d || *c > '9' || *c == '/') {
            isnumber = 0;
            break;
        }
    }
    if (isnumber) {
        return NuAToF(param);
    }
    AiEvalExpressionProcessor = processor;
    AiEvalExpressionPacket = ai;
    val = NuRDPFVar(param, AiEvalExpressionNameLoopup);
    AiEvalExpressionProcessor = NULL;
    return val;
}

typedef union uAlwaysTrue_u {
    float f;
    void *v;
} uAlwaysTrue;

/* True when the area (a bit per object id in its checks mask) contains the object. */
#define AREA_HAS(area, obj) ((((u64)1 << (obj)->objid) & (area)->checks) != 0)

static float Condition_Timer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    return processor->script_timer;
}

static float Condition_Random(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    float result = NuRandFloat();

    return result;
}

static void *Condition_AlwaysTrueInit(AISYS *aisys, char *arg) {
    uAlwaysTrue res;

    res.f = 1.0f;
    if (arg != NULL && NuStrLen(arg) != 0) {
        res.f = NuAToF(arg);
    }
    return res.v;
}

static float Condition_AlwaysTrue(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    uAlwaysTrue res;

    res.v = varg;
    return res.f;
}

static float Condition_LocatorRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL && ai->apiobj != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return NuVecDist(&ai->aipos, &locator->pos, &dp);
        }
    }
    return FLT_MAX;
}

static float Condition_LocatorRangeXZ(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL && ai->apiobj != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return NuVecXZDist(&ai->aipos, &locator->pos, &dp);
        }
    }
    return FLT_MAX;
}

static float Condition_LocatorRangeY(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AILOCATOR *locator;

    if (ai != NULL && ai->apiobj != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return ai->apiobj->pos.y - locator->pos.y;
        }
    }
    return 0.0f;
}

static float Condition_GotLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->locator != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->pathinfo.onpath) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_PlayerOnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (aisys->player != NULL && aisys->player->ai->pathinfo.onpath) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OpponentOnPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL && ai->opponent->ai->pathinfo.onpath) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_TimeOffPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL) {
        return ai->time_off_path;
    }
    return 0.0f;
}

static float Condition_CurrentLocatorIs(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (varg != NULL && ai != NULL && ai->locator == varg) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_InTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area;

    if (ai != NULL && ai->apiobj != NULL) {
        area = (AIAREA *)varg;
        if (area != NULL || (area = ai->area) != NULL) {
            if (AREA_HAS(area, ai->apiobj)) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

static float Condition_PlayerRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;

    if (ai != NULL && ai->apiobj != NULL && aisys != NULL && aisys->player != NULL) {
        return NuVecDist(&aisys->player->pos, &ai->apiobj->pos, &dp);
    }
    return FLT_MAX;
}

static float Condition_NearestPlayerRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    float range = FLT_MAX;
    NUVEC dp;

    if (ai != NULL && ai->apiobj != NULL) {
        if (aisys != NULL) {
            if (aisys->player != NULL) {
                range = NuVecDistSqr(&aisys->player->pos, &ai->apiobj->pos, &dp);
            }
            if (aisys->player2 != NULL) {
                float r2 = NuVecDistSqr(&aisys->player2->pos, &ai->apiobj->pos, &dp);
                if (r2 < range) {
                    range = r2;
                }
            }
            if (range != FLT_MAX) {
                range = NuFsqrt(range);
            }
        }
    }
    return range;
}

static float Condition_NearestPlayerXZRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    float range = FLT_MAX;
    NUVEC dp;

    if (ai != NULL && ai->apiobj != NULL) {
        if (aisys != NULL) {
            if (aisys->player != NULL) {
                range = NuVecXZDistSqr(&aisys->player->pos, &ai->apiobj->pos, &dp);
            }
            if (aisys->player2 != NULL) {
                float r2 = NuVecXZDistSqr(&aisys->player2->pos, &ai->apiobj->pos, &dp);
                if (r2 < range) {
                    range = r2;
                }
            }
            if (range != FLT_MAX) {
                range = NuFsqrt(range);
            }
        }
    }
    return range;
}

static void *Condition_InLevelNodeInit(AISYS *aisys, char *arg) {
    if (aisys != NULL && aisys->aipathsys != NULL && aisys->aipathsys->npaths != 0) {
        return AIPathFindNode(aisys, aisys->aipathsys->levelpath, arg);
    }
    return NULL;
}

static float Condition_InLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && varg != NULL && aisys != NULL) {
        if (ai->insidenodeix == ((AIPATHNODE *)varg - aisys->aipathsys->levelpath->nodes)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

static float Condition_PlayerInLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (aisys != NULL && aisys->player != NULL && varg != NULL) {
        if (aisys->player->ai->insidenodeix == ((AIPATHNODE *)varg - aisys->aipathsys->levelpath->nodes)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

static float Condition_EitherPlayerInLevelNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (aisys != NULL && varg != NULL) {
        if ((aisys->player != NULL && aisys->player->ai->insidenodeix == ((AIPATHNODE *)varg - aisys->aipathsys->levelpath->nodes)) ||
            (aisys->player2 != NULL && aisys->player2->ai->insidenodeix == ((AIPATHNODE *)varg - aisys->aipathsys->levelpath->nodes))) {
            return 1.0f;
        }
    }
    return 0.0f;
}

static float Condition_NodeRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;

    if (ai != NULL && ai->apiobj != NULL && varg != NULL) {
        return NuVecDist(&((AIPATHNODE *)varg)->p, &ai->apiobj->pos, &dp);
    }
    return FLT_MAX;
}

static float Condition_GotTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->area != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_PlayerInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area;

    if (aisys != NULL && aisys->player != NULL) {
        area = (AIAREA *)varg;
        if (area != NULL || (ai != NULL && (area = ai->area) != NULL)) {
            if (AREA_HAS(area, aisys->player)) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

static float Condition_Player2InTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area;

    if (aisys != NULL && aisys->player2 != NULL) {
        area = (AIAREA *)varg;
        if (area != NULL || (ai != NULL && (area = ai->area) != NULL)) {
            if (AREA_HAS(area, aisys->player2)) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

static float Condition_EitherPlayerInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area;

    if (aisys != NULL) {
        area = (AIAREA *)varg;
        if (area != NULL || (ai != NULL && (area = ai->area) != NULL)) {
            if ((aisys->player != NULL && AREA_HAS(area, aisys->player)) || (aisys->player2 != NULL && AREA_HAS(area, aisys->player2))) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

static float Condition_BaddyInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area = (AIAREA *)varg;

    if (area != NULL || (ai != NULL && (area = ai->area) != NULL)) {
        if (area->flags & 4) {
            return 1.0f;
        }
    }
    return 0.0f;
}

static float Condition_GoodyInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area = (AIAREA *)varg;

    if (area != NULL || (ai != NULL && (area = ai->area) != NULL)) {
        if (area->flags & 2) {
            return 1.0f;
        }
    }
    return 0.0f;
}

void *Condition_TriggerAreaInit(AISYS *aisys, char *arg) {
    if (arg != NULL) {
        return AISysFindArea(aisys, arg);
    }
    return NULL;
}

static float Condition_OpponentInTriggerArea(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AIAREA *area;

    if (ai != NULL && ai->opponent != NULL && ai->apiobj != NULL) {
        area = (AIAREA *)varg;
        if (area != NULL || (area = ai->area) != NULL) {
            if (AREA_HAS(area, ai->opponent)) {
                return 1.0f;
            }
        }
    }
    return 0.0f;
}

static float Condition_GotOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OpponentIsAThreat(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL && ai->opponent_is_threat) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OpponentOnSamePath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL && ai->pathinfo.path != NULL && ai->opponent->ai != NULL &&
        ai->pathinfo.path == ai->opponent->ai->pathinfo.path) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OpponentRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL) {
        return ai->opponent_rng;
    }
    return FLT_MAX;
}

static float Condition_NearestOpponentRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->nearest_opponent != NULL) {
        return ai->nearest_opponent_range;
    }
    return FLT_MAX;
}

static float Condition_YawToOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;

    if (ai != NULL && ai->opponent != NULL) {
        dp.x = ai->opponent->pos.x - ai->apiobj->pos.x;
        dp.z = ai->opponent->pos.z - ai->apiobj->pos.z;
        NuVecRotateY(&dp, &dp, -ai->apiobj->unk_28a);
        return (float)NuAtan2D(dp.x, dp.z) * (360.0f / 65536.0f);
    }
    return -180.0f;
}

static float Condition_OpponentBelow(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->opponent != NULL && ai->apiobj->pos.y - 0.1f > ai->opponent->pos.y) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_OriginRange(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AICREATURE *aicreat;

    if (ai != NULL && ai->apiobj != NULL && ai->creatdataix != 0xff && aisys != NULL) {
        aicreat = &aisys->creatures[ai->creatdataix];
        return NuVecDist(&ai->aipos, &aicreat->pos, &dp);
    }
    return 0.0f;
}

static float Condition_OpponentToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AICREATURE *aicreat;

    if (aisys != NULL && ai != NULL && ai->opponent != NULL && ai->creatdataix != 0xff) {
        aicreat = &aisys->creatures[ai->creatdataix];
        return NuVecDist(&ai->opponent->pos, &aicreat->pos, &dp);
    }
    return FLT_MAX;
}

static float Condition_PlayerToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AICREATURE *aicreat;

    if (aisys != NULL && ai != NULL && aisys->player != NULL && ai->creatdataix != 0xff) {
        aicreat = &aisys->creatures[ai->creatdataix];
        return NuVecDist(&aisys->player->pos, &aicreat->pos, &dp);
    }
    return FLT_MAX;
}

static void *Condition_LocatorInit(AISYS *aisys, char *arg) {
    if (arg != NULL) {
        return AIPathFindLocator(aisys, arg);
    }
    return NULL;
}

static float Condition_OpponentToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL && ai->opponent != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return NuVecDist(&ai->opponent->pos, &locator->pos, &dp);
        }
    }
    return FLT_MAX;
}

static float Condition_OpponentToLocatorXZ(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL && ai->opponent != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return NuVecXZDist(&ai->opponent->pos, &locator->pos, &dp);
        }
    }
    return FLT_MAX;
}

static float Condition_OpponentToLocatorY(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    AILOCATOR *locator;

    if (ai != NULL && ai->opponent != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return ai->opponent->pos.y - locator->pos.y;
        }
    }
    return FLT_MAX;
}

static float Condition_PlayerToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL && aisys != NULL && aisys->player != NULL) {
        locator = (AILOCATOR *)varg;
        if (locator != NULL || (locator = ai->locator) != NULL) {
            return NuVecDist(&aisys->player->pos, &locator->pos, &dp);
        }
    }
    return FLT_MAX;
}

static float Condition_NearestPlayerToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    float nearest = FLT_MAX;
    NUVEC dp;
    AILOCATOR *locator;

    if (ai != NULL) {
        if (aisys != NULL) {
            locator = (AILOCATOR *)varg;
            if (locator != NULL || (locator = ai->locator) != NULL) {
                if (aisys->player != NULL) {
                    nearest = NuVecDistSqr(&aisys->player->pos, &locator->pos, &dp);
                }
                if (aisys->player2 != NULL) {
                    float nearest2 = NuVecDistSqr(&aisys->player2->pos, &locator->pos, &dp);
                    if (nearest2 < nearest) {
                        nearest = nearest2;
                    }
                }
                nearest = (nearest == FLT_MAX) ? nearest : NuFsqrt(nearest);
            }
        }
    }
    return nearest;
}

static float Condition_PathBlocked(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->stuck_path_cnx_blocked) {
        return 1.0f;
    }
    return 0.0f;
}

static float Condition_InterruptID(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (processor != NULL) {
        return (float)processor->interrupt_id;
    }
    return -1.0f;
}

static float Condition_IAm(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    APIOBJECT *apiobj;

    if (ai != NULL && (apiobj = ai->apiobj) != NULL) {
        if (apiobj == varg ||
            (apiobj->character_data != NULL && apiobj->character_data->name != NULL && NuStrICmp(apiobj->character_data->name, arg) == 0)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

static float Condition_StuckTime(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    if (ai != NULL && ai->apiobj != NULL) {
        return ai->apiobj->stuck_time;
    }
    return 0.0f;
}

static float Condition_Param(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char *arg, void *varg) {
    return AIParamToFloatEx(ai, processor, arg);
}

static int Action_SetState(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    if (init) {
        if (nparams != 0) {
            processor->new_aistate = AIStateFind(params[0], processor->aiscript);
        }
    }
    return 0;
}

static int Action_ResetTimer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    float mintime = 0.0f;
    float maxtime = 0.0f;
    float time = 0.0f;
    char *c;
    int i;

    if (init) {
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                mintime = AIParamToFloatEx(ai, processor, c + 8);
            } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                maxtime = AIParamToFloatEx(ai, processor, c + 8);
            } else if ((c = NuStrIStr(params[i], "time")) != NULL) {
                time = AIParamToFloatEx(ai, processor, c + 5);
            }
        }
        if (mintime == 0.0f && maxtime == 0.0f) {
            processor->script_timer = time;
        } else {
            processor->script_timer = (1.0f - NuRandFloat()) * mintime + NuRandFloat() * maxtime;
        }
    }
    return 1;
}

static int Action_Idle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    int frames = 0;
    float mintime = 0.0f;
    float maxtime = 0.0f;
    char *c;

    if (init) {
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                mintime = AIParamToFloatEx(ai, processor, c += NuStrLen("mintime") + 1);
            } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                maxtime = AIParamToFloatEx(ai, processor, c += NuStrLen("maxtime") + 1);
            } else if ((c = NuStrIStr(params[i], "frames")) != NULL) {
                frames = (int)AIParamToFloatEx(ai, processor, c += NuStrLen("frames") + 1);
            } else {
                processor->action_timer = AIParamToFloatEx(ai, processor, params[i]);
            }
        }
        if (frames != 0) {
            processor->action_data1 = (unsigned char)(frames < 0 ? 0 : frames > 0xff ? 0xff : frames);
            return 0;
        }
        if (processor->action_timer == 0.0f && maxtime > mintime) {
            processor->action_timer = (maxtime - mintime) * NuRandFloat() + mintime;
            return 0;
        }
    } else {
        if (processor->action_data1 != 0) {
            processor->action_data1--;
            if (processor->action_data1 == 0) {
                return 1;
            }
        } else if (processor->action_timer > 0.0f) {
            processor->action_timer -= dt;
            if (processor->action_timer <= 0.0f) {
                processor->action_timer = 0.0f;
                return 1;
            }
        }
        return 0;
    }
    return 0;
}

void FollowAPIObject(APIOBJECT *apiobj, APIOBJECT *tgtobj, unsigned char flags, float goalrange) {
    int mode;
    NUVEC *p;

    if (flags & 1) {
        if (apiobj->ai->pathinfo.path != NULL && apiobj->ai->pathinfo.path == tgtobj->ai->pathinfo.path) {
            if (!tgtobj->ai->pathinfo.onpath && apiobj->ai->pathinfo.cnx == tgtobj->ai->pathinfo.cnx) {
                mode = AIMOVE_DIRECTLYTOWARDS;
                p = &tgtobj->ai->aipos;
            } else if (apiobj->ai->pathinfo.cnx != NULL && tgtobj->ai->pathinfo.cnx != NULL &&
                       !apiobj->ai->special_route_cannot_reach_destination &&
                       (apiobj->ai->pathinfo.path->routes[apiobj->ai->pathinfo.cnx->ix[0]][tgtobj->ai->pathinfo.cnx->ix[0]] != 0xff ||
                        apiobj->ai->pathinfo.cnx->ix[0] == tgtobj->ai->pathinfo.cnx->ix[0])) {
                mode = AIMOVE_TOWARDS;
                p = &tgtobj->ai->pathpos;
            } else {
                mode = AIMOVE_DIRECTLYTOWARDS;
                p = &tgtobj->ai->aipos;
            }
        } else {
            mode = AIMOVE_DIRECTLYTOWARDS;
            p = &tgtobj->ai->aipos;
        }
    } else {
        mode = AIMOVE_TOWARDS;
        p = &tgtobj->ai->pathpos;
    }
    AIMoveInstruction(apiobj->ai, p, (flags & 2) ? 0.0f : tgtobj->ai->mover, &tgtobj->ai->pathinfo, mode, goalrange);
}

static int Action_FollowOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    APIOBJECT *opp;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "ignore_radius") == 0) {
                    processor->action_data1 |= 2;
                } else if (NuStrICmp(params[i], "can_go_off_path") == 0) {
                    processor->action_data1 |= 1;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    opp = ai->opponent;
    if (opp != NULL && opp->ai != NULL) {
        FollowAPIObject(ai->apiobj, opp, processor->action_data1, ai->goalrange);
    }
    return 0;
}

static int Action_FollowPlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    APIOBJECT *player;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "ignore_radius") == 0) {
                    processor->action_data1 |= 2;
                } else if (NuStrICmp(params[i], "can_go_off_path") == 0) {
                    processor->action_data1 |= 1;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    player = aisys->player;
    if (player != NULL && player->ai != NULL) {
        FollowAPIObject(ai->apiobj, player, processor->action_data1, ai->goalrange);
    }
    return 0;
}

static int Action_SetCircleDirection(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt) {
    int i;

    if (ai != NULL && ai->apiobj != NULL && init && nparams != 0) {
        for (i = 0; i < nparams; i++) {
            if (NuStrICmp(params[i], "Clockwise") == 0) {
                ai->clockwise = 1;
            } else if (NuStrICmp(params[i], "AntiClockwise") == 0) {
                ai->clockwise = 0;
            } else if (NuStrICmp(params[i], "Reverse") == 0) {
                ai->clockwise ^= 1;
            } else if (NuStrICmp(params[i], "Random") == 0) {
                if (NuRandFloat() > 0.5f) {
                    ai->clockwise = 1;
                } else {
                    ai->clockwise = 0;
                }
            }
        }
        return 1;
    }
    return 1;
}

static int Action_Circle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    char *c;
    NUVEC dp;
    NUVEC *p;
    AIPATHINFO *pathinfo;
    AICREATURE *aicreat;
    AILOCATOR *locator;

    if (ai != NULL && aisys != NULL && aisys->player != NULL) {
        if (init) {
            for (i = 0; i < nparams; i++) {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    if (NuStrICmp(params[i], "ANTICLOCKWISE") == 0) {
                        ai->clockwise = 0;
                    } else if (NuStrICmp(params[i], "CLOCKWISE") == 0) {
                        ai->clockwise = 1;
                    } else if (NuStrICmp(params[i], "REVERSE") == 0) {
                        ai->clockwise ^= 1;
                    } else if (NuStrICmp(params[i], "facing") == 0) {
                        processor->action_data1 |= 1;
                    } else if (NuStrICmp(params[i], "currentdist") == 0) {
                        processor->action_data1 |= 4;
                    } else if ((c = NuStrIStr(params[i], "locator=")) != NULL) {
                        processor->action_data3 = AIPathFindLocator(aisys, c + 8);
                        if (processor->action_data3 != NULL) {
                            processor->action_data1 |= 0x10;
                        }
                    } else if (NuStrIStr(params[i], "current_position") != NULL) {
                        processor->action_data1 |= 8;
                        processor->action_pos = ai->aipos;
                    } else if (NuStrICmp(params[i], "origin") == 0) {
                        if (ai->creatdataix != 0xff) {
                            processor->action_data1 |= 0x20;
                        }
                    } else {
                        ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                    }
                }
            }
            if ((processor->action_data1 & 0x38) == 0) {
                processor->action_data1 |= 8;
                processor->action_pos = ai->aipos;
            }
        }
        if (processor->action_data1 & 8) {
            pathinfo = &ai->pathinfo;
            p = &processor->action_pos;
        } else if (processor->action_data1 & 0x10) {
            locator = (AILOCATOR *)processor->action_data3;
            pathinfo = &locator->pathinfo;
            p = &locator->pos;
        } else if (processor->action_data1 & 0x20) {
            aicreat = &aisys->creatures[ai->creatdataix];
            pathinfo = &aicreat->pathinfo;
            p = &aicreat->pos;
        } else {
            return 0;
        }
        if (pathinfo != NULL && p != NULL) {
            if (processor->action_data1 & 4) {
                ai->goalrange = NuVecXZDist(&ai->aipos, p, &dp);
            }
            AIMoveInstruction(ai, p, 0.0f, pathinfo, AIMOVE_CIRCLE, ai->goalrange);
            if (processor->action_data1 & 1) {
                ai->facepos = p;
            }
        }
        return 0;
    }
    return 1;
}

static int Action_CirclePlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    NUVEC dp;
    NUVEC *p;

    if (ai != NULL && aisys != NULL && aisys->player != NULL) {
        if (init) {
            for (i = 0; i < nparams; i++) {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    if (NuStrICmp(params[i], "ANTICLOCKWISE") == 0) {
                        ai->clockwise = 0;
                    } else if (NuStrICmp(params[i], "CLOCKWISE") == 0) {
                        ai->clockwise = 1;
                    } else if (NuStrICmp(params[i], "REVERSE") == 0) {
                        ai->clockwise ^= 1;
                    } else if (NuStrICmp(params[i], "facing") == 0) {
                        processor->action_data1 |= 1;
                    } else if (NuStrICmp(params[i], "can_go_off_path") == 0) {
                        processor->action_data1 |= 2;
                    } else if (NuStrICmp(params[i], "currentdist") == 0) {
                        processor->action_data1 |= 4;
                    } else {
                        ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                    }
                }
            }
        }
        if (aisys->player != NULL) {
            if (processor->action_data1 & 4) {
                ai->goalrange = NuVecXZDist(&ai->aipos, &aisys->player->ai->pathpos, &dp);
            }
            if (processor->action_data1 & 2) {
                p = &aisys->player->ai->aipos;
            } else {
                p = &aisys->player->ai->pathpos;
            }
            AIMoveInstruction(ai, p, aisys->player->ai->mover, &aisys->player->ai->pathinfo, AIMOVE_CIRCLE, ai->goalrange);
            if (processor->action_data1 & 1) {
                ai->facepos = p;
            }
        }
        return 0;
    }
    return 1;
}

static int Action_CircleOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;
    NUVEC dp;
    NUVEC *p;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "ANTICLOCKWISE") == 0) {
                    ai->clockwise = 0;
                } else if (NuStrICmp(params[i], "CLOCKWISE") == 0) {
                    ai->clockwise = 1;
                } else if (NuStrICmp(params[i], "REVERSE") == 0) {
                    ai->clockwise ^= 1;
                } else if (NuStrICmp(params[i], "facing") == 0) {
                    processor->action_data1 |= 1;
                } else if (NuStrICmp(params[i], "can_go_off_path") == 0) {
                    processor->action_data1 |= 2;
                } else if (NuStrICmp(params[i], "currentdist") == 0) {
                    processor->action_data1 |= 4;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    if (ai->opponent != NULL && ai->opponent->ai != NULL) {
        if (processor->action_data1 & 4) {
            ai->goalrange = NuVecXZDist(&ai->aipos, &ai->opponent->ai->pathpos, &dp);
        }
        if (processor->action_data1 & 2) {
            p = &ai->opponent->ai->aipos;
        } else {
            p = &ai->opponent->ai->pathpos;
        }
        AIMoveInstruction(ai, p, ai->opponent->ai->mover, &ai->opponent->ai->pathinfo, AIMOVE_CIRCLE, ai->goalrange);
        if (processor->action_data1 & 1) {
            ai->facepos = p;
        }
    }
    return 0;
}

static int Action_MoveAwayFromOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                       float dt) {
    int i;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "face") == 0) {
                    processor->action_data1 = 1;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    if (ai->opponent != NULL && ai->opponent->ai != NULL) {
        AIMoveInstruction(ai, &ai->opponent->ai->pathpos, ai->opponent->ai->mover, &ai->opponent->ai->pathinfo, AIMOVE_RETREAT,
                          ai->goalrange);
        if (processor->action_data1 != 0) {
            ai->facepos = &ai->opponent->pos;
        }
    }
    return 0;
}

static int Action_MoveAwayFromPlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt) {
    int i;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "face") == 0) {
                    processor->action_data1 = 1;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    if (aisys->player != NULL) {
        AIMoveInstruction(ai, &aisys->player->ai->pathpos, aisys->player->ai->mover, &aisys->player->ai->pathinfo, AIMOVE_RETREAT,
                          ai->goalrange);
    }
    return 0;
}

static int Action_MoveAwayFromPlayer2(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                      float dt) {
    int i;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        for (i = 0; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                if (NuStrICmp(params[i], "face") == 0) {
                    processor->action_data1 = 1;
                } else {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
        }
    }
    if (aisys->player2 != NULL) {
        AIMoveInstruction(ai, &aisys->player2->ai->pathpos, aisys->player2->ai->mover, &aisys->player2->ai->pathinfo, AIMOVE_RETREAT,
                          ai->goalrange);
    }
    return 0;
}

static int Action_RetreatFromOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                      float dt) {
    int i;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        i = 0;
        ai->goalrange = 1.0f;
        if (nparams > 0) {
            do {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
                i++;
            } while (i < nparams);
        }
    }
    if (ai->opponent != NULL && ai->opponent->ai != NULL) {
        AIMoveInstruction(ai, &ai->opponent->ai->pathpos, ai->opponent->ai->mover, &ai->opponent->ai->pathinfo, AIMOVE_RETREAT,
                          ai->goalrange);
    }
    return 0;
}

static int Action_RetreatFromNearestOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                             float dt) {
    int i;
    AIPACKET *oai;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        i = 0;
        ai->goalrange = 1.0f;
        if (nparams > 0) {
            do {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
                i++;
            } while (i < nparams);
        }
    }
    if (ai->nearest_opponent != NULL) {
        oai = ai->nearest_opponent->ai;
        AIMoveInstruction(ai, &oai->pathpos, oai->mover, &oai->pathinfo, AIMOVE_RETREAT, ai->goalrange);
    }
    return 0;
}

static int Action_FacePlayer(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    float mintime = 0.0f;
    float maxtime = 0.0f;
    char *c;
    int i = 0;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        if (nparams > 0) {
            do {
                if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                    mintime = AIParamToFloatEx(ai, processor, c + 8);
                } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                    maxtime = AIParamToFloatEx(ai, processor, c + 8);
                } else {
                    processor->action_timer = AIParamToFloatEx(ai, processor, params[i]);
                }
                i++;
            } while (i < nparams);
        }
        if (processor->action_timer == 0.0f && maxtime > mintime) {
            processor->action_timer = (maxtime - mintime) * NuRandFloat() + mintime;
        }
    }
    if (aisys->player != NULL) {
        ai->facepos = &aisys->player->pos;
    }
    if (processor->action_timer > 0.0f) {
        processor->action_timer -= dt;
        if (processor->action_timer <= 0.0f) {
            processor->action_timer = 0.0f;
            return 1;
        }
    }
    return 0;
}

static int Action_FaceOpponent(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    float mintime = 0.0f;
    float maxtime = 0.0f;
    NUVEC dp;
    char *c;
    int i;
    APIOBJECT *opp;

    if (ai == NULL) {
        return 1;
    }
    if (init) {
        processor->action_data1 = 0;
        i = 0;
        if (nparams > 0) {
            do {
                if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                    mintime = AIParamToFloatEx(ai, processor, c + 8);
                } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                    maxtime = AIParamToFloatEx(ai, processor, c + 8);
                } else if ((c = NuStrIStr(params[i], "faceoffset")) != NULL) {
                    processor->action_data4 = AIParamToFloatEx(ai, processor, c + 11);
                } else {
                    processor->action_timer = AIParamToFloatEx(ai, processor, params[i]);
                }
                i++;
            } while (i < nparams);
        }
        if (processor->action_timer == 0.0f && maxtime > mintime) {
            processor->action_timer = (maxtime - mintime) * NuRandFloat() + mintime;
        }
    }
    opp = ai->opponent;
    if (opp != NULL && opp->ai != NULL) {
        if (processor->action_data4 == 0.0f) {
            ai->facepos = &opp->pos;
        } else {
            dp.x = opp->pos.z - ai->apiobj->pos.z;
            dp.z = ai->apiobj->pos.x - opp->pos.x;
            dp.y = 0.0f;
            NuVecNorm(&dp, &dp);
            processor->action_pos.x = dp.x * processor->action_data4 + ai->opponent->pos.x;
            processor->action_pos.y = ai->opponent->pos.y;
            processor->action_pos.z = dp.z * processor->action_data4 + ai->opponent->pos.z;
            ai->facepos = &processor->action_pos;
        }
    }
    if (processor->action_timer > 0.0f) {
        processor->action_timer -= dt;
        if (processor->action_timer <= 0.0f) {
            processor->action_timer = 0.0f;
            return 1;
        }
    }
    return 0;
}

static int Action_IgnoreWallSplines(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                    float dt) {
    int i;

    if (ai == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->ignore_wallsplines |= 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->ignore_wallsplines = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_CheckWallSplines(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->check_wallsplines |= 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->check_wallsplines = 0;
            }
            i++;
        } while (i < nparams);
    }
    if (ai->check_wallsplines) {
        ai->ignore_wallsplines |= 1;
    }
    return 1;
}

static int Action_NoTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->no_terrain = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->no_terrain = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_NoLosCheck(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->dont_check_los = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->dont_check_los = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_FlatTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->flat_terrain = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->flat_terrain = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_ShadowTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->shadow_terrain = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->shadow_terrain = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_DontUseShadowTerrain(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                       float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->dont_use_shadow_terrain = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->dont_use_shadow_terrain = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_DontPush(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->dontpush = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->dontpush = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_CanSeeBehind(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->can_see_behind = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->can_see_behind = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_RequiresLOS(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->requires_los = 1;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->requires_los = 0;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_SetFullPathSearch(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                    float dt) {
    int i;

    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    i = 0;
    ai->apiobj->full_path_search_off = 0;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->full_path_search_off = 1;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_SetViewDistance(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    APIOBJECT *apiobj;

    if (ai == NULL || (apiobj = ai->apiobj) == NULL || !init) {
        return 1;
    }
    if (ai->creatdataix != 0xff) {
        apiobj->viewdistance = aisys->creatures[ai->creatdataix].viewdistance;
    } else if (GetViewRangeFn != NULL) {
        ai->apiobj->viewdistance = GetViewRangeFn(apiobj->character_model->model_id);
    } else {
        apiobj->viewdistance = 1.0f;
    }
    if (nparams != 0 && NuStrICmp(params[0], "default") != 0) {
        ai->apiobj->viewdistance = AIParamToFloatEx(ai, processor, params[0]);
    }
    return 1;
}

static int Action_SetMinViewHeight(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    APIOBJECT *apiobj;

    if (ai == NULL || (apiobj = ai->apiobj) == NULL || !init) {
        return 1;
    }
    if (ai->creatdataix != 0xff) {
        apiobj->minviewheight = aisys->creatures[ai->creatdataix].minviewheight;
    } else if (GetMinViewHeightFn != NULL) {
        ai->apiobj->minviewheight = GetMinViewHeightFn(apiobj->character_model->model_id);
    } else {
        apiobj->minviewheight = 1.0f;
    }
    if (nparams != 0 && NuStrICmp(params[0], "default") != 0) {
        ai->apiobj->minviewheight = AIParamToFloatEx(ai, processor, params[0]);
    }
    return 1;
}

static int Action_SetMaxViewHeight(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    APIOBJECT *apiobj;

    if (ai == NULL || (apiobj = ai->apiobj) == NULL || !init) {
        return 1;
    }
    if (ai->creatdataix != 0xff) {
        apiobj->maxviewheight = aisys->creatures[ai->creatdataix].maxviewheight;
    } else if (GetMaxViewHeightFn != NULL) {
        ai->apiobj->maxviewheight = GetMaxViewHeightFn(apiobj->character_model->model_id);
    } else {
        apiobj->maxviewheight = 1.0f;
    }
    if (nparams != 0 && NuStrICmp(params[0], "default") != 0) {
        ai->apiobj->maxviewheight = AIParamToFloatEx(ai, processor, params[0]);
    }
    return 1;
}

static int Action_SetHearDistance(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    APIOBJECT *apiobj;

    if (ai == NULL || (apiobj = ai->apiobj) == NULL || !init) {
        return 1;
    }
    if (ai->creatdataix != 0xff) {
        apiobj->heardistance = aisys->creatures[ai->creatdataix].heardistance;
    } else if (GetHearDistanceFn != NULL) {
        ai->apiobj->heardistance = GetHearDistanceFn(apiobj->character_model->model_id);
    } else {
        apiobj->heardistance = 1.0f;
    }
    if (nparams != 0 && NuStrICmp(params[0], "default") != 0) {
        ai->apiobj->heardistance = AIParamToFloatEx(ai, processor, params[0]);
    }
    return 1;
}

static int Action_SetMoveRadius(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    if (ai == NULL || ai->apiobj == NULL || !init) {
        return 1;
    }
    ai->mover = ai->apiobj->RADIUS + ai->apiobj->RADIUS;
    if (nparams != 0 && NuStrICmp(params[0], "default") != 0) {
        ai->mover = AIParamToFloatEx(ai, processor, params[0]);
    }
    return 1;
}

static int Action_GoToNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    AIPATHNODE *node;
    AIPATH *path;
    AIPATHCNX *cnx;
    int i;
    float dist;
    NUVEC dp;

    if (ai == NULL || ai->apiobj == NULL || ai->pathinfo.path == NULL || ai->pathinfo.cnx == NULL) {
        return 1;
    }
    if (init) {
        if (nparams != 0) {
            for (i = 1; i < nparams; i++) {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                }
            }
            node = AIPathFindNode(aisys, ai->pathinfo.path, params[0]);
            processor->action_data3 = node;
            if (node != NULL && node->ncnx != 0) {
                path = ai->pathinfo.path;
                i = (int)(node - path->nodes);
                processor->action_pathinfo.path = path;
                cnx = node->cnxs[0];
                processor->action_pathinfo.cnx = cnx;
                if (cnx->ix[0] == i) {
                    processor->action_pathinfo.dist = 0.0f;
                } else {
                    processor->action_pathinfo.dist = 1.0f;
                }
                processor->action_pathinfo.dir = 0;
                processor->action_pathinfo.onpath |= 1;
                processor->action_pathinfo.width = 0.0f;
                AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_TOWARDS, ai->goalrange);
            } else {
                return 1;
            }
        }
    } else {
        node = (AIPATHNODE *)processor->action_data3;
        if (node == NULL) {
            return 1;
        }
        dist = NuVecXZDistSqr(&ai->aipos, &node->p, &dp);
        AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_TOWARDS, ai->goalrange);
        if (dist < node->r2) {
            return 1;
        }
    }
    return 0;
}

static int Action_GoToNodeRandom(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    AIPATHNODE *node;
    AIPATH *path;
    AIPATHCNX *cnx;
    int i;
    float dist;
    NUVEC dp;

    if (ai == NULL || ai->apiobj == NULL || ai->pathinfo.path == NULL || ai->pathinfo.cnx == NULL) {
        return 1;
    }
    if (init) {
        if (nparams != 0) {
            i = (int)(NuRandFloat() * (float)nparams);
            if (i >= nparams) {
                i = nparams - 1;
            }
            node = AIPathFindNode(aisys, ai->pathinfo.path, params[i]);
            processor->action_data3 = node;
            if (node != NULL && node->ncnx != 0) {
                path = ai->pathinfo.path;
                i = (int)(node - path->nodes);
                processor->action_pathinfo.path = path;
                cnx = node->cnxs[0];
                processor->action_pathinfo.cnx = cnx;
                if (cnx->ix[0] == i) {
                    processor->action_pathinfo.dist = 0.0f;
                } else {
                    processor->action_pathinfo.dist = 1.0f;
                }
                processor->action_pathinfo.dir = 0;
                processor->action_pathinfo.onpath |= 1;
                processor->action_pathinfo.width = 0.0f;
                AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_TOWARDS, ai->goalrange);
            } else {
                return 1;
            }
        }
    } else {
        node = (AIPATHNODE *)processor->action_data3;
        if (node == NULL) {
            return 1;
        }
        dist = NuVecXZDistSqr(&ai->aipos, &node->p, &dp);
        AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_TOWARDS, ai->goalrange);
        if (dist < node->r2) {
            return 1;
        }
    }
    return 0;
}

static int Action_GoToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    AICREATURE *aicreat;
    int i;
    float mintime = 0.0f;
    float maxtime;
    char *c;
    NUVEC dp;
    float dist;
    float goalrange;
    NUVEC *v;
    maxtime = 0.0f;

    if (ai == NULL || ai->apiobj == NULL || ai->pathinfo.path == NULL || ai->pathinfo.cnx == NULL || (ai->apiobj->flags & 0x400) == 0 ||
        ai->creatdataix == 0xff) {
        return 1;
    }
    aicreat = &aisys->creatures[ai->creatdataix];
    if (init) {
        ai->goalrange = 0.2f;
        if (nparams != 0) {
            for (i = 0; i < nparams; i++) {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    if ((c = NuStrIStr(params[i], "waittime")) != NULL) {
                        processor->action_timer = AIParamToFloatEx(ai, processor, (c += NuStrLen("waittime") + 1));
                    } else if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                        mintime = AIParamToFloatEx(ai, processor, (c += NuStrLen("mintime") + 1));
                    } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                        maxtime = AIParamToFloatEx(ai, processor, (c += NuStrLen("maxtime") + 1));
                    } else if (NuStrICmp(params[i], "xz_rangecheck") == 0) {
                        processor->action_data2 = 1;
                    } else {
                        if ((c = NuStrIStr(params[i], "goalrange")) != NULL) {
                            ai->goalrange = AIParamToFloatEx(ai, processor, (c += NuStrLen("goalrange") + 1));
                        } else {
                            ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                        }
                    }
                }
            }
        }
        if (processor->action_timer == 0.0f) {
            if (maxtime > mintime) {
                processor->action_timer = (maxtime - mintime) * NuRandFloat() + mintime;
            } else {
                processor->action_timer = 0.01f;
            }
        }
        AIMoveInstruction(ai, &aicreat->pos, 0.0f, &aicreat->pathinfo, AIMOVE_TOWARDS, ai->goalrange);
        processor->action_pos.x = 0.0f;
        processor->action_pos.y = 0.0f;
        processor->action_pos.z = 1.0f;
        NuVecRotateY(&processor->action_pos, &processor->action_pos, aicreat->roty);
        NuVecAdd(&processor->action_pos, &processor->action_pos, &aicreat->pos);
    } else {
        v = &aicreat->pos;
        AIMoveInstruction(ai, v, 0.0f, &aicreat->pathinfo, AIMOVE_TOWARDS, ai->goalrange);
        if (processor->action_data2 != 0) {
            dist = NuVecXZDistSqr(&ai->aipos, v, &dp);
        } else {
            dist = NuVecDistSqr(&ai->aipos, v, &dp);
        }
        goalrange = ai_moveradius + ai->goalrange;
        goalrange = ai->apiobj->xz_vel * dt + goalrange;
        if (dist < goalrange * goalrange) {
            ai->facepos = &processor->action_pos;
            if (processor->action_timer > 0.0f) {
                processor->action_timer -= dt;
                if (processor->action_timer < 0.0f) {
                    processor->action_timer = 0.0f;
                }
            } else {
                return 1;
            }
        }
    }
    return 0;
}

static int Action_SetLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    char *c;
    signed char id;
    char buf[64];
    int personal = 0;
    int indexed = 0;
    int random = 0;
    char *name = NULL;
    int i;

    if (ai != NULL && ai->apiobj != NULL && ai->apiobj->objptr != NULL && ai->pathinfo.path != NULL && ai->pathinfo.cnx != NULL && init &&
        (ai->locator = NULL, nparams > 0)) {
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "name")) != NULL) {
                name = c + 5;
            } else if (NuStrIStr(params[i], "personal") != NULL) {
                personal = 1;
            } else if (NuStrIStr(params[i], "indexed") != NULL) {
                indexed = 1;
            } else if ((c = NuStrIStr(params[i], "random")) != NULL) {
                random = (int)AIParamToFloatEx(ai, (AISCRIPTPROCESS *)ai, c + 7);
            }
        }
        if (name != NULL) {
            if (indexed == 0 || (id = ai->apiobj->player_id) == -1) {
                if (personal == 0 || ai->apiobj->character_data == NULL) {
                    if (random != 0) {
                        sprintf(buf, "%s_%d", name, NuRand(NULL) % random);
                    } else {
                        sprintf(buf, name);
                    }
                } else {
                    sprintf(buf, "%s_%s", name, ai->apiobj->character_data->name);
                }
            } else {
                sprintf(buf, "%s_%d", name, (int)id);
            }
            ai->locator = AIPathFindLocator(aisys, buf);
        }
    }
    return 1;
}

static int Action_SetRespawnLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                    float dt) {
    AILOCATOR *locators[32];
    int n;
    int i;
    char *c;

    if (ai != NULL && ai->apiobj != NULL && ai->apiobj->objptr != NULL && init) {
        ai->respawn_locator = ai->locator;
        n = 0;
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "locator")) != NULL && n < 32) {
                locators[n] = AIPathFindLocator(aisys, c + 8);
                if (locators[n] != NULL) {
                    n++;
                }
            }
        }
        if (n != 0) {
            ai->respawn_locator = locators[NuRand(NULL) % n];
        }
    }
    return 1;
}

static int Action_GoToLocator(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    char buf[64];
    int personal = 0;
    int indexed = 0;
    int random = 0;
    float mintime = 0.0f;
    float maxtime = 0.0f;
    float dist;
    float r;
    int i;
    char *c;
    signed char id;
    AILOCATOR *locator;
    NUVEC dp;
    int mode;
    int fl;

    if (ai == NULL || ai->apiobj == NULL || ai->apiobj->objptr == NULL || ai->pathinfo.path == NULL || ai->pathinfo.cnx == NULL) {
        return 1;
    }
    if (init) {
        processor->action_data1 = 0;
        processor->action_data3 = ai->locator;
        if (nparams != 0) {
            for (i = 0; i < nparams; i++) {
                if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                    if (NuStrIStr(params[i], "name") == NULL && NuStrIStr(params[i], "teleport") == NULL) {
                        if (NuStrIStr(params[i], "personal") != NULL) {
                            personal = 1;
                        } else if (NuStrIStr(params[i], "indexed") != NULL) {
                            indexed = 1;
                        } else if ((c = NuStrIStr(params[i], "random")) != NULL) {
                            random = (int)AIParamToFloatEx(ai, processor, c += NuStrLen("random") + 1);
                        } else if ((c = NuStrIStr(params[i], "waittime")) != NULL) {
                            processor->action_timer = AIParamToFloatEx(ai, processor, c += NuStrLen("waittime") + 1);
                        } else if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                            mintime = AIParamToFloatEx(ai, processor, c += NuStrLen("mintime") + 1);
                        } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                            maxtime = AIParamToFloatEx(ai, processor, c += NuStrLen("maxtime") + 1);
                        } else if ((c = NuStrIStr(params[i], "goalrange")) != NULL) {
                            ai->goalrange = AIParamToFloatEx(ai, processor, c += NuStrLen("goalrange") + 1);
                        } else if (NuStrICmp(params[i], "on_ground") == 0) {
                            processor->action_data1 |= 1;
                        } else if (NuStrICmp(params[i], "xz_rangecheck") == 0) {
                            processor->action_data1 |= 2;
                        } else if (NuStrICmp(params[i], "face_opponent") == 0) {
                            processor->action_data1 |= 4;
                        } else if (NuStrICmp(params[i], "ignore_path") == 0) {
                            processor->action_data1 |= 8;
                        } else if (NuStrICmp(params[i], "must_reach_destination") == 0) {
                            processor->action_data1 |= 0x10;
                        } else {
                            ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
                        }
                    } else {
                        i++;
                        if (i < nparams) {
                            if (indexed != 0 && (id = ai->apiobj->player_id) != -1) {
                                sprintf(buf, "%s_%d", params[i], (int)id);
                            } else if (personal != 0 && ai->apiobj->character_data != NULL) {
                                sprintf(buf, "%s_%s", params[i], ai->apiobj->character_data->name);
                            } else if (random != 0) {
                                sprintf(buf, "%s_%d", params[i], NuRand(NULL) % random);
                            } else {
                                sprintf(buf, params[i]);
                            }
                            processor->action_data3 = AIPathFindLocator(aisys, buf);
                        }
                        if (NuStrIStr(params[i - 1], "teleport") != NULL) {
                            locator = (AILOCATOR *)processor->action_data3;
                            if (locator == NULL) {
                                return 1;
                            }
                            ai->apiobj->pos = locator->pos;
                            return 1;
                        }
                    }
                }
            }
        }
        if (processor->action_timer == 0.0f) {
            if (maxtime > mintime) {
                processor->action_timer = (maxtime - mintime) * NuRandFloat() + mintime;
            } else {
                processor->action_timer = 0.01f;
            }
        }
        locator = (AILOCATOR *)processor->action_data3;
        if (locator != NULL) {
            if (processor->action_data1 & 8) {
                AIMoveInstruction(ai, &locator->pos, 0.0f, &locator->pathinfo, AIMOVE_DIRECTLYTOWARDS, ai->goalrange);
            } else {
                AIMoveInstruction(ai, &locator->pos, 0.0f, &locator->pathinfo, AIMOVE_TOWARDS, ai->goalrange);
            }
            processor->action_pos.x = 0.0f;
            processor->action_pos.y = 0.0f;
            processor->action_pos.z = 1.0f;
            NuVecRotateY(&processor->action_pos, &processor->action_pos, locator->roty);
            NuVecAdd(&processor->action_pos, &processor->action_pos, &locator->pos);
        } else {
            return 1;
        }
    } else {
        locator = (AILOCATOR *)processor->action_data3;
        if (locator != NULL) {
            if (processor->action_data1 & 8) {
                AIMoveInstruction(ai, &locator->pos, 0.0f, &locator->pathinfo, AIMOVE_DIRECTLYTOWARDS, ai->goalrange);
            } else {
                AIMoveInstruction(ai, &locator->pos, 0.0f, &locator->pathinfo, AIMOVE_TOWARDS, ai->goalrange);
            }
            if ((processor->action_data1 & 4) && ai->opponent != NULL) {
                ai->facepos = &ai->opponent->pos;
            }
            fl = processor->action_data1;
            if (!((fl & 1) && ai->apiobj->ground == 0)) {
                dist = (fl & 2) != 0 ? NuVecXZDistSqr(&ai->aipos, &locator->pos, &dp) : NuVecDistSqr(&ai->aipos, &locator->pos, &dp);
                r = ai_moveradius + ai->goalrange;
                r = dt * ai->apiobj->xz_vel + r;
                if (r * r > dist) {
                    if ((processor->action_data1 & 4) == 0 || ai->opponent == NULL) {
                        ai->facepos = &processor->action_pos;
                    }
                    if (processor->action_timer > 0.0f) {
                        processor->action_timer -= dt;
                        if (processor->action_timer < 0.0f) {
                            processor->action_timer = 0.0f;
                        }
                    } else {
                        return 1;
                    }
                } else {
                    if (ai->stuck_path_cnx_blocked && (processor->action_data1 & 0x10) != 0 && AIBigJumpToDestinationFn != NULL &&
                        AIBigJumpToDestinationFn(ai->apiobj, &locator->pos) != 0) {
                        return 1;
                    }
                }
            }
        } else {
            return 1;
        }
    }
    return 0;
}

static int Action_FollowPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    float mintime = 0.0f;
    float maxtime = 0.0f;
    int i = 0;
    char *c;

    if (ai != NULL && ai->apiobj != NULL && ai->apiobj->objptr != NULL) {
        if (ai->pathinfo.path != NULL && ai->pathinfo.cnx != NULL) {
            if (init && (ai->nextcnx = NULL, 0 < nparams)) {
                do {
                    if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                        if ((c = NuStrIStr(params[i], "mintime")) != NULL) {
                            mintime = AIParamToFloatEx(ai, processor, c + 8);
                        } else if ((c = NuStrIStr(params[i], "maxtime")) != NULL) {
                            maxtime = AIParamToFloatEx(ai, processor, c + 8);
                        } else {
                            processor->action_timer = AIParamToFloatEx(ai, processor, params[i]);
                        }
                    }
                    i++;
                } while (i < nparams);
                if (maxtime > mintime) {
                    processor->action_timer = (1.0f - NuRandFloat()) * mintime + NuRandFloat() * maxtime;
                }
            }
            AIMoveInstruction(ai, NULL, 0.0f, NULL, AIMOVE_WANDER, ai->goalrange);
            if (processor->action_timer > 0.0f) {
                processor->action_timer -= dt;
                if (processor->action_timer <= 0.0f) {
                    return 1;
                }
            }
            return 0;
        }
        return 0;
    }
    return 1;
}

static int Action_MoveAwayFromNode(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    AIPATHNODE *node;
    NUVEC dp;
    float dist;
    int ix;
    int i;

    if (ai == NULL || ai->apiobj == NULL || ai->pathinfo.path == NULL || ai->pathinfo.cnx == NULL) {
        return 1;
    }
    if (init) {
        if (nparams == 0) {
            return 0;
        }
        for (i = 1; i < nparams; i++) {
            if (AIActionParseSpeedFn == NULL || !AIActionParseSpeedFn(params[i], &ai->speed)) {
                ai->goalrange = AIParamToFloatEx(ai, processor, params[i]);
            }
        }
        node = AIPathFindNode(aisys, ai->pathinfo.path, params[0]);
        processor->action_data3 = node;
        if (node != NULL && node->ncnx != 0) {
            ix = (int)(node - ai->pathinfo.path->nodes);
            AISysCharacterSetPath(ai, ai->pathinfo.path);
            processor->action_pathinfo.cnx = node->cnxs[0];
            if (processor->action_pathinfo.cnx->ix[0] == ix) {
                processor->action_pathinfo.dist = 0.0f;
            } else {
                processor->action_pathinfo.dist = 1.0f;
            }
            processor->action_pathinfo.dir = 0;
            processor->action_pathinfo.onpath |= 1;
            processor->action_pathinfo.width = 0.0f;
            AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_RETREAT, ai->goalrange);
        } else {
            return 1;
        }
    } else {
        node = (AIPATHNODE *)processor->action_data3;
        if (node == NULL) {
            return 1;
        }
        dist = NuVecXZDistSqr(&ai->aipos, &node->p, &dp);
        if (dist < node->r2) {
            return 1;
        }
        AIMoveInstruction(ai, &node->p, 0.0f, &processor->action_pathinfo, AIMOVE_RETREAT, ai->goalrange);
    }
    return 0;
}

/* Block (or unblock) the connection from the node called from to the one called to. */
int Action_OverrideAnimation(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    i16 from;
    i16 to;
    int i;
    char *str;

    from = -1;
    to = -1;
    if (ai != NULL && ai->apiobj != NULL && ai->apiobj->objptr != NULL && init) {
        for (i = 0; i < nparams; i++) {
            if (NuStrICmp(params[i], "from=All") == 0) {
                from = apicharsys->model_id_capacity;
            } else if ((str = NuStrIStr(params[i], "from=")) != NULL) {
                from = FindAnimIX(ai->apiobj->character_data, str + 5);
            } else if ((str = NuStrIStr(params[i], "to=")) != NULL) {
                to = FindAnimIX(ai->apiobj->character_data, str + 3);
            } else {
                processor->action_timer = AIParamToFloatEx(ai, processor, *params);
            }
        }
        if (to == -1) {
            from = -1;
        }
        ai->anim_override[0] = from;
        ai->anim_override[1] = to;
    }
    return 1;
}

void AIPathBlockConnection(AIPATH *path, char *from, char *to, int block) {
    AIPATHNODE *fromnode;
    AIPATHNODE *tonode;
    AIPATHCNX *cnx;
    unsigned int tix;
    int dir;
    int i;

    if (path != NULL && from != NULL && to != NULL) {
        fromnode = AIPathFindNode(NULL, path, from);
        tonode = AIPathFindNode(NULL, path, to);
        if (fromnode != NULL && tonode != NULL) {
            tix = tonode - path->nodes;
            for (i = 0; i < fromnode->ncnx; i++) {
                if (fromnode->cnxs[i]->ix[0] == tix) {
                    dir = 1;
                    goto found;
                }
                if (fromnode->cnxs[i]->ix[1] == tix) {
                    dir = 0;
                    goto found;
                }
            }
            return;
        found:
            cnx = fromnode->cnxs[i];
            if (cnx != NULL) {
                if (block) {
                    cnx->flags[dir] |= 0x80000000;
                    return;
                }
                cnx->flags[dir] &= 0x7fffffff;
            }
        }
    }
}

static int Action_BlockPath(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    char *from = NULL;
    char *to = NULL;
    int i = 0;
    int block = 1;
    int bothways = 0;
    char *c;

    if (aisys != NULL && aisys->aipathsys != NULL && aisys->aipathsys->npaths != 0 && init && 0 < nparams) {
        do {
            if ((c = NuStrIStr(params[i], "from")) != NULL) {
                from = c + 5;
            } else if ((c = NuStrIStr(params[i], "to")) != NULL) {
                to = c + 3;
            } else if (NuStrICmp(params[i], "bothways") == 0) {
                bothways = 1;
            } else if (NuStrICmp(params[i], "FALSE") == 0) {
                block = 0;
            }
            i++;
        } while (i < nparams);
        if (from != NULL && to != NULL) {
            AIPathBlockConnection(aisys->aipathsys->levelpath, from, to, block);
            if (bothways) {
                AIPathBlockConnection(aisys->aipathsys->levelpath, to, from, block);
            }
        }
    }
    return 1;
}

static int Action_PathConnectionMaxLength(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                          float dt) {
    int i = 0;
    char *from = NULL;
    char *to = NULL;
    int dir = 0;
    float length = 0.0f;
    char *c;
    AIPATHCNX *cnx;

    if (aisys != NULL && init && 0 < nparams) {
        do {
            if ((c = NuStrIStr(params[i], "from")) != NULL) {
                from = c + 5;
            } else if ((c = NuStrIStr(params[i], "to")) != NULL) {
                to = c + 3;
            } else if ((c = NuStrIStr(params[i], "length")) != NULL) {
                length = AIParamToFloatEx(ai, processor, c + 7);
            }
            i++;
        } while (i < nparams);
        if (from != NULL && to != NULL) {
            cnx = AIPAthFindPathCnx(aisys, aisys->aipathsys->levelpath, from, to, &dir);
            if (cnx != NULL) {
                cnx->max_xzdist = length;
                if (length != 0.0f &&
                    aisys->aipathsys->levelpath->nodes[0].r + aisys->aipathsys->levelpath->nodes[0].r + length < cnx->xzdist) {
                    cnx->flags[0] |= 0x8000000;
                    cnx->flags[1] |= 0x8000000;
                    return 1;
                }
                cnx->flags[0] &= ~0x8000000;
                cnx->flags[1] &= ~0x8000000;
            }
        }
    }
    return 1;
}

static int Action_PathConnectionObstacle(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                         float dt) {
    int i = 0;
    int open = 0;
    int dir = 0;
    char *from = NULL;
    char *to = NULL;
    char *c;
    AIPATHCNX *cnx;

    if (aisys != NULL && init && 0 < nparams) {
        do {
            if ((c = NuStrIStr(params[i], "from")) != NULL) {
                from = c + 5;
            } else if ((c = NuStrIStr(params[i], "to")) != NULL) {
                to = c + 3;
            } else if (NuStrICmp(params[i], "open") == 0) {
                open = 1;
            }
            i++;
        } while (i < nparams);
        if (from != NULL && to != NULL && (cnx = AIPAthFindPathCnx(aisys, NULL, from, to, &dir)) != NULL &&
            (cnx->flags[0] & 0x20000000) != 0) {
            cnx->open = (char)open;
        }
    }
    return 1;
}

static int Action_ResetToOrigin(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    APIOBJECT *apiobj = ai->apiobj;

    if ((apiobj->flags & 0x400) != 0 && ai->creatdataix != 0xff) {
        apiobj->pos = aisys->creatures[ai->creatdataix].pos;
    }
    return 1;
}

static int Action_SetInterrupt(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i = 0;
    unsigned char priority = 0;
    unsigned char id = 0;
    char *statename = NULL;
    float time = 0.0f;
    char *c;

    if (init && processor != NULL && 0 < nparams) {
        do {
            if ((c = NuStrIStr(params[i], "priority")) != NULL) {
                priority = (unsigned char)(int)AIParamToFloatEx(ai, processor, c + 9);
            } else if ((c = NuStrIStr(params[i], "id")) != NULL) {
                id = (unsigned char)(int)AIParamToFloatEx(ai, processor, c + 3);
            } else if ((c = NuStrIStr(params[i], "state")) != NULL) {
                statename = c + 6;
            } else if ((c = NuStrIStr(params[i], "time")) != NULL) {
                time = AIParamToFloatEx(ai, processor, c + 5);
            }
            i++;
        } while (i < nparams);
    }
    if (statename != NULL) {
        AIScriptSetInterrupt(processor, priority, id, statename, time);
    }
    return 1;
}

static int Action_ClearInterrupt(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    char *statename = NULL;
    char *c;
    int i;

    if (init && processor != NULL) {
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "state")) != NULL) {
                statename = c + 6;
            }
        }
        if (statename != NULL) {
            AIScriptClearInterrupt(processor, statename);
        }
    }
    return 1;
}

static int Action_SetIgnoreAntinodes(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init,
                                     float dt) {
    APIOBJECT *apiobj = NULL;
    int value = 1;
    int i;
    char *c;

    if (init) {
        if (ai != NULL && ai->apiobj != NULL) {
            apiobj = ai->apiobj;
        }
        for (i = 0; i < nparams; i++) {
            if ((c = NuStrIStr(params[i], "character")) != NULL) {
                if (GetNamedAPIObjectFn != NULL) {
                    apiobj = GetNamedAPIObjectFn(aisys, c + 10);
                }
            } else if (NuStrICmp("FALSE", params[0]) == 0) {
                value = 0;
            }
        }
        if (apiobj != NULL) {
            apiobj->ignore_antinodes = value;
        }
    }
    return 1;
}

static int Action_NoShadows(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    int i;

    if (ai == NULL || !init || ai->apiobj == NULL) {
        return 1;
    }
    i = 0;
    ai->apiobj->flags |= 0x2000;
    if (nparams > 0) {
        do {
            if (NuStrICmp(params[i], "false") == 0) {
                ai->apiobj->flags &= ~0x2000;
            }
            i++;
        } while (i < nparams);
    }
    return 1;
}

static int Action_SetParam(AISYS *aisys, AISCRIPTPROCESS *processor, AIPACKET *ai, char **params, int nparams, int init, float dt) {
    AICREATURE *aicreat;
    char *c;
    int i;
    int ix;

    if (ai == NULL || processor == NULL || processor->aiscript == NULL) {
        return 1;
    }
    if (ai->creatdataix == 0xff) {
        aicreat = NULL;
    } else {
        aicreat = &aisys->creatures[ai->creatdataix];
    }
    for (i = 0; i < nparams - 1; i++) {
        for (ix = 0; ix < 4; ix++) {
            if (NuStrICmp(params[i], processor->aiscript->scriptparams[ix].name) == 0) {
                if (NuStrICmp(params[i + 1], "default") == 0) {
                    if (aicreat != NULL && (((u64)2 << ix) & aicreat->flags) != 0) {
                        processor->scriptparams[ix] = aicreat->scriptparams[ix];
                    } else {
                        processor->scriptparams[ix] = processor->aiscript->scriptparams[ix].default_value;
                    }
                } else if ((c = NuStrIStr(params[i + 1], "inc=")) != NULL) {
                    c += NuStrLen("inc=");
                    processor->scriptparams[ix] = AIParamToFloatEx(ai, (AISCRIPTPROCESS *)ai, c) + processor->scriptparams[ix];
                } else if ((c = NuStrIStr(params[i + 1], "dec=")) != NULL) {
                    c += NuStrLen("dec=");
                    processor->scriptparams[ix] = processor->scriptparams[ix] - AIParamToFloatEx(ai, (AISCRIPTPROCESS *)ai, c);
                } else {
                    processor->scriptparams[ix] = AIParamToFloatEx(ai, (AISCRIPTPROCESS *)ai, params[i + 1]);
                }
                i++;
                break;
            }
        }
    }
    return 1;
}

void AIScriptOpenPakFileParse(AISCRIPT **aiscript, void *pakfile, char *name, char *path, VARIPTR *buff, VARIPTR *endbuff) {
    NUFPAR *fp;
    char scriptname[64];
    char *c;

    fp = AIScriptOpenParser(pakfile, name, path);
    if (fp != NULL) {
        if (*aiscript == NULL) {
            *aiscript = AIScriptAlloc(buff, endbuff, sizeof(AISCRIPT));
            if (*aiscript != NULL) {
                memset(*aiscript, 0, sizeof(AISCRIPT));
                NuStrCpy(scriptname, name);
                c = NuStrIStr(scriptname, ".scp");
                if (c != NULL) {
                    *c = 0;
                }
                (*aiscript)->name = AIScriptCopyString(scriptname, buff, endbuff);
            }
        }
        AIScriptParseCommands(fp, *aiscript, buff, endbuff);
        NuFParDestroy(fp);
    }
}

static void xInclude(NUFPAR *fp) {
    VARIPTR *local_load_buff = load_buff;
    VARIPTR *local_load_endbuff = load_endbuff;
    AISCRIPT *local_load_aiscript = load_aiscript;

    NuFParGetWord(fp);
    NuFParSuspend(fp);
    AIScriptOpenPakFileParse(&load_aiscript, load_pakfile, fp->wbuff, load_path, load_buff, load_endbuff);
    NuFParResume(fp);
    load_buff = local_load_buff;
    load_aiscript = local_load_aiscript;
    load_endbuff = local_load_endbuff;
}

/* Parse the script called name; the states' goto targets are resolved afterwards. */
static AISCRIPT *AIScriptLoadPakFile(void *pakfile, char *name, char *path, VARIPTR *buff, VARIPTR *endbuff) {
    AISCRIPT *aiscript = NULL;
    AISTATE *aistate;
    AISTATE *aistate2;
    AICONDITION *aicondition;

    load_path = path;
    load_pakfile = pakfile;
    AIScriptOpenPakFileParse(&aiscript, pakfile, name, path, buff, endbuff);
    load_path = NULL;
    load_pakfile = NULL;
    if (aiscript != NULL) {
        for (aistate = (AISTATE *)NuListGetHead(&aiscript->states); aistate != NULL;
             aistate = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk)) {
            for (aicondition = (AICONDITION *)NuListGetHead(&aistate->conditions); aicondition != NULL;
                 aicondition = (AICONDITION *)NuListGetNext(&aistate->conditions, &aicondition->lnk)) {
                aicondition->nextstate = AIStateFind(aicondition->nextstatename, aiscript);
            }
            for (aistate2 = (AISTATE *)NuListGetNext(&aiscript->states, &aistate->lnk); aistate2 != NULL;
                 aistate2 = (AISTATE *)NuListGetNext(&aiscript->states, &aistate2->lnk)) {
                NuStrICmp(aistate->name, aistate2->name);
            }
        }
    }
    return aiscript;
}

void AIScriptLoadAllPakFile(void *pakfile, char *path, VARIPTR *buff, VARIPTR *endbuff, AISYS *aisys) {
    NULISTHDR *scriptlist;
    char tbuf[128];
    char scriptnames[128][24];
    int nscripts = 0;
    NUFILE fh = 0;
    NUFPAR *fp;
    int hndl;
    int i;
    AISCRIPT *aiscript;
    int finished;

    if (aisys != NULL) {
        scriptlist = &aisys->aiscripts;
    } else {
        scriptlist = &global_aiscripts;
    }
    if (pakfile != NULL && (hndl = NuFilePakGetItem(pakfile, "script.txt")) != 0) {
        void *addr;
        int size;

        NuFilePakGetItemInfo(pakfile, hndl, &addr, &size);
        fh = NuMemFileOpen(addr, size, 0);
    }
    if (fh == 0) {
        sprintf(tbuf, "%s\\script.txt", path);
        fh = NuFileOpen(tbuf, 0);
    }
    if (fh != 0) {
        fp = NuFParOpen(fh);
        if (fp != NULL) {
            if (NuFParGetLine(fp)) {
                do {
                    NuFParGetWord(fp);
                    NuStrLen(fp->wbuff);
                    NuStrCpy(scriptnames[nscripts], fp->wbuff);
                    NuStrCat(scriptnames[nscripts], ".scp");
                    nscripts++;
                } while (NuFParGetLine(fp));
            }
            NuFParClose(fp);
        }
        NuFileClose(fh);
    }
    for (i = 0; i < nscripts; i++) {
        aiscript = AIScriptLoadPakFile(pakfile, scriptnames[i], path, buff, endbuff);
        if (aiscript != NULL) {
            NuListAppend(scriptlist, &aiscript->lnk);
            if (aisys != NULL) {
                aiscript->levelscript |= 1;
            }
        }
    }
    if (aisys != NULL) {
        do {
            finished = 1;
            for (aiscript = (AISCRIPT *)NuListGetHead(&aisys->aiscripts); aiscript != NULL;
                 aiscript = (AISCRIPT *)NuListGetNext(&aisys->aiscripts, &aiscript->lnk)) {
                if (!AIScriptBuildDerivedScript(aiscript, buff, endbuff, aisys)) {
                    finished = 0;
                }
            }
        } while (!finished);
    }
}

void AIScriptLoadAll(char *path, VARIPTR *endbuff, VARIPTR *buff, AISYS *aisys) {
    VARIPTR ptr;
    void *pakfile = NULL;
    char tbuf[128];
    int size;

    ptr = *buff;
    if (ai_usepackfile) {
        sprintf(tbuf, "%s\\ai.pak", path);
        size = NuFileSize(tbuf);
        if (size > 0) {
            ptr.intaddr = buff->intaddr - ((size + 0x10) & ~0xf);
            pakfile = NuFilePakLoad(tbuf, &ptr, *buff, 0x10);
        }
    }
    AIScriptLoadAllPakFile(pakfile, path, endbuff, &ptr, aisys);
}

int AIScriptSetBaseScriptStateByName(AISCRIPTPROCESS *processor, char *name) {
    AISTATE *aistate;

    if (name != NULL && processor != NULL && processor->aiscript != NULL) {
        aistate = AIStateFind(name, processor->base_aiscript);
        if (aistate != NULL) {
            if (processor->aiscript == processor->base_aiscript) {
                AIScriptSetState(processor, aistate);
                return 1;
            }
            AIScriptProcessorInit(NULL, NULL, processor, NULL, NULL, NULL, 0, processor->base_aiscript, aistate);
            processor->nactive_refscripts = 0;
            return 1;
        }
    }
    return 0;
}

/* Once the conditions of a state are done: work out the "complex" parameters (expressions
 * on the packet) of those after aicondition, for this level of the processor's stack. */
static void AIScriptEvalComplexParams(AICONDITION *aicondition, NULISTHDR *conditions_hdr, AIPACKET *ai, AISCRIPTPROCESS *processor,
                                      int stacklevel) {
    AICONDITION *c;

    if (processor->paramstack[stacklevel].forcecomplexeval) {
        if (processor->paramstack[stacklevel].firsttimestate) {
            for (c = (AICONDITION *)NuListGetNext(conditions_hdr, &aicondition->lnk); c != NULL;
                 c = (AICONDITION *)NuListGetNext(conditions_hdr, &c->lnk)) {
                if (c->complexparam) {
                    processor->paramstack[stacklevel].complexparams[c->paramix] = AIParamToFloatEx(ai, processor, c->paramarg);
                }
            }
        }
        processor->paramstack[stacklevel].forcecomplexeval = 0;
    }
}

static AICONDITION *AIScriptProcessStateConditions(AISYS *aisys, NULISTHDR *conditions_hdr, APIOBJECT *apiobj, AIPACKET *ai,
                                                   AISCRIPTPROCESS *processor, float dt, int stacklevel) {
    AICONDITION *aicondition;
    float result = 0.0f;
    float param;
    int passed;

    if (processor != NULL && conditions_hdr != NULL) {
        aicondition = (AICONDITION *)NuListGetHead(conditions_hdr);
        while (aicondition != NULL) {
            passed = 0;
            if (aicondition->conditiondef != NULL) {
                if (aicondition->conditiondef->fn != NULL) {
                    result = aicondition->conditiondef->fn(aisys, processor, ai, aicondition->arg, aicondition->varg);
                }
                if (aicondition->complexparam) {
                    if (processor->paramstack[stacklevel].firsttimestate) {
                        processor->paramstack[stacklevel].complexparams[aicondition->paramix] =
                            AIParamToFloatEx(ai, processor, aicondition->paramarg);
                    }
                    param = processor->paramstack[stacklevel].complexparams[aicondition->paramix];
                } else if (aicondition->useparamix) {
                    param = processor->scriptparams[aicondition->paramix];
                } else {
                    param = aicondition->param;
                }
                switch (aicondition->type) {
                    case 0:
                        if (result == param) {
                            passed = 1;
                        }
                        break;
                    case 1:
                        if (result < param) {
                            passed = 1;
                        }
                        break;
                    case 2:
                        if (result > param) {
                            passed = 1;
                        }
                        break;
                    case 3:
                        if (result <= param) {
                            passed = 1;
                        }
                        break;
                    case 4:
                        if (result >= param) {
                            passed = 1;
                        }
                        break;
                    case 5:
                        if (result != param) {
                            passed = 1;
                        }
                        break;
                }
            }
            if (passed) {
                if (!aicondition->_and) {
                    AIScriptEvalComplexParams(aicondition, conditions_hdr, ai, processor, stacklevel);
                    processor->paramstack[stacklevel].firsttimestate = 0;
                    return aicondition;
                }
            } else {
                while (aicondition != NULL && aicondition->_and) {
                    aicondition = (AICONDITION *)NuListGetNext(conditions_hdr, &aicondition->lnk);
                    if (aicondition != NULL && processor->paramstack[stacklevel].firsttimestate && aicondition->complexparam) {
                        processor->paramstack[stacklevel].complexparams[aicondition->paramix] =
                            AIParamToFloatEx(ai, processor, aicondition->paramarg);
                        aicondition->param = processor->paramstack[stacklevel].complexparams[aicondition->paramix];
                    }
                }
            }
            if (aicondition != NULL) {
                aicondition = (AICONDITION *)NuListGetNext(conditions_hdr, &aicondition->lnk);
            }
        }
    }
    AIScriptEvalComplexParams(aicondition, conditions_hdr, ai, processor, stacklevel);
    processor->paramstack[stacklevel].firsttimestate = 0;
    return NULL;
}

static int AIScriptCheckReferenceScripts(AISYS *aisys, APIOBJECT *apiobj, AIPACKET *ai, AISCRIPTPROCESS *processor, float dt) {
    AIREFSCRIPT *refscript;
    AICONDITION *aicondition;
    NULISTHDR *hdr;

    if (aisys != NULL && processor != NULL && processor->aiscript != NULL && processor->nactive_refscripts < 4) {
        for (refscript = (AIREFSCRIPT *)NuListGetHead(&processor->aiscript->refscripts); refscript != NULL;
             refscript = (AIREFSCRIPT *)NuListGetNext(&processor->aiscript->refscripts, &refscript->lnk)) {
            processor->paramstack[1].firsttimestate = 1;
            processor->paramstack[1].forcecomplexeval = 1;
            if ((NuListGetHead(&refscript->conditions) == NULL ||
                 AIScriptProcessStateConditions(aisys, &refscript->conditions, apiobj, ai, processor, dt, 1) != NULL) &&
                refscript->script != NULL) {
                processor->paramstack[0].firsttimestate = 1;
                processor->paramstack[0].forcecomplexeval = 1;
                aicondition = AIScriptProcessStateConditions(aisys, &refscript->script->base->conditions, apiobj, ai, processor, dt, 0);
                if (aicondition != NULL && aicondition->nextstate != refscript->script->base) {
                    processor->active_refscripts[processor->nactive_refscripts] = refscript;
                    processor->nactive_refscripts++;
                    AIScriptProcessorInit(aisys, ai, processor, NULL, NULL, NULL, 0, refscript->script, aicondition->nextstate);
                    return 1;
                }
            }
        }
        if (processor->aistate != NULL) {
            hdr = &processor->aistate->refscripts;
            for (refscript = (AIREFSCRIPT *)NuListGetHead(hdr); refscript != NULL;
                 refscript = (AIREFSCRIPT *)NuListGetNext(hdr, &refscript->lnk)) {
                processor->paramstack[1].firsttimestate = 1;
                processor->paramstack[1].forcecomplexeval = 1;
                if ((NuListGetHead(&refscript->conditions) == NULL ||
                     AIScriptProcessStateConditions(aisys, &refscript->conditions, apiobj, ai, processor, dt, 1) != NULL) &&
                    refscript->script != NULL) {
                    processor->paramstack[0].firsttimestate = 1;
                    processor->paramstack[0].forcecomplexeval = 1;
                    aicondition = AIScriptProcessStateConditions(aisys, &refscript->script->base->conditions, apiobj, ai, processor, dt, 0);
                    if (aicondition != NULL && aicondition->nextstate != refscript->script->base) {
                        processor->active_refscripts[processor->nactive_refscripts] = refscript;
                        processor->nactive_refscripts++;
                        AIScriptProcessorInit(aisys, ai, processor, NULL, NULL, NULL, 0, refscript->script, aicondition->nextstate);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

void AIScriptProcess(AISYS *aisys, APIOBJECT *apiobj, AIPACKET *ai, AISCRIPTPROCESS *processor, float dt) {
    NUVEC *action_pos;
    int i;
    AIREFSCRIPT *refscript;
    AICONDITION *aicondition;
    AICREATURE *aicreat;
    AIACTION *aiaction;
    NULISTLNK *newlink;
    int firsttimeaction;
    float fOldTime;

    if (processor == NULL) {
        return;
    }
    processor->script_timer += dt;
    for (i = 0; i < processor->nactive_refscripts; i++) {
        refscript = processor->active_refscripts[i];
        if (NuListGetHead(&refscript->conditions) != NULL &&
            AIScriptProcessStateConditions(aisys, &refscript->conditions, apiobj, ai, processor, dt, 1) == NULL) {
            processor->nactive_refscripts = i;
            if (i != 0) {
                AIScriptProcessorInit(aisys, ai, processor, NULL, NULL, NULL, 0, processor->active_refscripts[i - 1]->script,
                                      refscript->returnstate);
            } else {
                if (ai->creatdataix == 0xff) {
                    aicreat = NULL;
                } else {
                    aicreat = &aisys->creatures[ai->creatdataix];
                }
                AIScriptProcessorInit(aisys, ai, processor, aicreat, NULL, NULL, 0, processor->base_aiscript, refscript->returnstate);
            }
            break;
        }
    }
    if (processor->nactive_refscripts != 0 && processor->new_aistate == NULL && processor->aiscript->base == processor->aistate) {
        refscript = processor->active_refscripts[processor->nactive_refscripts - 1];
        processor->nactive_refscripts--;
        if (processor->nactive_refscripts != 0) {
            AIScriptProcessorInit(aisys, ai, processor, NULL, NULL, NULL, 0,
                                  processor->active_refscripts[processor->nactive_refscripts - 1]->script, refscript->returnstate);
        } else {
            if (ai->creatdataix == 0xff) {
                aicreat = NULL;
            } else {
                aicreat = &aisys->creatures[ai->creatdataix];
            }
            AIScriptProcessorInit(aisys, ai, processor, aicreat, NULL, NULL, 0, processor->base_aiscript, refscript->returnstate);
        }
    }
    if (processor->new_aistate != NULL) {
        AIScriptSetState(processor, processor->new_aistate);
        processor->new_aistate = NULL;
    } else if (processor->aistate == NULL) {
        AIScriptSetState(processor, (AISTATE *)NuListGetHead(&processor->aiscript->states));
    }
    if (processor->aistate != NULL) {
        while (processor->aiactionlnk != NULL) {
            aiaction = (AIACTION *)processor->aiactionlnk;
            if (aiaction->actiondef == NULL || aiaction->actiondef->fn == NULL) {
                processor->firsttimeaction = 0;
            } else {
                if (processor->firsttimeaction) {
                    processor->action_data1 = 0;
                    processor->action_data2 = 0;
                    processor->action_data3 = NULL;
                    processor->action_data4 = 0.0f;
                    processor->action_data5 = 0.0f;
                    processor->action_timer = 0.0f;
                    action_pos = &processor->action_pos;
                    action_pos->z = 0.0f;
                    action_pos->y = 0.0f;
                    action_pos->x = 0.0f;
                    memset(&processor->action_pathinfo, 0, sizeof(AIPATHINFO));
                    if (ai != NULL) {
                        ai->speed = 0;
                        ai->goalnode = NULL;
                        ai->goalrange = 0.0f;
                        ai->facepos = NULL;
                        if (ScriptProcessFirstTimeActionFn != NULL) {
                            ScriptProcessFirstTimeActionFn(aisys, ai, processor);
                        }
                    }
                    firsttimeaction = 1;
                    processor->firsttimeaction = 0;
                } else {
                    firsttimeaction = 0;
                }
                if (!aiaction->actiondef->fn(aisys, processor, ai, aiaction->params, aiaction->nparams, firsttimeaction, dt)) {
                    break;
                }
            }
            if (!processor->firsttimeaction) {
                if (processor->aiactionlnk != NULL) {
                    newlink = NuListGetNext(&processor->aistate->actions, processor->aiactionlnk);
                } else {
                    newlink = NuListGetHead(&processor->aistate->actions);
                }
                if (newlink != NULL) {
                    processor->aiactionlnk = newlink;
                    processor->firsttimeaction |= 1;
                } else {
                    processor->aiactionlnk = NULL;
                }
            }
        }
    }
    if (!AIScriptCheckReferenceScripts(aisys, apiobj, ai, processor, dt)) {
        fOldTime = processor->interrupt_timer;
        if (processor->interrupt_timer > 0.0f) {
            processor->interrupt_timer -= dt;
        }
        if (fOldTime > 0.0f && processor->interrupt_timer <= 0.0f && processor->interrupt_state != NULL) {
            AIScriptSetState(processor, processor->interrupt_state);
            processor->interrupt_priority = 0;
            processor->interrupt_state = NULL;
            return;
        }
        if (processor->aistate != NULL) {
            aicondition = AIScriptProcessStateConditions(aisys, &processor->aistate->conditions, apiobj, ai, processor, dt, 0);
            if (aicondition != NULL) {
                AIScriptSetState(processor, aicondition->nextstate);
            }
        }
    }
}
