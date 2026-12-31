// from saga-pc src/legogame/gameai.cpp
#include "legoapi/gameobject.h"
#include "legoapi/world.h"
#include "legoapi/characters.h"
#include "legoapi/cutscenes.h"
#include "legoapi/edsplines.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmo.h"
#include "legoapi/gizturret.h"
#include "legoapi/levels.h"
#include "legoapi/lighting.h"
#include "legoapi/timing.h"
#include "legoapi/tubes.h"
#include "legoapi/utilities.h"
#include "legogame/aitrigger.h"
#include "legogame/creature.h"
#include "legogame/game.h"
#include "legogame/gameai.h"
#include "legogame/motion.h"
#include "legogame/move.h"
#include "legogame/players.h"

#include <stdio.h>
#include <string.h>

extern "C" {
#include "gameapi/edtools/edfile.h"
#include "gameapi/gamelib/NewTerrain.h"
#include "nu2api/gamelib/gcutscn.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nucore/numem.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
}

float alert_time = 10.0f;
float g_unk006457b4 = 0.5f;
int GameAiLosDivisor = 2;
float DEFENDTIME = 4.0f;
extern "C" {
    float DropBackInDelay = 2.0f;
}
float g_unk006457c4 = 1.0f;
float jump_stuck_time = 0.1f;
float draw_attention_distance = 2.0f;
float GameAiPartyFollowSpacing = 0.2f;
float g_unk006457d4 = 0.1f;
float g_unk006457d8 = 0.8f;
float g_unk006457dc = 1.2f;
float g_unk006457e0 = 0.05f;
int WALKSTEALTH;
float timetogetlos;
int test_new_interaction;
int debug_ignore_players;
float party_follow_offsets[8];
int active_goody_count;
int active_baddy_count;
int active_neutral_count;

GAMEOBJECT *alert_obj;
float alert_timer;
NUVEC alert_pos;

static int CanSeeOrHearOpponent(APIOBJECT *observer, APIOBJECT *target, float distance, u64 knows_about, float dx, float dz) {
    if (party_under_cover != 0 &&
        ((((GAMEOBJECT *)observer->objptr)->flags_1f8 & 0x400) == 0 || (((GAMEOBJECT *)target->objptr)->flags_1f8 & 0x400) == 0)) {
        return 0;
    }
    if ((((u64)1 << target->objid) & knows_about) != 0) {
        return 1;
    }
    if ((WORLD->level_idx != 0xb0 || target->player_id == -1) &&
        (WORLD->object_sys->line_of_sight[observer->objid] & ((u64)1 << target->objid)) != 0) {
        if (observer->can_see_behind) {
            return 1;
        }
        if (((GAMEOBJECT *)observer->objptr)->facing_direction.x * dx + ((GAMEOBJECT *)observer->objptr)->facing_direction.z * dz >= 0.0f) {
            return 1;
        }
        if (distance < observer->heardistance && (((GAMEOBJECT *)target->objptr)->portal_flags & 0x100) != 0) {
            return 1;
        }
    }
    return 0;
}

void AlertSurroundingCreatures(GAMEOBJECT *object, NUVEC *position) {
    alert_obj = object;
    alert_pos = *position;
    alert_timer = alert_time;
}

void GameCreatureOpponentSelection(AISYS *system, int count, APIOBJECT **objects, int goody_count, APIOBJECT **goodies, int baddy_count,
                                   APIOBJECT **baddies, u64 awareness, float unused) {
    int budget = 32;
    int complete = 0;
    NUVEC difference = {0.0f, 0.0f, 0.0f};
    float distance = 0.0f;
    float metric;
    float best_distance;
    int have_distance;
    int i;
    int j;
    APIOBJECT *best_baddy;
    APIOBJECT *object;
    APIOBJECT *goody;
    APIOBJECT *baddy;
    GAMEOBJECT *baddy_object;
    i16 baddy_id;
    if (system == NULL || goody_count == 0) {
        return;
    }
    if (baddy_count == 0) {
        complete = 1;
    }
    if (alert_obj != NULL && (alert_obj->flags_1f8 & 5) == 0) {
        for (j = 0; j < baddy_count; ++j) {
            baddy = baddies[j];
            if ((baddy->ai->knows_about & ((u64)1 << alert_obj->object_id)) != 0) {
                ((GAMEOBJECT *)baddy->objptr)->alert_target = alert_obj;
                ((GAMEOBJECT *)baddy->objptr)->alert_timer = 5.0f;
            } else if (RoomVisible[((GAMEOBJECT *)baddy->objptr)->portal_room] != 0) {
                difference.x = alert_pos.x - ((GAMEOBJECT *)baddy)->collision_position.x;
                if (difference.x < baddy->heardistance) {
                    difference.z = alert_pos.z - ((GAMEOBJECT *)baddy)->collision_position.z;
                    if (difference.z < baddy->heardistance) {
                        difference.y = alert_pos.y - ((GAMEOBJECT *)baddy)->collision_position.y;
                        if (difference.y < baddy->maxviewheight && difference.y > baddy->minviewheight) {
                            distance = difference.x * difference.x + difference.z * difference.z;
                            if (!(distance < baddy->heardistance * baddy->heardistance)) {
                                continue;
                            }
                            if ((((u64)1 << alert_obj->object_id) & WORLD->object_sys->line_of_sight[baddy->objid]) != 0 ||
                                (alert_obj->collision_position.x - ((GAMEOBJECT *)baddy)->collision_position.x) *
                                            (alert_obj->collision_position.x - ((GAMEOBJECT *)baddy)->collision_position.x) +
                                        (alert_obj->collision_position.z - ((GAMEOBJECT *)baddy)->collision_position.z) *
                                            (alert_obj->collision_position.z - ((GAMEOBJECT *)baddy)->collision_position.z) >
                                    baddy->viewdistance * baddy->viewdistance) {
                                ((GAMEOBJECT *)baddy->objptr)->alert_target = alert_obj;
                                baddy->ai->knows_about |= (u64)1 << alert_obj->object_id;
                                ((GAMEOBJECT *)baddy->objptr)->alert_timer = 5.0f;
                            }
                        }
                    }
                }
            }
        }
        alert_timer -= FRAMETIME;
        if (alert_timer <= 0.0f) {
            alert_obj = NULL;
        }
    }
    if (system->goody_ix >= goody_count) {
        system->goody_ix = 0;
    }
    while (budget > 0 && !complete) {
        while (system->goody_ix < goody_count && budget > 0) {
            goody = goodies[system->goody_ix];
            best_baddy = NULL;
            best_distance = 1.0e9f;
            i = 0;
            if (baddy_count > 0) {
                budget -= baddy_count;
                do {
                    baddy = baddies[i];
                    have_distance = 0;
                    if (baddy == goody || baddy->ai->working_opponent == goody) {
                        continue;
                    }
                    if (((GAMEOBJECT *)baddy->objptr)->portal_flags & 0x40000000) {
                        goody->ai->knows_about &= ~((u64)1 << baddy->objid);
                    } else if (goody->ai->knows_about & ((u64)1 << baddy->objid)) {
                        distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                        have_distance = 1;
                        if (distance >= goody->viewdistance + baddy->visibility_extension) {
                            goody->ai->knows_about &= ~((u64)1 << baddy->objid);
                        }
                    } else if (WORLD->object_sys->line_of_sight[goody->objid] & ((u64)1 << baddy->objid)) {
                        distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                        have_distance = 1;
                        if (CanSeeOrHearOpponent(goody, baddy, distance, awareness, difference.x, difference.z)) {
                            goody->ai->knows_about |= (u64)1 << baddy->objid;
                        }
                    }
                    if (((GAMEOBJECT *)goody->objptr)->portal_flags & 0x40000000) {
                        baddy->ai->knows_about &= ~((u64)1 << goody->objid);
                    } else if ((APIOBJECT *)((GAMEOBJECT *)baddy->objptr)->alert_target == goody) {
                        if (!have_distance) {
                            distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                        }
                        baddy->ai->knows_about |= (u64)1 << goody->objid;
                        if (goody->visibility_extension + baddy->viewdistance > distance) {
                            ((GAMEOBJECT *)baddy->objptr)->alert_timer -= FRAMETIME;
                            if (((GAMEOBJECT *)baddy->objptr)->alert_timer < 0.0f) {
                                ((GAMEOBJECT *)baddy->objptr)->alert_target = NULL;
                                ((GAMEOBJECT *)baddy->objptr)->alert_timer = 0.0f;
                            }
                        }
                    } else if (baddy->ai->knows_about & ((u64)1 << goody->objid)) {
                        if (!have_distance) {
                            distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                        }
                        have_distance = 1;
                        if (distance >= baddy->viewdistance + goody->visibility_extension) {
                            baddy->ai->knows_about &= ~((u64)1 << goody->objid);
                        }
                    } else if (WORLD->object_sys->line_of_sight[baddy->objid] & ((u64)1 << goody->objid)) {
                        if (!have_distance) {
                            distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                        }
                        have_distance = 1;
                        if (CanSeeOrHearOpponent(baddy, goody, distance, awareness, -difference.x, -difference.z)) {
                            baddy->ai->knows_about |= (u64)1 << goody->objid;
                        }
                    }
                    if (!(goody->ai->knows_about & ((u64)1 << baddy->objid)) && !(baddy->ai->knows_about & ((u64)1 << goody->objid))) {
                        continue;
                    }
                    if (!have_distance) {
                        distance = NuVecDist(&baddy->pos, &goody->pos, &difference);
                    }
                    baddy_object = ((GAMEOBJECT *)baddy->objptr);
                    baddy_id = baddy_object->id;
                    if (baddy_id == 0x11 || baddy_id == 0x9a) {
                        if (!ZapTarget(((GAMEOBJECT *)goody->objptr))) {
                            ((GAMEOBJECT *)baddy->objptr)->excluded_opponents |= (u64)1 << goody->objid;
                        }
                    } else if ((goody->character_data->model_flags & 0x80000) ||
                               ((baddy_object->portal_flags & 0x100000) != 0 && ((GAMEOBJECT *)goody->objptr) != player &&
                                ((GAMEOBJECT *)goody->objptr) != player2)) {
                        baddy_object->excluded_opponents |= (u64)1 << goody->objid;
                    }
                    if (!(((GAMEOBJECT *)baddy->objptr)->excluded_opponents & ((u64)1 << goody->objid))) {
                        if (distance < baddy->ai->working_nearest_opponent_range) {
                            baddy->ai->working_nearest_opponent = goody;
                            baddy->ai->working_nearest_opponent_range = distance;
                        }
                        if (baddy->ai->opponent == goody) {
                            metric = distance - g_unk006457b4;
                        } else {
                            metric = distance;
                        }
                        if (baddy->ai->knows_about & ((u64)1 << goody->objid)) {
                            if (baddy->ai->working_opponent != NULL) {
                                if ((goody->player_control) && (((GAMEOBJECT *)baddy->objptr)->portal_flags & 0x8000000)) {
                                    if (!baddy->ai->working_opponent->player_control || metric < baddy->ai->working_opponent_rng) {
                                        best_distance = distance;
                                        best_baddy = baddy;
                                    }
                                }
                            } else if (!baddy->ai->requires_los ||
                                       (WORLD->object_sys->line_of_sight[baddy->objid] & ((u64)1 << goody->objid)) ||
                                       (APIOBJECT *)((GAMEOBJECT *)baddy->objptr)->alert_target == goody) {
                                if (metric < best_distance) {
                                    best_distance = distance;
                                    best_baddy = baddy;
                                }
                            }
                        }
                    }
                    if (((GAMEOBJECT *)baddy->objptr)->id == 0x11 || ((GAMEOBJECT *)baddy->objptr)->id == 0x9a) {
                        ((GAMEOBJECT *)goody->objptr)->excluded_opponents |= (u64)1 << baddy->objid;
                    } else if (baddy->character_data->model_flags & 0x80000) {
                        ((GAMEOBJECT *)goody->objptr)->excluded_opponents |= (u64)1 << baddy->objid;
                    }
                    if (!(((GAMEOBJECT *)goody->objptr)->excluded_opponents & ((u64)1 << baddy->objid))) {
                        if (distance < goody->ai->working_nearest_opponent_range) {
                            goody->ai->working_nearest_opponent = baddy;
                            goody->ai->working_nearest_opponent_range = distance;
                        }
                        if (goody->ai->opponent == baddy) {
                            metric = distance - g_unk006457b4;
                        } else {
                            metric = distance;
                        }
                        if ((goody->ai->knows_about & ((u64)1 << baddy->objid)) &&
                            (!goody->ai->requires_los || (WORLD->object_sys->line_of_sight[goody->objid] & ((u64)1 << baddy->objid)))) {
                            if (metric < goody->ai->working_opponent_rng) {
                                goody->ai->working_opponent = baddy;
                                goody->ai->working_opponent_rng = distance;
                            }
                        }
                    }
                } while (++i < baddy_count);
                if (best_baddy != NULL && best_baddy->ai->working_opponent != goody) {
                    best_baddy->ai->working_opponent = goody;
                    best_baddy->ai->working_opponent_rng = best_distance;
                    system->set_some_baddy_working_opponents = 1;
                    if (!(((GAMEOBJECT *)goody->objptr)->excluded_opponents & ((u64)1 << best_baddy->objid)) &&
                        (goody->ai->knows_about & ((u64)1 << best_baddy->objid))) {
                        if (!goody->ai->working_opponent_is_threat || best_distance < goody->ai->working_opponent_rng) {
                            goody->ai->working_opponent = best_baddy;
                            goody->ai->working_opponent_rng = best_distance;
                            goody->ai->working_opponent_is_threat = 1;
                        }
                    }
                }
            }
            ++system->goody_ix;
            if (system->goody_ix >= goody_count) {
                system->goody_ix = 0;
                if (system->set_some_baddy_working_opponents) {
                    system->set_some_baddy_working_opponents = 0;
                    complete = 0;
                } else {
                    complete = 1;
                }
            }
        }
    }
    if (!complete) {
        return;
    }
    system->goody_ix = 0;
    nbaddies_can_see_players = 0;
    for (j = 0; j < goody_count; ++j) {
        goody = goodies[j];
        for (i = 0; i < baddy_count; ++i) {
            baddy = baddies[i];
            if ((goody->ai->knows_about & ((u64)1 << baddy->objid)) &&
                (WORLD->object_sys->line_of_sight[goody->objid] & ((u64)1 << baddy->objid))) {
                ((GAMEOBJECT *)goody->objptr)->seen_opponents |= (u64)1 << baddy->objid;
            } else if ((((GAMEOBJECT *)goody->objptr)->seen_opponents & ((u64)1 << baddy->objid)) &&
                       !(goody->ai->knows_about & ((u64)1 << baddy->objid))) {
                ((GAMEOBJECT *)goody->objptr)->seen_opponents &= ~((u64)1 << baddy->objid);
            }
            if ((baddy->ai->knows_about & ((u64)1 << goody->objid)) &&
                (WORLD->object_sys->line_of_sight[baddy->objid] & ((u64)1 << goody->objid))) {
                ((GAMEOBJECT *)baddy->objptr)->seen_opponents |= (u64)1 << goody->objid;
            } else if ((((GAMEOBJECT *)baddy->objptr)->seen_opponents & ((u64)1 << goody->objid)) &&
                       !(baddy->ai->knows_about & ((u64)1 << goody->objid))) {
                ((GAMEOBJECT *)baddy->objptr)->seen_opponents &= ~((u64)1 << goody->objid);
            }
        }
    }
    for (i = 0; i < count; ++i) {
        object = objects[i];
        object->ai->opponent = object->ai->working_opponent;
        object->ai->opponent_rng = object->ai->working_opponent_rng;
        object->ai->opponent_is_threat = object->ai->working_opponent_is_threat;
        object->ai->nearest_opponent = object->ai->working_nearest_opponent;
        object->ai->nearest_opponent_range = object->ai->working_nearest_opponent_range;
        object->ai->working_nearest_opponent = NULL;
        object->ai->working_nearest_opponent_range = 1.0e9f;
        object->ai->working_opponent = NULL;
        object->ai->working_opponent_rng = 1.0e9f;
        object->ai->working_opponent_is_threat = 0;
        if (awareness & ((u64)1 << object->objid)) {
            object->ai->been_spotted = 1;
        } else {
            object->ai->been_spotted = 0;
        }
        ((GAMEOBJECT *)object->objptr)->portal_flags &= ~0x100;
        ((GAMEOBJECT *)object->objptr)->excluded_opponents = 0;
        if ((player != NULL && (((GAMEOBJECT *)object->objptr)->seen_opponents & ((u64)1 << player->object_id))) ||
            (player2 != NULL && (((GAMEOBJECT *)object->objptr)->seen_opponents & ((u64)1 << player2->object_id)))) {
            ++nbaddies_can_see_players;
        }
        if (((GAMEOBJECT *)object->objptr)->opponent != NULL) {
            object->ai->opponent = (APIOBJECT *)((GAMEOBJECT *)object->objptr)->opponent;
            object->ai->opponent_rng = NuVecDist(&object->ai->opponent->pos, &object->pos, &difference);
            if (object->ai->opponent->ai->opponent == object) {
                object->ai->opponent_is_threat = 1;
            } else {
                object->ai->opponent_is_threat = 0;
            }
        }
    }
}

