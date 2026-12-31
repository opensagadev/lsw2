// from saga-pc src/legogame/torpedo.cpp
extern "C" {
#include <string.h>
#include "gameapi/gamelib/apiobject.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/bolts.h"
#include "legogame/game.h"
#include "legoapi/cheats.h"
#include "legoapi/gamemessages.h"
#include "legoapi/gamepads.h"
#include "legoapi/gizforce.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/obstacles.h"
#include "legoapi/utilities.h"
#include "legoapi/world.h"
#include "legogame/torpedo.h"
#include "nu2api/gamelib/debris.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/numath/numtx.h"
#include "nu2api/numath/nutrig.h"
#include "nu2api/numath/nuvec.h"
#include "nu2api/numath/nuvu0.h"

    extern float g_unk0064e53c;
    extern float TorpedoGrabRange2;
    void ForceGlowCentreAndRadius(void *glow, GAMEOBJECT *object, NUVEC *position, float *radius);
    extern float FRAMETIME;
    void FUN_004baef0(int a, int b, int count, NUVEC *position, NUVEC *direction, float speed, int c, float scale, float lifetime, int d,
                      int e, int f);
}
#include "nu2api/numath/vumtx.h"

TORPEDOPACKET TorpedoPackets[TORPEDO_PACKET_COUNT];

extern "C" {
    float g_unk0064f754 = 5.0f;
}