void MakeBaddiesForgetAboutParty(int check_hostility) {
    GAMEOBJECT *baddies[64];
    GAMEOBJECT *party[64];
    int baddie_count = 0;
    int party_count = 0;
    GAMEOBJECT **baddie_cursor = baddies;
    GAMEOBJECT **party_cursor = party;
    GAMEOBJECT *object = Obj;
    int count = HIGHGAMEOBJECT;
    int all_under_cover;
    int i;
    int j;
    for (i = 0; i < count; ++i, ++object) {
        if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0 || object->dead != 0) {
            continue;
        }
        if ((object->flags_1f8 & 1) != 0) {
            ++party_count;
            *party_cursor++ = object;
        } else if ((object->flags_1f8 & APIOBJECT_SIDE_NEUTRAL) == 0) {
            ++baddie_count;
            *baddie_cursor++ = object;
        }
    }
    if (check_hostility != 0) {
        for (i = 0; i < baddie_count; ++i) {
            for (j = 0; j < party_count; ++j) {
                if ((party[j]->ai->knows_about & ((u64)1 << baddies[i]->object_id)) != 0 &&
                    (WORLD->object_sys->line_of_sight[party[j]->object_id] & ((u64)1 << baddies[i]->object_id)) != 0) {
                    return;
                }
            }
        }
    }
    for (i = 0; i < baddie_count; ++i) {
        for (j = 0; j < party_count; ++j) {
            party[j]->ai->knows_about &= ~((u64)1 << baddies[i]->object_id);
            baddies[i]->ai->knows_about &= ~((u64)1 << party[j]->object_id);
        }
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        if ((object->flags_1fc_word & 1) == 0 || (object->flags_1fc_word & 0x1000) == 0 || object->dead != 0) {
            continue;
        }

        object->ai_packet.opponent = NULL;
        object->ai_packet.opponent_rng = 1000000000.0f;
        object->ai_packet.nearest_opponent = NULL;
        object->ai_packet.nearest_opponent_range = 1000000000.0f;
        object->ai_packet.working_nearest_opponent = NULL;
        object->ai_packet.working_nearest_opponent_range = 1000000000.0f;
        object->ai_packet.working_opponent = NULL;
        object->ai_packet.working_opponent_rng = 1000000000.0f;
        object->ai_packet.opponent_is_threat = 0;
        object->ai_packet.working_opponent_is_threat = 0;
        object->ai_packet.been_spotted = 0;
        object->ai_packet.knows_about = 0;
        object->seen_opponents = 0;
        object->alert_target = NULL;
    }
    party_under_cover = 0;
    alert_obj = NULL;
    alert_timer = 0.0f;
    all_under_cover = 1;
    if (WORLD->level_idx != 0xa4) {
        for (i = 0; i < 8; ++i) {
            if (Player[i] != NULL && (Player[i]->flags_1fc_word & 1) != 0 && (Player[i]->flags_1fc_word & 0x1000) != 0 &&
                Player[i]->dead == 0 && !Player[i]->not_with_party) {
                if (Player[i]->helmet == HELMET_STORMTROOPER || (Player[i]->character_data->model_flags & 0x204) != 0) {
                    party_under_cover = 1;
                }
                if ((Player[i]->character_data->model_flags & 0x80000) == 0) {
                    all_under_cover = 0;
                }
            }
        }
        if (all_under_cover != 0) {
            party_under_cover = 1;
        }
    }
}

int CanFightLikeAJedi(GAMEOBJECT *object) {
    if (IsCategory(object, 0) != 0) {
        return 1;
    } else if (object->id == 0x37) {
        return 1;
    } else if (object->id == 0x3b) {
        return 1;
    } else {
        return object->id == 0xbd;
    }
}

static void TestWalkAround(APIOBJECT *object, APIOBJECT *centre, NUVEC *difference, float radius) {
    float magnitude_squared;
    float radius_squared;

    float fraction;
    int angle;
    int turn;
    int limit;
    magnitude_squared = difference->x * difference->x + difference->z * difference->z;

    radius_squared = radius * radius;
    if (magnitude_squared < radius_squared) {
        difference->x = object->pos.x - centre->pos.x;
        difference->z = object->pos.z - centre->pos.z;
        angle = NuAtan2D(difference->x, difference->z);
        difference->x = object->ai->goalp.x - centre->pos.x;
        difference->z = object->ai->goalp.z - centre->pos.z;
        turn = NuAtan2D(difference->x, difference->z);
        turn = NuAngSub(turn, angle);
        fraction = ai_moveradius / radius;
        limit = (int)(fraction * 10430.378f);
        if (turn > limit) {
            turn = limit;
        } else if (turn < -limit) {
            turn = -limit;
        }
        angle = NuAngAdd(angle, turn);
        difference->x = 0.0f;
        difference->y = 0.0f;
        difference->z = radius;
        NuVecRotateY(difference, difference, angle);
        object->ai->movep.x = difference->x + centre->pos.x;
        object->ai->movep.y = object->ai->goalp.y;
        object->ai->movep.z = centre->pos.z + difference->z;
    }
}

static void AILocatorGroupSysReset(AILOCATORGROUPSYS *system) {
    if (system != NULL) {
        memset(system, 0, sizeof(AILOCATORGROUPSYS));
    }
}

void GameCreatureInteraction2D(AISYS *system, int object_count, APIOBJECT **objects, int *immovable, float delta_time) {
    int index;
    int first_index;
    int second_index;
    int first_fixed;
    int second_fixed;
    APIOBJECT *first;
    APIOBJECT *second;
    NUVEC difference;
    float radius;
    float minimum;
    for (index = 0; index < object_count; ++index) {
        first = objects[index];
        first->ai->antinode_timer -= delta_time;
        if (first->ai->antinode_timer < 0.0f) {
            first->ai->antinode_timer = 0.0f;
        }
    }
    for (first_index = 0; first_index < object_count - 1; ++first_index) {
        first = objects[first_index];
        for (second_index = first_index + 1; second_index < object_count; ++second_index) {
            second = objects[second_index];
            radius = first->ai->mover + second->ai->mover;
            difference.x = first->ai->movep.x - second->ai->movep.x;
            if (difference.x > radius) {
                continue;
            }
            minimum = -radius;
            if (difference.x < minimum) {
                continue;
            }
            difference.z = first->ai->movep.z - second->ai->movep.z;
            if (difference.z > radius || difference.z < minimum) {
                continue;
            }
            if (first->min.y > second->max.y || second->min.y > first->max.y) {
                continue;
            }
            if (first->no_collision_obj == second || second->no_collision_obj == first) {
                continue;
            }
            first_fixed = (((u64)1 << second->objid) & first->ai->dont_avoid_mask) != 0 ? 1 : immovable[first_index];
            second_fixed = (((u64)1 << first->objid) & second->ai->dont_avoid_mask) != 0 ? 1 : immovable[second_index];
            if (first->player_control) {
                first_fixed = 1;
            }
            if (second->player_control) {
                second_fixed = 1;
            }
            if (second->push_priority < first->push_priority) {
                first_fixed = 1;
            } else if (second->push_priority > first->push_priority) {
                second_fixed = 1;
            } else {
                continue;
            }
            if (first_fixed && second_fixed) {
                continue;
            }
            if (!(NuFsqrt(difference.x * difference.x + difference.z * difference.z) < radius)) {
                continue;
            }
            difference.y = 0.0f;
            if (first_fixed) {
                if (first->push_priority > second->priority_pushed_by) {
                    second->priority_pushed_by = first->push_priority;
                    difference.x = -difference.x;
                    difference.z = -difference.z;
                    TestWalkAround(second, first, &difference, radius);
                }
            } else if (second_fixed) {
                if (second->push_priority > first->priority_pushed_by) {
                    first->priority_pushed_by = second->push_priority;
                    TestWalkAround(first, second, &difference, radius);
                }
            } else {
                first->priority_pushed_by = second->push_priority;
                difference.x = -difference.x;
                difference.z = -difference.z;
                TestWalkAround(second, first, &difference, radius);
            }
            if (first->ai->antinode_timer > antinode_time && second->ai->antinode_timer > antinode_time) {
                if (first->ai->antinode_timer > second->ai->antinode_timer) {
                    second->ai->antinode_timer = first->ai->antinode_timer;
                    second->ai->antinode_clockwise = first->ai->antinode_clockwise;
                } else {
                    first->ai->antinode_timer = second->ai->antinode_timer;
                    first->ai->antinode_clockwise = second->ai->antinode_clockwise;
                }
            } else if (second->ai->antinode_timer > antinode_time) {
                first->ai->antinode_timer = second->ai->antinode_timer;
                first->ai->antinode_clockwise = second->ai->antinode_clockwise;
            } else if (first->ai->antinode_timer > 0.0f) {
                second->ai->antinode_timer = first->ai->antinode_timer;
                second->ai->antinode_clockwise = first->ai->antinode_clockwise;
            }
            if (((first->flags ^ second->flags) & 1) != 0) {
                first->ai->flags |= 0x4000;
                second->ai->flags |= 0x4000;
            }
        }
    }
    AISysCreatureAntinodeInteraction(system, object_count, objects, immovable);
}

/* Runs the AI of all characters: their scripts, what they do with their weapons, who sees whom and who is whose opponent. */
void GameAIProcess(void) {
    APIOBJECT *interactive[64];
    APIOBJECT *goodies[64];
    APIOBJECT *baddies[64];
    APIOBJECT *neutrals[64];
    int immovable[64];
    int interactive_count = 0;
    int goody_count = 0;
    int baddy_count = 0;
    int neutral_count = 0;
    u64 awareness = 0;
    int jedi_count = 0;
    int other_count = 0;
    APIOBJECT *first_player = NULL;
    APIOBJECT *second_player = NULL;
    APIOBJECT **interactive_cursor;
    APIOBJECT **goody_cursor;
    APIOBJECT **baddy_cursor;
    APIOBJECT **neutral_cursor;
    GAMEOBJECT *object;
    BOLTTYPE *bolt;
    NUVEC direction;
    NUVEC forward;
    float jedi_offset;
    float other_offset;
    float droid_offset;
    float dot;
    float scale;
    float radius;
    int all_under_cover;
    int full_process;
    int defend;
    int angle;
    int los_count;
    int index;

    if (player != NULL) {
        first_player = (APIOBJECT *)player;
    }
    if (player2 != NULL) {
        second_player = (APIOBJECT *)player2;
    }
    AISysProcess(WORLD->ai_sys, first_player, second_player);

    object = Obj;
    for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
        if ((object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && object->dead == 0) {
            object->flags_ef0 &= ~0x1000;
            if ((object->ai_packet.flags & 0x4000) != 0) {
                object->ai_visibility_extension = draw_attention_distance;
            } else {
                object->ai_visibility_extension = 0.0f;
            }
            if (MiniCutCam != 0 && (object->flags_1fc_word & 0x100) != 0) {
                object->player.pad->buttons_held &= PADBIT_START;
                object->player.pad->buttons_pressed &= PADBIT_START;
            }
        }
    }

    interactive_cursor = interactive;
    active_neutral_count = 0;
    goody_cursor = goodies;
    baddy_cursor = baddies;
    neutral_cursor = neutrals;
    party_under_cover = 0;
    all_under_cover = 1;
    for (index = 0; index < 8; index++) {
        if (Player[index] != NULL && (Player[index]->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (Player[index]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && Player[index]->dead == 0 && !Player[index]->not_with_party) {
            if (Player[index]->helmet == HELMET_STORMTROOPER ||
                (Player[index]->flags_1f8 & (APIOBJECT_SIDE_BADDIE | APIOBJECT_SIDE_NEUTRAL)) != 0) {
                if (alert_obj == NULL || alert_obj->player_index == -1 || alert_obj->not_with_party) {
                    party_under_cover = 1;
                }
            }
            if ((Player[index]->character_data->model_flags & CHARACTER_MODEL_UNTARGETABLE) == 0) {
                all_under_cover = 0;
            }
            if (!Player[index]->player_controlled) {
                if (IsCategory(Player[index], 0) != 0) {
                    jedi_count++;
                } else if (IsCategory(Player[index], 3) == 0 && IsCategory(Player[index], 4) == 0) {
                    other_count++;
                }
            }
        }
        party_follow_offsets[index] = 0.5f;
    }
    if (all_under_cover) {
        party_under_cover = 1;
    }
    AITriggerSetSysProcess(WORLD->ai_trigger_set);

    jedi_offset = 0.0f;
    other_offset = jedi_count * GameAiPartyFollowSpacing;
    other_offset += jedi_offset;
    droid_offset = other_count * GameAiPartyFollowSpacing;
    droid_offset += other_offset;
    for (index = 0; index < 8; index++) {
        if (index < 2 && player == Player[1]) {
            if (index != 0) {
                object = Player[0];
            } else {
                object = Player[1];
            }
        } else {
            object = Player[index];
        }
        if (object != NULL && (object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && (object->dead == 0 || object->invulnerable_timer > 0.0f)) {
            if (party_under_cover != 0 && (object->ai_packet.flags & 0x4000) != 0) {
                party_under_cover = 0;
            }
            if (!(object->player.camera_screen_position.x > -0.85f && object->player.camera_screen_position.x < 0.85f &&
                  object->player.camera_screen_position.y > -0.85f && object->player.camera_screen_position.y < 0.85f) &&
                !object->tag_disabled && drop_back_in_timer > 0.0f) {
                object->ai_packet.working_nearest_opponent_range = 1000000000.0f;
                object->ai_packet.working_opponent_rng = 1000000000.0f;
                object->ai_packet.nearest_opponent = NULL;
                object->ai_packet.working_nearest_opponent = NULL;
                object->ai_packet.opponent = NULL;
                object->ai_packet.working_opponent = NULL;
                object->ai_packet.flags &= ~0x1000;
            } else if ((object->flags_1f8 & APIOBJECT_SIDE_BADDIE) != 0) {
                baddy_count++;
                *baddy_cursor++ = (APIOBJECT *)object;
            } else if ((object->flags_1f8 & APIOBJECT_SIDE_NEUTRAL) != 0) {
                neutral_count++;
                *neutral_cursor++ = (APIOBJECT *)object;
            } else {
                goody_count++;
                *goody_cursor++ = (APIOBJECT *)object;
            }
        }
        if (Player[index] != NULL && (Player[index]->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 &&
            (Player[index]->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && Player[index]->dead == 0 && !Player[index]->not_with_party &&
            !Player[index]->player_controlled) {
            if (IsCategory(Player[index], 0) != 0) {
                party_follow_offsets[Player[index]->player_index] = jedi_offset;
                jedi_offset += GameAiPartyFollowSpacing;
            } else if (IsCategory(Player[index], 3) == 0 && IsCategory(Player[index], 4) == 0) {
                party_follow_offsets[Player[index]->player_index] = other_offset;
                other_offset += GameAiPartyFollowSpacing;
            } else {
                party_follow_offsets[Player[index]->player_index] = droid_offset;
                droid_offset += GameAiPartyFollowSpacing;
            }
        }
    }

    object = Obj;
    for (index = 0; index < HIGHGAMEOBJECT; index++, object++) {
        if ((object->flags_1fc_word & APIOBJECT_FLAG_IN_USE) != 0 && (object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 &&
            object->dead == 0 && object->player.character_context != CHARACTER_CONTEXT_BEEN_TAKEN_OVER) {
            if (object->creature) {
                if ((object->flags_1f8 & APIOBJECT_SIDE_GOODIE_BADDIE) != 0) {
                    baddy_count++;
                    *baddy_cursor++ = (APIOBJECT *)object;
                    goody_count++;
                    *goody_cursor++ = (APIOBJECT *)object;
                } else if ((object->flags_1f8 & APIOBJECT_SIDE_BADDIE) != 0) {
                    baddy_count++;
                    *baddy_cursor++ = (APIOBJECT *)object;
                } else if ((object->flags_1f8 & APIOBJECT_SIDE_NEUTRAL) != 0) {
                    neutral_count++;
                    *neutral_cursor++ = (APIOBJECT *)object;
                } else {
                    goody_count++;
                    *goody_cursor++ = (APIOBJECT *)object;
                }
            }
            if (object->player.pad->bound_pad == NULL) {
                object->player.pad->left_held = 0;
                object->player.pad->left_pressed = 0;
                object->player.pad->left_previous = 0;
                object->player.pad->right_held = 0;
                object->player.pad->right_pressed = 0;
                object->player.pad->right_previous = 0;
                object->player.pad->buttons_held = 0;
                object->player.pad->buttons_pressed = 0;
            }
            awareness |= object->ai_packet.knows_about;
            full_process = object->flags_ef4 & 1;
            if (full_process) {
                object->portal_flags = (object->portal_flags & ~0x88) | ((object->portal_flags & 0x40) << 1);
                object->script_fire_target = NULL;
                if ((object->portal_flags & 0x1000) != 0) {
                    object->portal_flags &= ~0x1000;
                    object->previous_script_target_position = object->script_target_position;
                }
                object->portal_flags &= ~0x6000;
            }
            AISysProcessCharacter(WORLD->ai_sys, (APIOBJECT *)object, &object->ai_packet,
                                  object->ground_flags != 0 || (object->character_data->model_flags & CHARACTER_MODEL_VEHICLE) != 0,
                                  object->ai_elapsed_time, 0, full_process);
            if (object->flags_1fc & 0x80) {
                if (object->respawn_timer > jump_stuck_time) {
                    object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                    object->respawn_timer = 0.0f;
                }
            } else if (object->ai_packet.jumpmode == 0 && object->ai_packet.pathinfo.onpath && object->respawn_timer > jump_stuck_time) {
                if ((object->ai_packet.capabilities & 5) != 0) {
                    object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                    object->respawn_timer = 0.0f;
                } else {
                    object->ai_packet.stuck_path_cnx_blocked = 1;
                }
            }
            if (FreePlay != 0 && !(object->flags_1f8 & 0x400)) {
                if (!(object->flags_1fc & 0x80) && object->player.character_context != CHARACTER_CONTEXT_INTERFACE) {
                    if ((object->ai_packet.flags & 0x100000) != 0) {
                        object->ai_packet.current_route = 0xff;
                        object->unknown_f24 = -1;
                        object->route_frame_state = 0;
                    } else if ((object->ai_packet.flags & 0x400000) != 0 && (object->ai_packet.flags & 0x200000) != 0) {
                        if ((object->flags_ef0 & 8) != 0) {
                            if (object->route_frame_state != object->ai_packet.stuck_cnx_flags) {
                                object->unknown_f24 = -1;
                                object->flags_ef0 &= ~8;
                                object->route_frame_state = 0;
                            }
                        } else {
                            if (object->unknown_f24 == -1 || object->route_frame_state != object->ai_packet.stuck_cnx_flags) {
                                object->unknown_f24 = object->id;
                                object->unknown_f37 = object->ai_packet.next_route;
                                object->player.input_toggle_hold_time = 0.0f;
                                object->route_frame_state = object->ai_packet.stuck_cnx_flags;
                            }
                            object->player.input_toggle_hold_time -= FRAMETIME;
                            if (object->player.input_toggle_hold_time <= 0.0f) {
                                TogglePlayerCharacter(object, 1, 0);
                                if (object->model_draw_result != 0) {
                                    object->player.input_toggle_hold_time = 0.25f;
                                } else {
                                    object->player.input_toggle_hold_time = 0.0f;
                                }
                                if (object->unknown_f24 == object->id) {
                                    TogglePlayerCharacter(object, -1, 0);
                                    object->unknown_f24 = object->id;
                                    AISysFindRoute(&object->ai_packet);
                                    if (object->unknown_f37 == object->ai_packet.next_route) {
                                        object->flags_ef0 |= 8;
                                    }
                                }
                            }
                        }
                    } else {
                        object->unknown_f24 = -1;
                        object->flags_ef0 &= ~8;
                        object->route_frame_state = 0;
                    }
                }
            } else if ((object->ai_packet.flags & 0x400000) != 0) {
                AISysFindRoute(&object->ai_packet);
            }

            defend = 0;
            if ((object->flags_1fc_word & 0x80) != 0 && (object->flags_1fc_word & 0x100) == 0) {
                if ((object->character_data->model_flags & CHARACTER_MODEL_CAN_FIRE) != 0) {
                    object->flags_1fc_word |= 0x200;
                } else {
                    object->flags_1fc_word &= ~0x200;
                }
                object->portal_flags &= 0x7fffffff;
            } else {
                object->flags_1fc_word &= ~0x200;
                if ((object->portal_flags & 0x20) != 0 && object->ai_packet.opponent != NULL) {
                    bolt = GetBoltTypeByID(0, WORLD);
                    // Exact, but this spelling is a guess: some double operation here fixes the order of two loads far above.
                    radius = (double)bolt->lifetime * bolt->speed;
                    defend = 1;
                    if (object->ai_packet.opponent_rng < radius) {
                        NuVecSub(&direction, &((GAMEOBJECT *)object->ai_packet.opponent)->collision_position, &object->collision_position);
                        scale = object->ai_packet.opponent_rng != 0.0f ? 1.0f / object->ai_packet.opponent_rng : 0.0f;
                        NuVecScale(&direction, &direction, scale);
                        NuVecRotateY(&forward, &v001, object->movement_facing_angle);
                        dot = NuVecDot(&direction, &forward);
                        angle = object->ai_packet.opponent_rng < 0.5f ? 0x3555 : object->ai_packet.opponent_rng < 1.0f ? 0x2000 : 0xaaa;
                        if (dot > NuTrigTable[((angle + 0x4000) >> 1) & 0x7fff]) {
                            object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
                            object->script_fire_target = (GAMEOBJECT *)object->ai_packet.opponent->objptr;
                        }
                    }
                }
                if (FreePlay != 0 && !(object->flags_1f8 & 0x400) && object->id == 0x3c) {
                    object->player.pad->buttons_pressed |= 5;
                }
                if ((object->portal_flags & 2) != 0 &&
                    ((object->flags_1f8 & 0x400) != 0 || party_under_cover == 0 || (object->flags_ef0 & 0x200000) != 0) &&
                    (IsCategory(object, 0) != 0 || object->id == 0x37 || object->id == 0x3b || object->id == 0xbd || object->id == 0x61)) {
                    if (WORLD->level_idx == 0xb0) {
                        if ((object->portal_flags & 1) != 0 || (object->player.flags_e20 & 0x10000000) != 0) {
                            object->unknown_db0 = DEFENDTIME;
                        }
                    } else if ((object->portal_flags & 1) != 0 || object->ai_packet.opponent != NULL ||
                               (object->player.flags_e20 & 0x10000000) != 0) {
                        object->unknown_db0 = DEFENDTIME;
                    }
                    if (object->unknown_db0 > 0.0f) {
                        defend = 1;
                        if ((object->player.flags_e20 & 0x80000) != 0 && (object->player.flags_e20 & 0x10000000) != 0) {
                            object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
                        }
                    }
                }
                if ((object->portal_flags & 0x4000000) != 0) {
                    defend = 1;
                    if ((object->player.flags_e20 & 0x80000) != 0) {
                        object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
                        object->portal_flags &= ~0x4000000;
                    }
                }
                if ((object->id == 5 || object->id == 0xde) && !(object->flags_1fc & 0x80) && object->player_index != -1) {
                    defend = 1;
                }
                if (defend || (object->portal_flags & 0xc) != 0) {
                    if ((object->player.flags_e20 & 0x80000) == 0 && object->player.character_context != 7 &&
                        object->player.weapon_draw_state == 0) {
                        object->player.pad->buttons_pressed |= GAMEPAD_ACTION;
                    }
                } else if ((object->player.pad->buttons_pressed & GAMEPAD_ACTION) == 0 && (object->player.flags_e20 & 0x80000) != 0 &&
                           object->player.character_context != 6 && object->player.weapon_draw_state == 0) {
                    object->player.pad->buttons_pressed |= 0x20;
                }
                if (object->id == 0x3c) {
                    if (object->ai_packet.opponent != NULL) {
                        if ((object->player.pad->buttons_pressed & GAMEPAD_ACTION) != 0) {
                            object->portal_flags |= 0x80000000;
                        }
                        if ((object->portal_flags & 0x80000000) != 0) {
                            object->ai_packet.speed = 1;
                        }
                    } else {
                        object->portal_flags &= 0x7fffffff;
                    }
                }
            }
            if (object->id == 0x5a && !(object->flags_1fc & 0x80)) {
                if (object->player.jump_variant_state == 1) {
                    if (object->player.pad->input_magnitude <= 0.5f) {
                        object->player.unknown_5b8[2] += FRAMETIME;
                        if (object->player.unknown_5b8[2] > 0.1f) {
                            object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                            object->player.unknown_5b8[2] = 0.0f;
                        }
                    } else {
                        object->player.unknown_5b8[2] = 0.0f;
                    }
                } else if (object->player.pad->input_magnitude > 0.5f) {
                    object->player.unknown_5b8[2] += FRAMETIME;
                    if (object->player.unknown_5b8[2] > 1.0f) {
                        object->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                        object->player.unknown_5b8[2] = 0.0f;
                    }
                } else {
                    object->player.unknown_5b8[2] = 0.0f;
                }
            }
            if (object->ai_packet.opponent != NULL) {
                SetObjAsHeadTarget(object, (GAMEOBJECT *)object->ai_packet.opponent->objptr, 2, 1.0f, 0.0f, 0.0f);
            }
            if (object->player.gizforce_target != NULL && object->player.gizforce_target->being_used) {
                SetHeadTarget(object, &object->player.gizforce_target->position, 3, 0.01f, 0.0f, 0.0f);
            }
        }
        if ((object->flags_1fc_word & APIOBJECT_FLAG_CHARACTER) != 0 && object->dead == 0 && object->context_target_position == NULL &&
            (object->character_data->game_character->flags & CHARACTER_GAME_GHOST) == 0) {
            interactive_count++;
            *interactive_cursor++ = (APIOBJECT *)object;
            object->ai_collision_priority = HIGHGAMEOBJECT - object->object_id;
            object->ai_resolved_collision_priority = 0;
            if (object->flags_1fc_bit_1 || (object->flags_ef0 & 0x10000000) != 0) {
                object->ai_collision_priority |= 0x8000;
            }
            if (!object->player_controlled) {
                if ((object->ai_packet.flags & 0x80000000) != 0) {
                    object->ai_collision_priority |= 0x4000;
                }
                if ((object->ai_packet.flags & 0x40000000) != 0) {
                    object->ai_collision_priority |= 0x2000;
                }
                if (object->ai_packet.going_to_special_move_cnx) {
                    object->ai_collision_priority |= 0x1000;
                }
                if ((object->player.pad->runtime_flags & 2) != 0) {
                    object->ai_collision_priority |= 0x800;
                }
                if (!object->ai_packet.pathinfo.onpath || object->ai_packet.pathinfo.cnx == NULL) {
                    object->ai_collision_priority |= 0x400;
                }
                if (object->ai_packet.dest_goalrange == 0.0f) {
                    direction.x = object->ai_packet.dest_pos.x - object->position.x;
                    direction.z = object->ai_packet.dest_pos.z - object->position.z;
                    radius = object->ai_packet.mover + 1.0f;
                    if (direction.x * direction.x + direction.z * direction.z < radius * radius) {
                        object->ai_collision_priority |= 0x200;
                    }
                }
            }
            object->ai_packet.flags |= 0x2000;
            if (object->opponent != NULL && (object->opponent->flags_1fc & APIOBJECT_FLAG_IN_USE) == 0) {
                object->opponent = NULL;
            }
            if (object->ai_packet.opponent != NULL &&
                (!object->ai_packet.opponent->used || (object->ai_packet.opponent->ai->flags & 0x2000) == 0)) {
                object->ai_packet.opponent = NULL;
                object->ai_packet.opponent_rng = 1000000000.0f;
            }
            if ((object->flags_ef3 & 1) != 0 || debug_ignore_players != 0) {
                object->excluded_opponents |= (u64)1 << player->object_id;
                if (player2 != NULL) {
                    object->excluded_opponents |= (u64)1 << player2->object_id;
                }
            }
            if (object->flags_1fc & 0x80) {
                if (WALKSTEALTH != 0) {
                    if (object->ground_flags != 0 &&
                        object->player.pad->input_magnitude > object->character_data->game_character->walk_speed) {
                        object->portal_flags |= 0x100;
                    }
                } else if (object->ground_flags != 0 &&
                           object->player.pad->input_magnitude > object->character_data->game_character->tiptoe_speed) {
                    object->portal_flags |= 0x100;
                }
            }
        } else if (object->invulnerable_timer > 0.0f) {
            object->ai_packet.flags |= 0x2000;
        } else {
            object->ai_packet.nearest_opponent = NULL;
            object->ai_packet.opponent = NULL;
            object->ai_packet.flags &= ~0x2000;
        }
    }

    active_goody_count = goody_count;
    active_baddy_count = baddy_count;
    active_neutral_count = neutral_count;
    los_count = baddy_count;
    for (index = 0; index < neutral_count; index++) {
        baddies[los_count++] = neutrals[index];
    }
    if (GameAiLosDivisor != 0) {
        timetogetlos = los_count * los_count * FRAMETIME / GameAiLosDivisor;
    } else {
        timetogetlos = 1000000000.0f;
    }
    APIObjectLOSChecks(WORLD->object_sys, GameAiLosDivisor, goody_count, (GAMEOBJECT **)goodies, los_count, (GAMEOBJECT **)baddies,
                       WORLD->current_level->raycast_step);
    if (test_new_interaction != 0) {
        GameCreatureInteraction2D(WORLD->ai_sys, interactive_count, interactive, immovable, FRAMETIME);
    } else {
        LEGO_AISysCreatureInteraction2D(WORLD->ai_sys, interactive_count, interactive, immovable, FRAMETIME);
    }
    if (party_under_cover != 0) {
        for (index = 0; index < 8; index++) {
            if (Player[index] != NULL) {
                Player[index]->ai_packet.flags &= ~0x4000;
            }
        }
    }
    GameCreatureOpponentSelection(WORLD->ai_sys, interactive_count, interactive, goody_count, goodies, baddy_count, baddies, awareness,
                                  FRAMETIME);
    TurretOpponentSelection(WORLD->turret_sys, goody_count, (GAMEOBJECT ***)goodies, baddy_count, (GAMEOBJECT ***)baddies);
}

void CheckAIArea(AIAREA *area) {
    GAMEOBJECT *object;
    NUVEC local_position;
    int i;
    area->checks = 0;
    area->flags &= ~7;
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; i++, object++) {
        if (object->flags_1fc_word & 1 && object->flags_1fc_word & 0x1000 &&
            (object->dead == 0 || object->invulnerable_timer > 0.0f || object->player_controlled)) {
            NuVecSub(&local_position, &object->position, &area->pos);
            NuVecRotateY(&local_position, &local_position, -area->roty);
            if (-area->size.x <= local_position.x && local_position.y >= -0.1f && -area->size.z <= local_position.z &&
                local_position.x <= area->size.x && local_position.y <= area->size.y && local_position.z <= area->size.z) {
                area->checks |= (u64)1 << object->object_id;
                if (object->player_controlled) {
                    area->flags |= 1;
                }
                if ((object->flags_1f8 & 1) != 0) {
                    area->flags |= 4;
                } else if ((object->flags_1f8 & 4) == 0) {
                    area->flags |= 2;
                }
            }
        }
    }
}

int CheckPosAIArea(AIAREA *area, NUVEC *position, float tolerance) {
    NUVEC local_position;
    if (area == NULL || position == NULL) {
        return 0;
    }

    NuVecSub(&local_position, position, &area->pos);
    NuVecRotateY(&local_position, &local_position, -area->roty);

    return local_position.x + tolerance >= -area->size.x && local_position.y + tolerance >= -0.1f &&
           local_position.z + tolerance >= -area->size.z && local_position.x - tolerance <= area->size.x &&
           local_position.y - tolerance <= area->size.y && local_position.z - tolerance <= area->size.z;
}

unsigned char LevelCharacterTypeID(char *name) {
    int index;
    if (WORLD->level_idx == 0xb0) {
        for (index = 0; index < 240; ++index) {
            if (NuStrICmp(name, CDataList[index].name) == 0) {
                return index;
            }
        }
    } else {
        if (NuStrICmp(name, "Everyone") == 0) {
            return 0x40;
        }
        if (CurrentStoryCList != NULL) {
            for (index = 0; CurrentStoryCList[index].model_id != -1 && index < 64; ++index) {
                if (NuStrICmp(name, apicharsys->char_data[CurrentStoryCList[index].model_id].name) == 0) {
                    return index;
                }
            }
        }
    }
    return -1;
}

char *LevelCharacterName(unsigned char index) {
    if (index != 0xff && CurrentStoryCList != NULL && CurrentStoryCList[index].model_id != -1) {
        return apicharsys->char_data[CurrentStoryCList[index].model_id].name;
    }
    return NULL;
}

unsigned char LevelCharacterGlobalID(unsigned char index) {
    if (WORLD->level_idx == 0xb0) {
        return index;
    }
    if (index != 0xff && CurrentStoryCList != NULL) {
        return CurrentStoryCList[index].model_id;
    }
    return -1;
}

int GlobalCharacterTypeID(char *name) {
    unsigned char index;
    for (index = 0; index < apicharsys->character_count; ++index) {
        if (NuStrICmp(name, apicharsys->char_data[index].name) == 0) {
            return index;
        }
    }
    return -1;
}

char *GlobalCharacterName(int id) {
    if (id != -1 && id < apicharsys->character_count) {
        return apicharsys->char_data[id].name;
    }
    return NULL;
}

void GlobalCharacterRender(NUVEC *position, i16 angle, int character, int unused, struct EDCREATURE_s *creature) {
    i16 layers[32];
    int model_id;
    int count;
    CHARACTER_MODEL_LAYERS *model;
    unsigned int layer_mask;
    NUVEC scale;
    NUMTX matrix;
    if (character < 0xff) {
        model_id = apicharsys->playermodelids[character];
        if (model_id != -1) {
            model = &apicharsys->models[model_id];
            layer_mask = apicharsys->char_data[character].game_character->layer_mask;
            count = PCBuildModelLayerList(model, layers, layer_mask);
            if (count > 0) {
                angle = NuAngAdd(angle, 0x8000);
                scale.x = scale.y = scale.z = CDataList[character].model_scale;
                NuMtxSetScale(&matrix, &scale);
                NuMtxTranslate(&matrix, position);
                NuMtxPreRotateY(&matrix, angle);
                NuHGobjRndr(model->hierarchy, &matrix, count, layers);
            }
        }
    }
}

void *GlobalCharacterHGobj(int id) {
    i16 model;
    if (id == -1) {
        return NULL;
    }
    model = apicharsys->playermodelids[id];
    if (model != -1) {
        return apicharsys->models[model].hierarchy;
    }
    return NULL;
}

int GameAIActionParseSpeed(char *name, unsigned char *speed) {
    if (NuStrICmp(name, "RUN") == 0) {
        *speed = 0;
        return 1;
    }
    if (NuStrICmp(name, "WALK") == 0) {
        *speed = 1;
        return 1;
    }
    if (NuStrICmp(name, "TIPTOE") == 0) {
        *speed = 2;
        return 1;
    }
    return 0;
}

float GetCharacterGoalSpeed(APIOBJECT *object) {
    if (object == NULL || object->ai == NULL) {
        return 0.0f;
    }
    switch (object->ai->speed) {
        case 0:
            return object->character_data->game_character->run_speed * FRAMETIME;
        case 1:
            return object->character_data->game_character->walk_speed * FRAMETIME;
        case 2:
            return object->character_data->game_character->tiptoe_speed * FRAMETIME;
        default:
            return 0.0f;
    }
}

float GetViewRange(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return apicharsys->char_data[id].game_character->viewdistance;
}

float GetHearDistance(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return apicharsys->char_data[id].game_character->heardistance;
}

float GetMaxViewHeight(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return apicharsys->char_data[id].game_character->maxviewheight;
}

float GetMinViewHeight(int id) {
    if (id == -1) {
        return 0.0f;
    }
    return apicharsys->char_data[id].game_character->minviewheight;
}

APIOBJECT *GetNamedAPIObject(AISYS *system, char *name) {
    GAMEOBJECT *object;
    AICREATURE *creature;
    int index;
    char player_name[64];
    object = NULL;
    if (system != NULL) {
        for (index = 0; index < HIGHGAMEOBJECT; index++) {
            if ((Obj[index].flags_1fc & 1) == 0) {
                continue;
            }
            if (Obj[index].creature && Obj[index].ai_packet.creatdataix != 0xff) {
                creature = &system->creatures[Obj[index].ai_packet.creatdataix];
                if (creature != NULL && NuStrICmp(creature->name, name) == 0) {
                    object = &Obj[index];
                    break;
                }
            }
            if (NuStrICmp(Obj[index].character_data->name, name) == 0) {
                object = &Obj[index];
                break;
            }
        }
    }
    if (object != NULL) {
        return (APIOBJECT *)object;
    }
    if (NuStrICmp(name, "player") == 0) {
        object = player;
    } else if (NuStrICmp(name, "player_2") == 0) {
        object = player != Player[0] ? Player[0] : Player[1];
    } else {
        for (index = 0; index < 8; index++) {
            if (Player[index] == NULL) {
                continue;
            }
            sprintf(player_name, "Player%d", index);
            if (NuStrICmp(player_name, name) == 0) {
                object = Player[index];
                break;
            }
        }
    }
    if (object != NULL) {
        return (APIOBJECT *)object;
    }
    return NULL;
}

void GameAILoad(AISYS *system, int version, NUGSCN *scene, VARIPTR *buffer, VARIPTR *buffer_end) {
    VARIPTR cursor;
    char tag[8];
    int path_index;
    int connection;
    int side;
    int tag_length;
    AIPATH *path;
    AIPATHCNX *entry;
    if (version <= 11 && system->aipathsys != NULL) {
        for (path_index = 0; path_index < system->aipathsys->npaths; ++path_index) {
            path = system->aipathsys->paths[path_index];
            for (connection = 0; connection < path->ncnxs; ++connection) {
                entry = &path->cnxs[connection];
                for (side = 0; side < 2; ++side) {
                    entry->flags[side] = 0;
                    entry->orig_flags[side] = 0;
                }
            }
        }
    }
    tag_length = EdFileReadChar();
    if (tag_length != 0 && tag_length <= 8) {
        EdFileRead(tag, tag_length);
        if (NuStrICmp(tag, "LEGO") == 0) {
            EdFileReadInt();
            system->gameaisys = AISysBufferAlloc(&cursor, &system->endbuff, 4);
        }
    }
}

int AIRespawnOnPath(APIOBJECT *apiobject) {
    GAMEOBJECT *object = (GAMEOBJECT *)apiobject;
    if (object->dead == 0 && !apiobject->ai->pathinfo.onpath && (object->flags_1fc_word & 0x2000) != 0 &&
        (object->character_data->model_flags & 0x400000) == 0 && object->objptr->player.character_context != 0x2c &&
        object->objptr->player.takeover_source == NULL && object->respawn_timer > 2.0f) {
        if ((object->character_data->model_flags & 0x200000) == 0) {
            StartBigJump(object->objptr, &object->respawn_position, 0, 0.5f, 1.0f, 0);
        } else {
            object->start_position = object->respawn_position;
            object->position = object->respawn_position;
            object->velocity = v000;
            ResetPlayerMoves(object->objptr);
            object->respawn_timer = 0.0f;
        }
    }
    return 0;
}

int AIBigJumpToDestination(APIOBJECT *apiobject, NUVEC *destination) {
    GAMEOBJECT *object = (GAMEOBJECT *)apiobject;
    GAMEOBJECT *owner;
    if (destination != NULL && object != NULL && object->objptr != NULL && object->dead == 0 &&
        object->objptr->player.character_context != 0x2c) {
        owner = object->objptr;
        if (owner->player.takeover_source != NULL) {
            SnapCreaturePos(owner, destination, 0, NULL, 0);
        } else if ((object->character_data->model_flags & 0x200000) == 0) {
            StartBigJump(owner, destination, 0, 0.5f, 1.0f, 0);
        } else {
            object->start_position = *destination;
            object->position = *destination;
            object->velocity = v000;
            ResetPlayerMoves(owner);
            object->respawn_timer = 0.0f;
        }
    }
    return 1;
}

int GameFindAlternativeSpecialObject(AISYS *system, NUHSPECIAL *special) {
    EQUIVALENT_GROUP *group;
    int i;
    int j;
    if (special != NULL && NuSpecialExistsFn(special) != 0 && WORLD->equivalent_groups != NULL) {
        group = WORLD->equivalent_groups;
        for (i = 0; i < WORLD->equivalent_group_count; i++) {
            for (j = 0; j < group->count; j++) {
                if (NuSpecialCompare(special, &group->specials[j]) != 0) {
                    for (j = 0; j < group->count; j++) {
                        if (NuSpecialGetVisibilityFn(&group->specials[j]) != 0) {
                            *special = group->specials[j];
                            return 1;
                        }
                    }
                    return 0;
                }
            }
            group = (EQUIVALENT_GROUP *)((char *)group + group->size);
        }
    }
    return 0;
}

static int TryToTeleportToNextNode(GAMEOBJECT *object, AIPATHNODE *node) {
    NUVEC position;
    if (!object->creature && object->ai_packet.pathinfo.onpath &&
        (object->offscreen_time >= g_unk006457c4 ||
         (object->model_draw_result == 0 && !object->tag_disabled && drop_back_in_timer > 0.0f))) {
        position = node->p;
        position.y = position.y + object->bounds_half_height;
        if (NuCameraClipTestSphere(&position, object->bounds_half_height, &numtx_identity) != 0) {
            object->ai_packet.apiobj->pos = node->p;
            object->initial_position = object->ai_packet.apiobj->pos;
            object->collision_position = object->ai_packet.apiobj->pos;
            plr_lastpos = object->collision_position;
            object->start_position = object->collision_position;
            object->velocity = v000;
            InitPlayerShadow(object);
            SetPlayerOnSurface(object, 0);
            object->special_move_timer = 0.0f;
            object->helper_type = 0;
            object->helper_wait = 0;
            object->ai_packet.jumpmode = 0;
            if (object->player.takeover_source == NULL) {
                ClearPlayerContext(object, 0);
                ResetPlayerContexts(&object->player);
            }
            return 1;
        }
    }
    return 0;
}

int MidSpecialMove(AISYS *system, AIPACKET *packet, APIOBJECT *object) {
    GAMEOBJECT *owner = (GAMEOBJECT *)object->objptr;
    AIPATHNODE *node;
    AIPATH *path;
    int skip_inside;
    int flags;
    int index;
    owner->special_move_timer -= FRAMETIME;
    if (owner->special_move_timer < 0.0f) {
        owner->special_move_timer = 0.0f;
    }
    if (owner->ai_packet.jumptonode != NULL) {
        if (TryToTeleportToNextNode(owner, owner->ai_packet.jumptonode) != 0) {
            owner->ai_packet.jumptonode = NULL;
            return 0;
        }
        switch ((signed char)owner->helper_type) {
            case 1:
                switch ((signed char)owner->helper_wait) {
                    case 0:
                        if (owner->player.character_context == 0xf || owner->player.character_context == 0x11 ||
                            (owner->player.character_context == 0 && owner->player.action_movement_state == 6)) {
                            owner->ai_packet.goalp = owner->ai_packet.jumptonode->p;
                            owner->ai_packet.goalr = 0.0f;
                            object->push_priority |= 0x4000;
                            return 1;
                        }
                        owner->helper_wait = 1;
                        owner->special_move_timer = 1.0f;
                    case 1:
                        owner->ai_packet.goalp = owner->ai_packet.jumptonode->p;
                        owner->ai_packet.goalr = 0.0f;
                        if (owner->ai_packet.insidenodeix == owner->ai_packet.jumptonode - owner->ai_packet.pathinfo.path->nodes ||
                            owner->special_move_timer == 0.0f) {
                            owner->special_move_timer = 1.0f;
                            owner->ai_packet.jumptonode = NULL;
                            break;
                        }
                        object->push_priority |= 0x4000;
                        return 1;
                    default:
                        return 0;
                }
                break;
            case 2:
                if (owner->player.character_context == 0x20) {
                    owner->player.launch_origin = owner->ai_packet.jumptonode->p;
                    object->push_priority |= 0x4000;
                    return 1;
                }
                owner->special_move_timer = 1.0f;
                owner->ai_packet.jumptonode = NULL;
                break;
            default:
                flags = packet->pathinfo.cnx->flags[packet->pathinfo.dir] & packet->capabilities;
                if (packet->jumpmode == 5) {
                    if (owner->player.character_context == 0) {
                        packet->jumpmode = 0;
                    } else {
                        owner->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                        object->push_priority |= 0x4000;
                        return 1;
                    }
                }
                node = owner->ai_packet.jumptonode;
                if (node->on_platform != 0 && (node->flags & 2) != 0) {
                    path = owner->ai_packet.pathinfo.path;
                    skip_inside = 1;
                    if (path != NULL) {
                        index = node - path->nodes;
                        if ((path->updatedpos[index / 8] & (1 << (index % 8))) == 0) {
                            AIPathNodeUpdatePos(system, path, node);
                        }
                    }
                    if (owner->ground_flags != 0 && owner->supporting_platform_id != -1 && CurrentTerrain != NULL &&
                        NuSpecialGetInstanceix(&owner->ai_packet.jumptonode->platform) ==
                            CurrentTerrain->platforms[owner->supporting_platform_id].scene_object_index) {
                        skip_inside = 0;
                    }
                } else {
                    skip_inside = 0;
                }
                if (object->stuck_time > 2.0f ||
                    (skip_inside == 0 &&
                     owner->ai_packet.insidenodeix == owner->ai_packet.jumptonode - owner->ai_packet.pathinfo.path->nodes)) {
                    owner->ai_packet.jumptonode = NULL;
                } else if (owner->player.character_context != 0 &&
                           (owner->position.y < owner->ai_packet.jumptonode->miny ||
                            (packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x80000000) != 0)) {
                    owner->ai_packet.jumptonode = NULL;
                }
                if (owner->ai_packet.jumptonode != NULL) {
                    if ((flags & 0x40) == 0) {
                        if ((flags & 4) != 0) {
                            owner->player.pad->buttons_held |= GAMEPAD_JUMP;
                            owner->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                        } else if ((owner->portal_flags & 0x200) != 0 && owner->velocity.y < 0.0f) {
                            owner->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                            owner->portal_flags &= ~0x200;
                        }
                    }
                    owner->ai_packet.goalp = owner->ai_packet.jumptonode->p;
                    owner->ai_packet.goalr = 0.0f;
                    object->push_priority |= 0x4000;
                    return 1;
                }
                break;
        }
    }
    owner->helper_wait = 0;
    owner->helper_type = 0;
    return 0;
}

int PreparingForSpecialMove(AIPACKET *packet, APIOBJECT *object, int ground) {
    AIPATHCNX *cnx = NULL;
    int index = 0;
    AIPATHNODE *from = NULL;
    AIPATHNODE *to = NULL;
    int ready = 0;
    GAMEOBJECT *owner = (GAMEOBJECT *)object->objptr;
    unsigned int capabilities;
    NUVEC offset;
    float radius;
    float distance;
    float jump_distance;
    float node_distance;
    GAMEOBJECT *other;
    int far_end;
    int blocked;
    int i;
    if (owner->id == 0x7f) {
        return 0;
    }
    if (packet->pathinfo.cnx->flags[packet->pathinfo.dir] != 0 && (packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x40000000) == 0) {
        capabilities = packet->capabilities & packet->pathinfo.cnx->flags[packet->pathinfo.dir];
        if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x8000) != 0 &&
            (owner->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) == 0 && owner->takeover_target == NULL &&
            owner->player.character_context != 0x3e && (capabilities & ~0x8000) == 0) {
            AIScriptSetBaseScriptStateByName(&object->ai->processor, "TakeOverJump");
            return 1;
        }
        if (capabilities == 0 || (packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x98000000) != 0) {
            packet->goalp = object->pos;
            packet->goalr = 0.0f;
            object->push_priority |= 0x2000;
            return 1;
        } else {
            if (packet->pathinfo.onpath && (capabilities & 4) != 0) {
                cnx = packet->pathinfo.cnx;
                from = &packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir]];
                index = cnx->ix[packet->pathinfo.dir == 0];
                to = &packet->pathinfo.path->nodes[index];
                if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x800) != 0) {
                    offset.x = to->p.x - from->p.x;
                    offset.y = 0.0f;
                    offset.z = to->p.z - from->p.z;
                    radius = from->r - packet->mover;
                    if (radius < 0.0f) {
                        radius = 0.0f;
                    }
                    NuVecScale(&offset, &offset, radius / cnx->xzdist);
                    NuVecAdd(&packet->goalp, &from->p, &offset);
                    packet->stuck_dont_jump_now = 1;
                    packet->goalr = 0.0f;
                    object->push_priority |= 0x2000;
                    return 1;
                }
                if (NuVecXZDistSqr(&object->pos, &to->p, &offset) >= to->r2) {
                    if (TryToTeleportToNextNode(owner, to) != 0) {
                        return 0;
                    }
                    packet->jumptonode = to;
                    packet->jumpmode = 0;
                    owner->player.pad->buttons_held |= GAMEPAD_JUMP;
                    owner->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                    packet->goalp = packet->jumptonode->p;
                    packet->goalr = 0.0f;
                    object->push_priority |= 0x2000;
                    return 1;
                }
            }
            if (owner->id == 5 || owner->id == 0xde) {
                if ((capabilities & 3) != 0) {
                    capabilities |= 0x1000;
                }
            } else if ((capabilities & 3) != 0) {
                if (packet->pathinfo.onpath) {
                    cnx = packet->pathinfo.cnx;
                    from = &packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir]];
                    index = cnx->ix[packet->pathinfo.dir == 0];
                    to = &packet->pathinfo.path->nodes[index];
                    distance = NuVecXZDistSqr(&object->pos, &to->p, &offset);
                    if (distance < to->r2) {
                        packet->jumpmode = 0;
                    } else {
                        if ((cnx->flags[packet->pathinfo.dir] & 0x200) == 0 && packet->insidenodeix != index &&
                            (packet->pathinfo.path->occupied[index / 8] & (1 << (index % 8))) != 0) {
                            if (TryToTeleportToNextNode(owner, to) != 0) {
                                return 0;
                            }
                            packet->jumpmode = 1;
                        } else if (packet->jumpmode == 0) {
                            distance = packet->pathinfo.dist * cnx->xzdist;
                            packet->jumpmode = 1;
                            if (packet->pathinfo.dir != 0) {
                                if (distance < from->r) {
                                    packet->jumpmode = 0;
                                }
                            } else if (distance > cnx->xzdist - to->r) {
                                packet->jumpmode = 0;
                            }
                        }
                    }
                } else {
                    packet->jumpmode = 0;
                }
                if (packet->jumpmode != 0) {
                    offset.x = to->p.x - from->p.x;
                    offset.y = 0.0f;
                    offset.z = to->p.z - from->p.z;
                    radius = from->r;
                    if (radius < 0.0f) {
                        radius = 0.0f;
                    }
                    NuVecScale(&offset, &offset, radius / cnx->xzdist);
                    NuVecAdd(&packet->goalp, &from->p, &offset);
                    distance = NuVecXZDistSqr(&object->pos, &packet->goalp, &offset);
                    if (ground != 0 && (distance < g_unk006457d4 * g_unk006457d4 || owner->respawn_timer > jump_stuck_time)) {
                        ready = 1;
                        packet->goalp = object->pos;
                    }
                    packet->goalr = 0.0f;
                    if ((capabilities & 2) != 0) {
                        jump_distance = g_unk006457dc;
                    } else {
                        jump_distance = g_unk006457d8;
                    }
                    if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x800) != 0) {
                        packet->jumpmode = 1;
                        packet->stuck_dont_jump_now = 1;
                    }
                    switch (packet->jumpmode) {
                        case 1:
                            if (ready != 0) {
                                if ((cnx->flags[packet->pathinfo.dir] & 0x200) == 0 && packet->insidenodeix != index &&
                                    (packet->pathinfo.path->occupied[index / 8] & (1 << (index % 8))) != 0) {
                                    if (TryToTeleportToNextNode(owner, to) != 0) {
                                        return 0;
                                    }
                                } else if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x800) == 0) {
                                    if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x400) != 0 ||
                                        ((to->flags | from->flags) & 2) == 0 || NuSpecialCompare(&from->platform, &to->platform) != 0) {
                                        packet->jumpmode = 4;
                                    } else {
                                        packet->jumpmode = 2;
                                    }
                                }
                            }
                            break;
                        case 2:
                            if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x400) != 0) {
                                packet->jumpmode = 4;
                            } else {
                                distance = NuVecDist(&object->pos, &to->p, &offset);
                                if (((to->flags | from->flags) & 2) == 0 || distance - to->r > jump_distance) {
                                    packet->jumpmode = 3;
                                    if ((to->flags & 2) == 0) {
                                        owner->unknown_db4 = distance;
                                    } else {
                                        owner->unknown_db4 = 0.0f;
                                    }
                                }
                            }
                            break;
                        case 3:
                            if ((packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0x400) != 0) {
                                packet->jumpmode = 4;
                            } else {
                                distance = NuVecDist(&object->pos, &to->p, &offset);
                                if (((to->flags | from->flags) & 2) == 0 || distance - to->r < jump_distance) {
                                    if (((to->flags | from->flags) & 2) == 0) {
                                        owner->unknown_db4 = 0.0f;
                                    }
                                    if (distance > owner->unknown_db4) {
                                        packet->jumpmode = 4;
                                        owner->unknown_db4 = 0.0f;
                                    } else {
                                        owner->unknown_db4 = distance;
                                    }
                                }
                            }
                            break;
                        case 4:
                            if ((cnx->flags[packet->pathinfo.dir] & 2) != 0) {
                                if (owner->player.jump_reentry_timer <= 0.0f) {
                                    packet->jumpmode = 5;
                                    owner->portal_flags |= 0x200;
                                }
                                break;
                            }
                            packet->jumpmode = 5;
                            owner->portal_flags &= ~0x200;
                        case 5:
                            if (TryToTeleportToNextNode(owner, to) != 0) {
                                return 0;
                            }
                            blocked = 0;
                            if ((cnx->flags[packet->pathinfo.dir] & 0x200) == 0) {
                                other = Obj;
                                for (i = 0; i < HIGHGAMEOBJECT; i++, other++) {
                                    if ((other->flags_1fc_word & 1) == 0 || other == owner || (other->flags_1fc_word & 0x1000) == 0 ||
                                        other->dead != 0) {
                                        continue;
                                    }
                                    if (other != player && other->ai_packet.pathinfo.cnx == packet->pathinfo.cnx &&
                                        other->ai_packet.jumptonode == NULL && other->ai_packet.jumpmode < packet->jumpmode) {
                                        continue;
                                    }
                                    if (owner->collision_min.y > to->p.y + g_unk006457e0) {
                                        if (other->collision_min.y > to->p.y + g_unk006457e0) {
                                            continue;
                                        }
                                    } else if (owner->collision_min.y < to->p.y - g_unk006457e0 &&
                                               other->collision_min.y < to->p.y - g_unk006457e0) {
                                        continue;
                                    }
                                    radius = other->ai_packet.mover + other->ai_packet.mover + packet->mover;
                                    offset.x = other->position.x - to->p.x;
                                    if (offset.x < radius && offset.x > -radius) {
                                        offset.z = other->position.z - to->p.z;
                                        /* The second test is of x again, not of z. */
                                        if (offset.z < radius && offset.x > -radius && other->collision_max.y >= to->p.y &&
                                            other->collision_min.y <= to->p.y + owner->scaled_height &&
                                            offset.x * offset.x + offset.z * offset.z < radius * radius) {
                                            blocked = 1;
                                            break;
                                        }
                                    }
                                }
                            }
                            if (blocked) {
                                packet->jumpmode = 1;
                            } else {
                                packet->jumptonode = to;
                                owner->player.pad->buttons_pressed |= GAMEPAD_JUMP;
                            }
                            break;
                    }
                    object->push_priority |= 0x2000;
                    return 1;
                }
            }
            if ((capabilities & 0x18) != 0) {
                cnx = packet->pathinfo.cnx;
                if (owner->special_move_timer == 0.0f) {
                    to = &packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir == 0]];
                    if (owner->player.character_context == 0xf || owner->player.character_context == 0x11 ||
                        (owner->player.character_context == 0 && owner->player.action_movement_state == 6)) {
                        packet->goalp = to->p;
                        packet->goalr = 0.0f;
                        owner->ai_packet.jumptonode = to;
                        owner->helper_type = 1;
                        owner->helper_wait = 0;
                        owner->special_move_timer = 0.0f;
                        object->push_priority |= 0x2000;
                        return 1;
                    }
                    if (TryToTeleportToNextNode(owner, to) != 0) {
                        return 0;
                    }
                    packet->goalp = packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir]].p;
                    packet->goalr = 0.0f;
                    owner->player.pad->buttons_held |= GAMEPAD_SPECIAL;
                    owner->player.pad->buttons_pressed |= GAMEPAD_SPECIAL;
                    object->push_priority |= 0x2000;
                    return 1;
                }
                packet->goalp = object->pos;
                packet->goalr = 0.0f;
                object->push_priority |= 0x2000;
                return 1;
            }
            if ((capabilities & 0x20000000) != 0) {
                cnx = packet->pathinfo.cnx;
                if (packet->pathinfo.dist > 0.5f) {
                    far_end = 0;
                } else {
                    far_end = 1;
                }
                from = &packet->pathinfo.path->nodes[cnx->ix[far_end == 0]];
                to = &packet->pathinfo.path->nodes[cnx->ix[far_end]];
                offset.x = to->p.x - from->p.x;
                offset.y = 0.0f;
                offset.z = to->p.z - from->p.z;
                radius = from->r - packet->mover;
                if (radius < 0.0f) {
                    radius = 0.0f;
                }
                NuVecScale(&offset, &offset, radius / cnx->xzdist);
                NuVecAdd(&packet->goalp, &from->p, &offset);
                offset.x = packet->pathinfo.width;
                offset.y = 0.0f;
                offset.z = 0.0f;
                NuVecRotateY(&offset, &offset, cnx->roty);
                NuVecAdd(&packet->goalp, &packet->goalp, &offset);
                packet->goalr = 0.0f;
                distance = NuVecXZDistSqr(&object->pos, &packet->goalp, &offset);
                if (distance < g_unk006457d4 * g_unk006457d4) {
                    if (packet->dest_pathinfo.cnx == cnx) {
                        node_distance = to->r / cnx->xzdist;
                        if (far_end != 0) {
                            if (packet->dest_pathinfo.dist < 1.0f - node_distance) {
                                packet->jumpmode = 0;
                                object->push_priority |= 0x2000;
                                return 1;
                            }
                        } else if (packet->dest_pathinfo.dist > node_distance) {
                            packet->jumpmode = 0;
                            object->push_priority |= 0x2000;
                            return 1;
                        }
                    }
                    if (packet->pathinfo.dir == far_end) {
                        return 0;
                    }
                    switch (packet->jumpmode) {
                        case 0:
                            if (cnx->open == 0) {
                                packet->jumpmode = 1;
                            }
                            break;
                        case 1:
                            if (cnx->open != 0) {
                                packet->jumptonode = to;
                            }
                            break;
                    }
                } else {
                    packet->jumpmode = 0;
                }
                object->push_priority |= 0x2000;
                return 1;
            }
            if ((capabilities & 0x40) != 0) {
                cnx = packet->pathinfo.cnx;
                index = cnx->ix[packet->pathinfo.dir == 0];
                from = &packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir]];
                to = &packet->pathinfo.path->nodes[index];
                packet->goalp = from->p;
                packet->goalr = 0.0f;
                if ((cnx->flags[packet->pathinfo.dir] & 0x200) == 0 &&
                    (packet->pathinfo.path->occupied[index / 8] & (1 << (index % 8))) != 0) {
                    if (TryToTeleportToNextNode(owner, to) != 0) {
                        return 0;
                    }
                    packet->jumpmode = 0;
                } else {
                    if (packet->jumpmode != 0 && TryToTeleportToNextNode(owner, to) != 0) {
                        return 0;
                    }
                    switch (packet->jumpmode) {
                        case 0:
                            if (owner->player.character_context != 0x12) {
                                break;
                            }
                            packet->jumpmode = 1;
                        case 1:
                            if (owner->player.character_context == 0x12 &&
                                !(owner->collision_min.y > WORLD->tubes[(unsigned char)owner->player.unknown_68f].top &&
                                  owner->velocity.y > 0.0f)) {
                                break;
                            }
                            packet->jumpmode = 2;
                        case 2:
                            packet->jumptonode = to;
                            packet->jumpmode = 0;
                            packet->goalp = to->p;
                            packet->goalr = 0.0f;
                            break;
                    }
                }
                object->push_priority |= 0x2000;
                return 1;
            }
            if ((capabilities & 0x1000) != 0) {
                cnx = packet->pathinfo.cnx;
                to = &packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir == 0]];
                if ((cnx->flags[packet->pathinfo.dir] & 0x800) != 0) {
                    packet->goalp = packet->pathinfo.path->nodes[cnx->ix[packet->pathinfo.dir]].p;
                    packet->stuck_dont_jump_now = 1;
                    packet->goalr = 0.0f;
                    object->push_priority |= 0x2000;
                    return 1;
                }
                if (TryToTeleportToNextNode(owner, to) != 0) {
                    return 0;
                }
                StartBigJump(owner, &to->p, 0, 0.5f, 1.0f, 0);
                owner->ai_packet.jumptonode = to;
                owner->helper_type = 2;
                owner->helper_wait = 0;
                owner->special_move_timer = 0.0f;
                return 0;
            }
            if ((capabilities & 0x8000) != 0 && (owner->character_data->game_character->flags & CHARACTER_GAME_CAN_TAKE_OVER) != 0) {
                other = owner->player.takeover_source;
                if (other != NULL) {
                    to = &packet->pathinfo.path->nodes[packet->pathinfo.cnx->ix[packet->pathinfo.dir == 0]];
                    ReleaseTakeOver(other);
                    StartBigJump(other, &to->p, 0, 0.5f, 1.0f, 0);
                    other->ai_packet.jumptonode = to;
                    other->helper_type = 2;
                    other->helper_wait = 0;
                    other->special_move_timer = 0.0f;
                }
                return 1;
            }
        }
    }
    if (packet->can_teleport && !owner->tag_disabled && drop_back_in_timer > 0.0f &&
        (packet->pathinfo.cnx->flags[packet->pathinfo.dir] & 0xd8000000) == 0) {
        if (TryToTeleportToNextNode(owner, &packet->pathinfo.path->nodes[packet->pathinfo.cnx->ix[packet->pathinfo.dir == 0]]) != 0) {
            return 0;
        }
    }
    return 0;
}