extern "C" {

    void InitTorpedoPackets(void) {
        memset(TorpedoPackets, 0, sizeof(TorpedoPackets));
    }

    TORPEDOPACKET *GetTorpedoPacket(void) {
        int i;

        for (i = 0; i < TORPEDO_PACKET_COUNT; ++i) {
            if ((TorpedoPackets[i].flags & TORPEDO_USED) == 0) {
                TorpedoPackets[i].flags |= TORPEDO_USED;
                return &TorpedoPackets[i];
            }
        }
        return NULL;
    }

    void FreeTorpedoPacket(TORPEDOPACKET *packet) {
        int i;

        if (packet == NULL) {
            return;
        }
        for (i = 0; i < TORPEDO_PACKET_COUNT; ++i) {
            if (packet == &TorpedoPackets[i] && (TorpedoPackets[i].flags & TORPEDO_USED) != 0) {
                memset(&TorpedoPackets[i], 0, sizeof(TORPEDOPACKET));
                return;
            }
        }
    }

    void DropTorpedoPickups(TORPEDOPACKET *packet, int count) {
        int i;

        if (packet == NULL || count == 0) {
            return;
        }
        if (count > packet->count) {
            count = packet->count;
        } else if (count < 0) {
            return;
        }
        for (i = 1; i <= count; ++i) {
            FUN_004baef0(0, 0, 1, &packet->pickup_positions[packet->count - i], &v010, 5.0f, -1, 1.0f, 2000000.0f, 0, 1, 0);
        }
        packet->count -= count;
    }

    int getMaxTorpedos(GAMEOBJECT *object) {
        if (object != NULL &&
            (object->id == 0x22 || object->id == 0x91 || object->id == 0xcc || object->id == 0x97 || object->id == 0x90)) {
            return 5;
        }
        return 3;
    }

    void GetTorpedoMachinePos(TORPEDOMACHINE *machine, NUVEC *position) {
        if (machine->model != NULL && machine->model->count > 0) {
            *position = *NuSpecialGetDrawPos(machine->model->special);
        } else {
            position->x = machine->position.x;
            position->y = machine->position.y + 5.35f;
            position->z = machine->position.z;
        }
    }

    GIZMOBLOWUP *FindNearestTorpTarget(WORLDINFO *world, NUVEC *position, float distance) {
        BLOWNUP *best;
        BLOWNUP *blownup;
        GIZMOBLOWUP *blowup;
        NUVEC delta;
        float best_distance;
        float current;
        int i;

        if (world->unknown_7e8 != 0) {
            return NULL;
        }
        best_distance = distance;
        best = NULL;
        for (i = 0; i < world->blownup_count; ++i) {
            blownup = world->blownups[i];
            blowup = blownup->blowup;
            if ((blowup->state & 1) != 0 && (blowup->state & 2) != 0 && (blowup->flags & 0x101) == 0 &&
                (blowup->type->flags & 0x4000) != 0) {
                current = NuVecDistSqr(&blowup->position, position, &delta);
                if (current < distance && current < best_distance) {
                    best_distance = current;
                    best = blownup;
                }
            }
        }
        if (best != NULL) {
            return best->blowup;
        }
        return NULL;
    }

    void HomeNearestTorpTarget(BOLT *bolt, TORPEDOPACKET *packet) {
        BOLTTYPE *type;
        GIZMOBLOWUP *target;
        NUVEC delta;
        NUANGVEC angles;
        NUMTX matrix;
        float phase;
        float range;
        float height;
        float travel_time;
        float seek;
        u16 current_x;
        u16 current_y;
        u16 target_x;
        u16 target_y;

        type = GetBoltTypeByID(14, WORLD);
        if (bolt == NULL || packet == NULL || (packet->flags & TORPEDO_RICOCHET) != 0) {
            return;
        }
        range = (bolt->lifetime - bolt->time) * bolt->speed;
        if (packet->target != NULL) {
            target = packet->target;
        } else {
            target = FindNearestTorpTarget(WORLD, &bolt->position, range * range);
        }
        if (target != NULL) {
            NuVecSub(&delta, &target->position, &bolt->position);
            height = delta.y + 0.1f;
            delta.y = 0.0f;
            travel_time = NuVecMag(&delta) / bolt->speed + 0.05f;
            if (bolt->time == 0.0f) {
                bolt->velocity.x = 0.0f;
                bolt->velocity.y = 4.0f;
                bolt->velocity.z = bolt->speed;
            } else if ((packet->flags & TORPEDO_RICOCHETED) == 0) {
                FindAnglesXY(&bolt->velocity, &current_x, &current_y);
                bolt->velocity.x = 0.0f;
                bolt->velocity.y = 0.0f;
                bolt->velocity.z = bolt->speed;
                delta.y = height;
                NuVecNorm(&delta, &delta);
                FindAnglesXY(&delta, &target_x, &target_y);
                phase = bolt->time / type->lifetime;
                phase *= 16384.0f;
                seek = (NU_COS_LUT_F(phase + 32768.0f) + 1.0f) * 15.0f;
                target_x = SeekRot(current_x, target_x, seek);
                target_y = SeekRot(current_y, target_y, seek);
                NuMtxSetIdentity(&matrix);
                angles.x = target_x;
                angles.y = target_y;
                NuMtxSetRotationXYVU0(&matrix, &angles);
                NuVecMtxRotate(&bolt->velocity, &bolt->velocity, &matrix);
                NuVecNorm(&bolt->direction, &bolt->velocity);
                travel_time += bolt->time;
                if (travel_time > bolt->lifetime && (packet->flags & TORPEDO_RICOCHET) == 0) {
                    bolt->lifetime = travel_time;
                }
            }
            packet->target = target;
            packet->flags |= TORPEDO_HOMING;
        } else if (bolt->time == 0.0f) {
            bolt->velocity.x = 0.0f;
            bolt->velocity.y = 4.0f;
            bolt->velocity.z = bolt->speed;
        }
    }

    int Torpedo_InitRicochet(BOLT *bolt, TORPEDOPACKET *packet, NUVEC position) {
        if (bolt != NULL && packet != NULL && packet->target != NULL) {
            if (packet->ricochet_count > 4) {
                packet->flags |= TORPEDO_RICOCHETED;
            } else {
                packet->flags |= TORPEDO_RICOCHET;
                packet->ricochet_position = position;
                ++packet->ricochet_count;
                packet->ricochet_time = 0.0f;
                return 1;
            }
        }
        return 0;
    }

    void Torpedo_Ricochet(BOLT *bolt, TORPEDOPACKET *packet) {
        NUVEC axis;
        NUMTX matrix;
        int angle;

        if (bolt == NULL || packet == NULL) {
            return;
        }
        if ((packet->flags & TORPEDO_RICOCHET) != 0 && packet->ricochet_time == 0.0f) {
            NuVecCross(&axis, &packet->ricochet_position, &bolt->velocity);
            NuVecNorm(&axis, &axis);
            NuMtxSetIdentity(&matrix);
            angle = NuACos(APIObjectSafeDivide(NuVecDot(&packet->ricochet_position, &bolt->velocity),
                                               NuVecMag(&packet->ricochet_position) * NuVecMag(&bolt->velocity)));
            NuMtxSetRotationAxis(&matrix, 2 * (0x4000 - angle), &axis);
            NuVecMtxRotate(&bolt->velocity, &bolt->velocity, &matrix);
            NuVecScale(&bolt->velocity, &bolt->velocity, 0.8f);
            bolt->speed *= 0.8f;
            AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[69].effect, &bolt->position, 60, FRAMETIME, 0, 0, NULL);
            packet->ricochet_time += FRAMETIME;
            packet->flags |= TORPEDO_RICOCHETED;
        } else if ((packet->flags & TORPEDO_RICOCHET) != 0 && packet->ricochet_time < 0.2f) {
            packet->ricochet_time += FRAMETIME;
        } else if ((packet->flags & TORPEDO_RICOCHET) != 0) {
            packet->flags &= ~(TORPEDO_RICOCHET | TORPEDO_RICOCHETED);
            packet->ricochet_position = v000;
        }
    }

    void TorpedoHitTarget(BOLT *bolt) {
        TORPEDOPACKET *packet;
        GIZMOBLOWUP *target;
        NUVEC delta;

        if (bolt != NULL && bolt->owner != NULL && bolt->owner->player.torpedo != NULL) {
            packet = bolt->owner->player.torpedo;
            if (bolt->owner->player.torpedo->target != NULL) {
                NuVecSub(&delta, &packet->target->position, &bolt->position);
                if (NuVecMagSqr(&delta) < packet->target->radius * 2.0f) {
                    SmashForce(bolt->owner, (GIZFORCE *)packet->target, bolt, 5, -1, 0);
                }
            }
            packet->flags = TORPEDO_USED;
        }
    }

    void TorpedoCode(GAMEOBJECT *object, int fire, float fire_cooldown) {
        TORPEDOMACHINE *machine;
        BOLTTYPE *type;
        GAMEMESSAGE *message;
        GIZMOBLOWUP *target;
        NUVEC position;
        NUVEC delta;
        float distance;
        float range;
        float radius;
        float reach;
        u16 x_rotation;
        u16 y_rotation;
        int maximum;
        int i;

        if (object->player.torpedo == NULL) {
            return;
        }
        if (object->player.torpedo_fire_cooldown > 0.0f) {
            object->player.torpedo_fire_cooldown -= FRAMETIME;
        }
        if (FindBolt(14, NULL, object) != NULL) {
            object->player.torpedo->flags |= TORPEDO_FIRED;
        } else {
            object->player.torpedo->flags &= ~TORPEDO_FIRED;
        }
        if (fire != 0 && object->player.character_context == -1 && object->player.torpedo_fire_cooldown <= 0.0f && object->dead == 0 &&
            (object->player.torpedo->flags & TORPEDO_FIRED) == 0 && object->player.torpedo->pickup_timer >= 0.8f &&
            object->player.torpedo->count > 0 && (!object->player.torpedo->pickup_timer) < 0.8f) {
            PlaySfx("XWing_Torpedo", &object->collision_position);
            NewRumble(object->player.pad->bound_pad, 0.5f);
            NewBuzz(object->player.pad->bound_pad, 0.1f);
            object->player.flags_e20 |= 0x10;
            object->portal_flags |= 0x100;
            object->player.torpedo_fire_cooldown = fire_cooldown;
            object->player.torpedo->ricochet_count = 0;
        }
        maximum = object->id == 0x22 || object->id == 0x91 || object->id == 0xcc || object->id == 0x97 || object->id == 0x90 ? 5 : 3;
        while (object->player.torpedo->count > maximum) {
            AddVariableShotDebrisEffect(WORLD->game_debris_sys->entries[69].effect,
                                        &object->player.torpedo->pickup_positions[object->player.torpedo->count], 30, 0, 0);
            --object->player.torpedo->count;
        }
        if (object->player.torpedo->pickup_timer < 0.8f) {
            object->player.torpedo->pickup_timer += FRAMETIME;
        } else if (ExtrasCheats[23].on != 0 && object->player_controlled && object->player.torpedo_fire_cooldown <= 0.0f &&
                   object->dead == 0 && (object->player.torpedo->flags & TORPEDO_FIRED) == 0 && object->player.torpedo->count < maximum) {
            object->player.torpedo->pickup_positions[object->player.torpedo->count] = object->position;
            ++object->player.torpedo->count;
            object->player.torpedo->pickup_timer = 0.0f;
        } else {
            machine = Obstacle_FindTorpedoMachine(WORLD, &object->collision_position, &distance);
            if (machine != NULL && distance < TorpedoGrabRange2) {
                float amount = qrand();
                amount = amount / 65535.0f;
                NewRumble(object->player.pad->bound_pad, 0.4f * amount);
                if (object->player.torpedo->count < maximum) {
                    NewBuzz(object->player.pad->bound_pad, 0.1f);
                    GetTorpedoMachinePos(machine, &object->player.torpedo->pickup_positions[object->player.torpedo->count]);
                    ++object->player.torpedo->count;
                    machine->activation_time = 0.0f;
                    object->player.torpedo->pickup_timer = 0.0f;
                }
            }
        }
        for (i = 0; i < object->player.torpedo->count; ++i) {
            reach = NU_COS_LUT(object->player.torpedo->pickup_pitch[i]);
            radius = (i * object->bounds_radius) * 1.25f + object->bounds_radius * 1.5f;
            position.x = radius * (reach * NU_SIN_LUT(object->player.torpedo->pickup_yaw[i])) + object->collision_position.x;
            position.y = NU_SIN_LUT(object->player.torpedo->pickup_pitch[i]) * radius + object->collision_position.y;
            position.z = radius * (reach * NU_COS_LUT(object->player.torpedo->pickup_yaw[i])) + object->collision_position.z;
            if (object->player.torpedo->pickup_timer < 0.8f && i + 1 == object->player.torpedo->count) {
                NuVecSub(&delta, &position, &object->player.torpedo->pickup_positions[i]);
                distance = 1.0f - (NU_COS_LUT_F((object->player.torpedo->pickup_timer / 0.8f) * 32768.0f) + 1.0f) * 0.5f;
                NuVecScale(&delta, &delta, distance);
                NuVecAdd(&object->player.torpedo->pickup_positions[i], &object->player.torpedo->pickup_positions[i], &delta);
            } else {
                object->player.torpedo->pickup_positions[i] = position;
            }
            if (i != 0) {
                y_rotation = object->player.torpedo->pickup_yaw[i - 1];
                x_rotation = object->player.torpedo->pickup_pitch[i - 1];
            } else {
                y_rotation = NuAngAdd(object->movement_angle, 0x8000);
                x_rotation = -object->player.secondary_lean_angle;
            }
            object->player.torpedo->pickup_yaw[i] = SeekRot(object->player.torpedo->pickup_yaw[i], y_rotation, 5.0f);
            object->player.torpedo->pickup_pitch[i] = SeekRot(object->player.torpedo->pickup_pitch[i], x_rotation, 5.0f);
            if (i != 0) {
                NuVecSub(&delta, &object->player.torpedo->pickup_positions[i], &object->player.torpedo->pickup_positions[i - 1]);
                GetRotationAngles(&delta, &x_rotation, &y_rotation);
                AddVariableShotDebrisEffectTimed1(WORLD->game_debris_sys->entries[126].effect,
                                                  &object->player.torpedo->pickup_positions[i - 1], 90, FRAMETIME, x_rotation, y_rotation,
                                                  NULL);
            }
        }
        if (object->player.torpedo->count == 0) {
            return;
        }
        type = GetBoltTypeByID(14, WORLD);
        range = type->lifetime * type->speed;
        range *= range;
        if ((object->player.torpedo->flags & TORPEDO_FIRED) != 0 && object->player.torpedo->target != NULL) {
            target = object->player.torpedo->target;
        } else {
            target = FindNearestTorpTarget(WORLD, &object->position, range);
        }
        if (target != NULL) {
            if (target == object->player.torpedo->target) {
                object->player.glow_alpha += FRAMETIME;
                if (object->player.glow_alpha > 0.25f) {
                    object->player.glow_alpha = 0.25f;
                }
            } else if (object->player.glow_alpha > 0.0f && object->player.torpedo->target != NULL) {
                object->player.glow_alpha -= FRAMETIME * 2.0f;
                if (object->player.glow_alpha < 0.0f) {
                    object->player.glow_alpha = 0.0f;
                }
            } else {
                object->player.torpedo->target = target;
                object->player.glow_alpha = 0.0f;
            }
        } else if ((object->player.torpedo->flags & (TORPEDO_FIRED | TORPEDO_HOMING)) == 0) {
            if (object->player.glow_alpha > 0.0f) {
                object->player.glow_alpha -= FRAMETIME * 2.0f;
                if (object->player.glow_alpha < 0.0f) {
                    object->player.glow_alpha = 0.0f;
                }
            } else {
                object->player.torpedo->target = NULL;
            }
        }
        if (object->player_controlled && object->player.torpedo->target != NULL && object->player.glow_alpha > 0.0f) {
            NUVEC target_position;
            float target_radius;

            ForceGlowCentreAndRadius(object->player.torpedo->target, NULL, &target_position, &target_radius);
            message = AddGameMessage("X", &target_position, g_unk037007d0 * g_unk0064f754, NULL, 0.0f, 255, 0, 255, 0x10c7, 0.0f);
            if (message != NULL) {
                message->id = 8;
                message->alpha = (object->player.glow_alpha * 4.0f) * 128.0f;
            }
        }
    }

    void DrawTorpedos(GAMEOBJECT *object) {
        NUMTX matrix;
        NUVEC scale;
        int i;
        u16 pitch;
        float blend;
        float size;

        if (object->player.torpedo == NULL) {
            return;
        }
        for (i = 0; i < object->player.torpedo->count; ++i) {
            pitch = 0xc000 - object->player.torpedo->pickup_pitch[i];
            if (object->player.torpedo->pickup_timer < 0.8f && i == object->player.torpedo->count - 1) {
                pitch = RotDiff(0, pitch) * NU_SIN_LUT_F((object->player.torpedo->pickup_timer / 0.8f) * 16384.0f);
            }
            VuMtxSetIdentity(&matrix);
            NuMtxPreRotateX(&matrix, pitch);
            VuMtxRotateY(&matrix, object->player.torpedo->pickup_yaw[i]);
            NuMtxTranslate(&matrix, &object->player.torpedo->pickup_positions[i]);
            if (i + 1 == object->player.torpedo->count) {
                blend = 1.0f - (NU_COS_LUT_F((object->player.torpedo->pickup_timer / 0.8f) * 32768.0f) + 1.0f) * 0.5f;
            } else {
                blend = 1.0f;
            }
            size = (object->bounds_radius * 2.0f - g_unk0064e53c * 4.0f) * blend + g_unk0064e53c * 4.0f;
            scale.x = scale.y = scale.z = size;
            NuMtxPreScale(&matrix, &scale);
            if (WORLD->level_objects[0x35].active) {
                NuSpecialDrawAt(&WORLD->level_objects[0x35].special, &matrix);
            }
            if (WORLD->level_objects[0x36].active) {
                NuSpecialDrawAt(&WORLD->level_objects[0x36].special, &matrix);
            }
        }
    }
}