void AIPathCnxControlSysReset(AIPATHCNXCONTROLSYS *system) {
    int index;
    if (system == NULL) {
        return;
    }
    memset(&system->free_controllers, 0, sizeof(AIPATHCNXCONTROLLER));
    memset(&system->used_controllers, 0, sizeof(AIPATHCNXCONTROLLER));
    memset(system->controllers, 0, system->ncontrollers * sizeof(AIPATHCNXCONTROLLER));
    for (index = 0; index < system->ncontrollers; ++index) {
        NuListAppend(&system->free_controllers, &system->controllers[index].lnk);
    }
}

AIPATHCNXCONTROLLER *AIPathCnxControllerCreate(AIPATHCNXCONTROLSYS *sys, AISYS *aisys, AIPATH *path, char *from, char *to, char *object,
                                               char *cutscene, char *buildit, int fakeanimid) {
    NUHSPECIAL special;
    AIPATHCNXCONTROLLER *controller = NULL;
    struct instNUGCUTSCENE_s *cut = NULL;
    struct GIZBUILDIT *build = NULL;
    AIPATHCNX *cnx;
    int dir;
    if (sys != NULL && from != NULL && to != NULL && (object != NULL || cutscene != NULL || buildit != NULL || fakeanimid >= 0)) {
        cnx = AIPAthFindPathCnx(aisys, path, from, to, &dir);
        if (cnx != NULL) {
            if (cutscene != NULL) {
                cut = FindCutSceneInst(WORLD, cutscene);
            } else if (buildit != NULL) {
                build = BuildIt_Find(WORLD, buildit);
            } else if (fakeanimid >= 0) {
                if (fakeanimid >= 1) {
                    fakeanimid = -1;
                }
            } else {
                NuSpecialFind(aisys->scene, &special, object, 1);
            }
            if (cut != NULL || build != NULL || NuSpecialExistsFn(&special) != 0 || fakeanimid >= 0) {
                controller = (AIPATHCNXCONTROLLER *)NuListGetHead(&sys->free_controllers);
                if (controller != NULL) {
                    NuListRemove(&sys->free_controllers, &controller->lnk);
                    NuListAppend(&sys->used_controllers, &controller->lnk);
                    controller->cnx = cnx;
                    controller->dir = dir;
                    controller->cutscene = cut;
                    controller->buildit = build;
                    controller->fakeanimid = fakeanimid;
                    if (NuSpecialExistsFn(&special) != 0) {
                        controller->hspecial = special;
                    }
                }
            }
        }
    }
    return controller;
}

void AIPathCnxControllerSetOnRange(AIPATHCNXCONTROLLER *controller, int start, int end) {
    int last;
    int frame;
    NUINSTANIM *animation;
    if (controller == NULL) {
        return;
    }
    last = 1;
    if (controller->fakeanimid >= 0) {
        last = (int)fakeanimendframe[controller->fakeanimid];
        if (last > 1024) {
            last = 1024;
        }
    } else if (controller->cutscene != NULL) {
        last = (int)controller->cutscene->cutscene->nframes;
        if (last > 1024) {
            last = 1024;
        }
    } else if (controller->buildit != NULL) {
        return;
    } else {
        animation = NuSpecialGetInstAnim(&controller->hspecial);
        if (animation != NULL && controller->hspecial.scene->instanimdata[animation->anim_ix] != NULL) {
            last = (int)NuAnimEndFrameOld(controller->hspecial.scene->instanimdata[animation->anim_ix]);
            if (last > 1024) {
                last = 1024;
            }
        }
    }
    if (start == -1) {
        start = last;
    } else if (start == -2) {
        start = last - 1;
    }
    if (end == -1) {
        end = last;
    } else if (end == -2) {
        end = last - 1;
    }
    if (start < 1) {
        start = 1;
    }
    if (end > last) {
        end = last;
    }
    end--;
    for (frame = start - 1; frame <= end; ++frame) {
        controller->bitfield[frame / 32] |= 1u << (frame % 32);
    }
}

void AIPathCnxControlSysUpdate(AIPATHCNXCONTROLSYS *system) {
    AIPATHCNXCONTROLLER *controller;
    NUINSTANIM *animation;
    int end;
    int frame;
    int active;
    if (system == NULL) {
        return;
    }
    controller = (AIPATHCNXCONTROLLER *)NuListGetHead(&system->used_controllers);
    while (controller != NULL) {
        if (controller->fakeanimid >= 0) {
            end = (int)fakeanimendframe[controller->fakeanimid];
            if (end > 1024) {
                end = 1024;
            }
            frame = (int)fakeanimframe[controller->fakeanimid];
            if (frame < 1) {
                frame = 1;
            } else if (frame > end) {
                frame = end;
            }
            --frame;
            active = controller->bitfield[frame / 32] & (1 << (frame % 32));
        } else if (controller->cutscene != NULL) {
            end = (int)controller->cutscene->cutscene->nframes;
            if (end > 1024) {
                end = 1024;
            }
            frame = (int)controller->cutscene->cframe;
            if (frame < 1) {
                frame = 1;
            } else if (frame > end) {
                frame = end;
            }
            --frame;
            active = controller->bitfield[frame / 32] & (1 << (frame % 32));
        } else if (controller->buildit != NULL) {
            active = 1;
            if (((struct GIZBUILDIT *)controller->buildit)->complete == 0) {
                active = 0;
            }
        } else if (controller->checkvisible && NuSpecialGetVisibilityFn(&controller->hspecial) == 0) {
            active = 0;
        } else {
            animation = NuSpecialGetInstAnim(&controller->hspecial);
            if (animation != NULL && controller->hspecial.scene->instanimdata[animation->anim_ix] != NULL) {
                end = (int)NuAnimEndFrameOld(controller->hspecial.scene->instanimdata[animation->anim_ix]);
                if (end > 1024) {
                    end = 1024;
                }
                frame = (int)animation->ltime;
                if (frame < 1) {
                    frame = 1;
                } else if (frame > end) {
                    frame = end;
                }
            } else {
                frame = 1;
            }
            --frame;
            active = controller->bitfield[frame / 32] & (1 << (frame % 32));
        }
        if (active != 0) {
            controller->cnx->open = controller->on_open;
            controller->cnx->flags[controller->dir] &= ~controller->off_flags;
            controller->cnx->flags[controller->dir] |= controller->on_flags;
            if (controller->bothways) {
                controller->cnx->flags[!controller->dir] &= ~controller->off_flags;
                controller->cnx->flags[!controller->dir] |= controller->on_flags;
            }
        } else {
            controller->cnx->open = controller->off_open;
            controller->cnx->flags[controller->dir] &= ~controller->on_flags;
            controller->cnx->flags[controller->dir] |= controller->off_flags;
            if (controller->bothways) {
                controller->cnx->flags[!controller->dir] &= ~controller->on_flags;
                controller->cnx->flags[!controller->dir] |= controller->off_flags;
            }
        }
        controller = (AIPATHCNXCONTROLLER *)NuListGetNext(&system->used_controllers, &controller->lnk);
    }
}

AILOCATORGROUP *AILocatorGroupCreate(AILOCATORGROUPSYS *system) {
    if (system != NULL && system->count < 10) {
        system->count++;
        return &system->groups[system->count - 1];
    }
    return NULL;
}

int AILocatorGroupAddLocator(AILOCATORGROUP *group, AILOCATOR *locator) {
    if (group != NULL && locator != NULL && group->count < 32) {
        group->locators[group->count] = locator;
        group->owners[group->count] = 0xff;
        group->count++;
        return 1;
    }
    return 0;
}

AILOCATORGROUP *AILocatorGroupSysFindGroup(AILOCATORGROUPSYS *system, char *name) {
    int i;
    if (system != NULL) {
        NuStrLen(name);
        for (i = 0; i < system->count; i++) {
            if (NuStrICmp(system->groups[i].name, name) == 0) {
                return &system->groups[i];
            }
        }
    }
    return NULL;
}

GAMEOBJECT *AddDynamicCreature(int model, NUVEC *position, int angle, char *script_name, AIPATHINFO *path_info, AIGROUP *group,
                               int set_on_surface, NUGSPLINE *spline, NUVEC *spline_offset, int spline_mode, int creature_set) {
    GAMEOBJECT *object;
    APIOBJECT *api;
    unsigned int flags;
    NUVEC point;
    NUVEC offset;
    u16 yaw;
    u16 pitch;
    AIROW *row;
    unsigned int column;
    if ((position == NULL && spline == NULL) || g_unk0066a380 != 0) {
        return NULL;
    }
    object = AddCreature(model, 0);
    if (object != NULL) {
        api = (APIOBJECT *)object;
        object->flags_1f8 |= 0x400;
        flags = apicharsys->char_data[model].model_flags;
        if ((flags & 0x200) != 0) {
            object->flags_1f8 |= APIOBJECT_SIDE_NEUTRAL;
        } else if ((flags & 4) != 0) {
            object->flags_1f8 |= 1;
        }
        object->flags_1044 |= 1;
        if ((apicharsys->char_data[model].model_flags & 0x1000) != 0) {
            object->flags_1044 |= 4;
        }
        api->viewdistance = apicharsys->char_data[model].game_character->viewdistance;
        api->heardistance = apicharsys->char_data[model].game_character->heardistance;
        api->maxviewheight = apicharsys->char_data[model].game_character->maxviewheight;
        api->minviewheight = apicharsys->char_data[model].game_character->minviewheight;
        object->ai_packet.antinode_timer = 0.0f;
        object->ai_packet.nearest_opponent = NULL;
        object->ai_packet.working_nearest_opponent = NULL;
        object->ai_packet.working_nearest_opponent_range = 1000000000.0f;
        object->ai_packet.opponent = NULL;
        object->ai_packet.working_opponent = NULL;
        object->ai_packet.working_opponent_rng = 1000000000.0f;
        object->ai_packet.knows_about = 0;
        object->seen_opponents = 0;
        object->alert_target = NULL;
        object->alert_timer = 0.0f;
        object->ai_packet.working_opponent_is_threat = 0;
        object->ai_packet.been_spotted = 0;
        object->unknown_db0 = 0.0f;
        object->portal_flags &= ~0x101;
        InitPlayerAI(object);
        if (spline != NULL) {
            InitSplinePosition(&object->movement_spline_position, spline, 0.0f, spline_mode);
            PointAlongSpline(object->movement_spline_position.spline, object->movement_spline_position.along, &point, &yaw, &pitch,
                             object->movement_spline_position.looping);
            object->movement_angle = object->facing_angle = object->movement_facing_angle = yaw;
            object->pitch_angle = (u16)-pitch;
            if (spline_offset != NULL) {
                object->movement_spline_offset = *spline_offset;
                if (object->movement_spline_offset.x != 0.0f || object->movement_spline_offset.y != 0.0f ||
                    object->movement_spline_offset.z != 0.0f) {
                    NuVecRotateX(&offset, &object->movement_spline_offset, object->pitch_angle);
                    NuVecRotateY(&offset, &offset, object->movement_angle);
                    NuVecAdd(&point, &point, &offset);
                }
            }
            object->position = point;
        } else {
            object->position = *position;
            object->movement_facing_angle = object->facing_angle = object->movement_angle = (u16)angle;
            if (group != NULL) {
                AddToAIGroup(group, api);
                offset.x = ((object->ai_packet.column + 1) / 2) * group->xspacing;
                if ((object->ai_packet.column & 1) != 0) {
                    offset.x = -offset.x;
                }
                offset.y = 0.0f;
                offset.z = -group->zspacing * object->ai_packet.row;
                NuVecRotateY(&offset, &offset, angle);
                NuVecAdd(&object->position, &object->position, &offset);
            }
        }
        ResetPlayerMoves(object);
        object->initial_position = object->position;
        object->collision_position = object->position;
        plr_lastpos = object->collision_position;
        object->start_position = object->collision_position;
        object->velocity = v000;
        GetTopBot(object);
        GameObjectDimensions(object);
        ResetRumble(&object->player.pad->rumble);
        ResetLights(&object->position, &object->lighting_packet);
        object->sock_position.sock_index = -1;
        object->sock_position.segment = -1;
        if (WORLD->sock_sys != NULL) {
            if (Door_NextSock != -1 && WORLD->sock_sys->socks[Door_NextSock].valid != 0) {
                complexsockposition_forcesock = Door_NextSock;
            }
            ComplexSockPosition(WORLD->sock_sys, &object->position, object->sock_position.sock_index, object->sock_position.segment,
                                &object->sock_position);
            ComplexSockAngles(&object->player.sock_angles);
        }
        NuVecRotateYValZ(&object->facing_direction, 1.0f, object->movement_angle);
        object->model_draw_result = 1;
        object->use_model_origin = 0;
        object->origin_joint_ready = 0;
        object->flags_ef0 &= ~0x8000;
        if (spline == NULL) {
            InitPlayerShadow(object);
            if (set_on_surface != 0) {
                SetPlayerOnSurface(object, 0);
            }
        }
        PortalCreature(object, 1, 1, -1);
        if (reset_restart != 0) {
            object->current_hp = object->max_hitpoints = object->character_data->game_character->hitpoints;
            object->player.shield_hitpoints = object->character_data->game_character->shield_hitpoints;
            object->player.saved_hitpoints = 4;
        }
        object->flags_1fc_word &= ~4;
        object->collision_scale = 1.0f;
        object->dead = 0;
        object->player.character_context = CHARACTER_CONTEXT_NONE;
        object->effect_flags = 0;
        object->flags_1f8 |= 0x100;
        object->flags_1f8 ^= 0x100;
        memset(&object->ai_packet.pathinfo, 0, sizeof(object->ai_packet.pathinfo));
        object->ai_packet.insidenodeix = -1;
        object->ai_packet.current_route = 0xff;
        object->ai_packet.next_route = 0;
        if (spline == NULL) {
            if (path_info != NULL) {
                AISysCharacterSetPath(&object->ai_packet, path_info->path);
                AISysCharacterSetPathCnx(&object->ai_packet, &object->position, path_info->cnx, path_info->dir);
            }
            if (object->ai_packet.pathinfo.cnx == NULL) {
                AISysGetCharacterPathPos(WORLD->ai_sys, api, &object->ai_packet, 0xff, (signed char)object->ground_flags);
            }
        }
        AIScriptProcessorInit(WORLD->ai_sys, &object->ai_packet, &object->ai_packet.processor, NULL, script_name, NULL, 1, NULL, NULL);
        object->previous_floor_height = 2000000.0f;
        if (object->ai_packet.group != NULL) {
            object->ai_packet.group->alive |= (unsigned int)((u64)1 << object->ai_packet.groupix);
            row = &object->ai_packet.group->rows[object->ai_packet.row];
            column = object->ai_packet.groupix - object->ai_packet.row * object->ai_packet.group->nacross;
            row->alive |= (unsigned char)((u64)1 << column);
            if (object->ai_packet.column == 0) {
                row->p = object->position;
                row->pathinfo = object->ai_packet.pathinfo;
                row->roty = object->movement_angle;
                row->turning = 0;
                row->nextcnx = NULL;
            }
        }
        ResetCode(object);
        GameObjectOrigin(object);
        object->ai_update_position = object->last_safe_position = object->position;
        if (creature_set > 0 && creature_set <= 16) {
            object->creature_set = (unsigned char)creature_set;
            ++aicreature_sets_alive[creature_set - 1];
        }
    }
    return object;
}

void GameAISysReset(AISYS *system) {
    int i;
    char script_name[32];
    if (system != NULL) {
        AISysSetLevelPath(system, NULL);
        WORLD->script_processor_count = 0;
        for (i = 0; i < 8; ++i) {
            if (i != 0) {
                sprintf(script_name, "Level%d", i);
            } else {
                sprintf(script_name, "Level");
            }
            if (AIScriptFind(WORLD->ai_sys, script_name, 0, 1, 0) != NULL) {
                AIScriptProcessorInit(system, NULL, &WORLD->script_processors[WORLD->script_processor_count++], NULL, script_name, NULL, 0,
                                      NULL, NULL);
            }
        }
        AIPathCnxControlSysReset(WORLD->ai_path_cnx_control_sys);
        AILocatorGroupSysReset(WORLD->locator_groups);
        InitAICreatures(system);
        ResetAICreatures(system);
        AITriggerSetSysReset(WORLD->ai_trigger_set);
        AITriggerSysAutoSetUp(WORLD, WORLD->ai_trigger_set);
    }
}

void GameAISysStartFrame(AISYS *system) {
    int path_index;
    int connection_index;
    int script_index;
    AIPATH *path;
    AIPATHCNX *connection;
    AIPATHNODE *node;
    if (system == NULL) {
        return;
    }
    if (system->aipathsys != NULL) {
        for (path_index = 0; path_index < system->aipathsys->npaths; ++path_index) {
            memset(system->aipathsys->paths[path_index]->updatedpos, 0, sizeof(system->aipathsys->paths[path_index]->updatedpos));
            NuMemMove(system->aipathsys->paths[path_index]->occupied, system->aipathsys->paths[path_index]->current_occupied, 0x20);
            memset(system->aipathsys->paths[path_index]->current_occupied, 0,
                   sizeof(system->aipathsys->paths[path_index]->current_occupied));
        }
        for (path_index = 0; path_index < system->aipathsys->npaths; ++path_index) {
            for (connection_index = 0; connection_index < system->aipathsys->paths[path_index]->ncnxs; ++connection_index) {
                path = system->aipathsys->paths[path_index];
                connection = &path->cnxs[connection_index];
                node = &system->aipathsys->paths[path_index]->nodes[connection->ix[0]];
                if (node->on_platform != 0) {
                    AIPathNodeUpdatePos(system, system->aipathsys->paths[path_index], node);
                }
                path = system->aipathsys->paths[path_index];
                node = &path->nodes[connection->ix[1]];
                if (node->on_platform != 0) {
                    AIPathNodeUpdatePos(system, path, node);
                }
            }
        }
    }
    if (system->nextareacheck < system->nareas) {
        CheckAIArea(&system->areas[system->nextareacheck]);
        ++system->nextareacheck;
        if (system->nextareacheck >= system->nareas) {
            system->nextareacheck = 0;
        }
    }
    for (script_index = 0; script_index < WORLD->script_processor_count; ++script_index) {
        AIScriptProcess(system, NULL, NULL, &WORLD->script_processors[script_index], FRAMETIME);
    }
}

void GameAISysInit(void) {
    RegisterAIScriptActions(lego_aiactiondefs);
    RegisterAIScriptConditions(lego_aiconditiondefs);
    InitFn_LevelCharacterTypeID(LevelCharacterTypeID);
    InitFn_LevelCharacterName(LevelCharacterName);
    InitFn_LevelCharacterGlobalID(LevelCharacterGlobalID);
    InitFn_GlobalCharacterTypeID(GlobalCharacterTypeID);
    InitFn_GlobalCharacterName(GlobalCharacterName);
    InitFn_GlobalCharacterRender(GlobalCharacterRender);
    InitFn_GlobalCharacterHGobj(GlobalCharacterHGobj);
    InitFn_ClearAICreatures(ClearAICreatures);
    InitFn_GetCharacterGoalSpeedFn(GetCharacterGoalSpeed);
    InitFn_GetViewRange(GetViewRange);
    InitFn_GetHearDistance(GetHearDistance);
    InitFn_GlobalGetMaxViewHeight(GetMaxViewHeight);
    InitFn_GlobalGetMinViewHeight(GetMinViewHeight);
    InitFn_GameAILoad(GameAILoad);
    InitFn_PreparingForSpecialMove(PreparingForSpecialMove);
    InitFn_MidSpecialMove(MidSpecialMove);
    InitFn_AIActionParseSpeed(GameAIActionParseSpeed);
    InitFn_AIRespawnOnPath(AIRespawnOnPath);
    InitFn_AIBigJumpToDestination(AIBigJumpToDestination);
    InitFn_FindAlternativeSpecialObjectFn(GameFindAlternativeSpecialObject);
    InitFn_GetNamedAPIObject(GetNamedAPIObject);
    default_path_heighttol = 0.2f;
    default_activate_difficulty = 1;
    default_min_n_respawns = 0;
    default_max_n_respawns = 0;
    default_min_t_respawn = 0.0f;
    default_max_t_respawn = 0.0f;
    SetScriptErrorLevel(1);
}

AIPATHCNXCONTROLSYS *AIPathCnxControlSysCreate(VARIPTR *buffer, VARIPTR *buffer_end, int count) {
    AIPATHCNXCONTROLSYS *sys = (AIPATHCNXCONTROLSYS *)AISysBufferAlloc(buffer, buffer_end, sizeof(AIPATHCNXCONTROLSYS));
    if (sys != NULL) {
        memset(sys, 0, sizeof(AIPATHCNXCONTROLSYS));
        sys->controllers = (AIPATHCNXCONTROLLER *)AISysBufferAlloc(buffer, buffer_end, count * sizeof(AIPATHCNXCONTROLLER));
        if (sys->controllers != NULL) {
            sys->ncontrollers = count;
            AIPathCnxControlSysReset(sys);
        }
    }
    return sys;
}

AILOCATORGROUPSYS *AILocatorGroupSysCreate(VARIPTR *buffer, VARIPTR *buffer_end) {
    AILOCATORGROUPSYS *sys = (AILOCATORGROUPSYS *)AISysBufferAlloc(buffer, buffer_end, sizeof(AILOCATORGROUPSYS));
    if (sys != NULL) {
        memset(sys, 0, sizeof(AILOCATORGROUPSYS));
    }
    return sys;
}
