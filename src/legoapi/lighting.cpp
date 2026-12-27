// from saga-pc src/legoapi/lighting.cpp
extern "C" {
#include "legoapi/lighting.h"
#include "legoapi/world.h"
#include "legoapi/gameobject.h"
#include "legoapi/timing.h"
#include "legoapi/utilities.h"
#include "gameapi/rtl/rtl.h"
#include "nu2api/nu3d/nucamera.h"
#include "nu2api/nu3d/nurndr.h"
#include "nu2api/numath/nufloat.h"
#include "nu2api/numath/nutrig.h"
}

#include <stdio.h>

RTLDATA LevelLightingData = {0};
float Lighting_RedFlashGreen = 0.0f;
float Lighting_RedFlashBlue = 0.0f;
float Lighting_BlueFlickerRed = 0.0f;
float GhostLightMul = 1.0f;
float GhostLightTargetMul = 1.0f;
NUVEC PanelLightingColours[3] = {{1.0f, 0.5f, 0.5f}, {0.5f, 1.0f, 0.5f}, {0.5f, 0.5f, 1.0f}};
NUVEC PanelLightingDirections[3] = {{-1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, -1.0f}};
NUVEC PanelLightingAmbient = {1.0f, 1.0f, 1.0f};
float Lighting_RedFlashRed = 2.0f;
float Lighting_BlueFlickerGreen = 2.0f;
float Lighting_BlueFlickerBlue = 2.0f;

extern "C" void SetLights(NUVEC *colour0, NUVEC *direction0, NUVEC *colour1, NUVEC *direction1, NUVEC *colour2, NUVEC *direction2,
                          NUVEC *ambient) {
    NuRndrSetDirectionalLights(direction0, (NUCOLOUR3 *)colour0, direction1, (NUCOLOUR3 *)colour1, direction2, (NUCOLOUR3 *)colour2);
    NuRndrSetAmbientLight(ambient);
}

extern "C" void SetLights_RTLDATA(RTLDATA *data, float scale) {
    RTLDATA scaled;
    if (scale == 1.0f) {
        rtlSetLights(data);
        return;
    }
    scaled = *data;
    scaled.cols[0].r *= scale;
    scaled.cols[0].g *= scale;
    scaled.cols[0].b *= scale;
    scaled.cols[1].r *= scale;
    scaled.cols[1].g *= scale;
    scaled.cols[1].b *= scale;
    scaled.cols[2].r *= scale;
    scaled.cols[2].g *= scale;
    scaled.cols[2].b *= scale;
    scaled.amb.r *= scale;
    scaled.amb.g *= scale;
    scaled.amb.b *= scale;
    rtlSetLights(&scaled);
}

extern "C" void SetLevelLights(float scale) {
    float old_specular = rtlSpecularValue((RTLIDATA *)&LevelLightingData);
    NUVEC4 ambient;
    rtlResetEx(&LevelLightingData, 1);
    rtlApplySetScale(WORLD->rtl_set, &LevelLightingData, (NUVEC *)&global_camera.mtx._30, NULL, 0x10, 1.0f);
    if (rtlSpecularValue((RTLIDATA *)&LevelLightingData) == 0.0f) {
        rtlSetSpecularValue(&LevelLightingData, old_specular);
    }
    SetLights_RTLDATA(&LevelLightingData, scale);
    rtlSetSpecularLight(&LevelLightingData);
    ambient.x = LevelLightingData.amb.r;
    ambient.y = LevelLightingData.amb.g;
    ambient.z = LevelLightingData.amb.b;
    ambient.w = 128.0f;
    NuRndrSetAmbientLightSpecular(&ambient);
}

extern "C" void SetPanelLights(float intensity) {
    NUVEC colours[3];
    NUVEC ambient;
    NUVEC *selected_colours;
    NUVEC *selected_ambient;
    if (intensity != 1.0f) {
        colours[0].x = PanelLightingColours[0].x * intensity;
        colours[0].y = PanelLightingColours[0].y * intensity;
        colours[0].z = PanelLightingColours[0].z * intensity;
        colours[1].x = PanelLightingColours[1].x * intensity;
        colours[1].y = PanelLightingColours[1].y * intensity;
        colours[1].z = PanelLightingColours[1].z * intensity;
        colours[2].x = PanelLightingColours[2].x * intensity;
        colours[2].y = PanelLightingColours[2].y * intensity;
        colours[2].z = PanelLightingColours[2].z * intensity;
        ambient.x = PanelLightingAmbient.x * intensity;
        ambient.y = PanelLightingAmbient.y * intensity;
        ambient.z = PanelLightingAmbient.z * intensity;
        selected_colours = colours;
        selected_ambient = &ambient;
    } else {
        selected_colours = PanelLightingColours;
        selected_ambient = &PanelLightingAmbient;
    }
    NuRndrSetDirectionalLights(&PanelLightingDirections[0], (NUCOLOUR3 *)&selected_colours[0], &PanelLightingDirections[1],
                               (NUCOLOUR3 *)&selected_colours[1], &PanelLightingDirections[2], (NUCOLOUR3 *)&selected_colours[2]);
    NuRndrSetAmbientLight(selected_ambient);
}

/* The object's own lights: red after a hit, and flashing for a new player or a target. */
extern "C" void SetCreatureLights(APIOBJECT *object) {
    GAMEOBJECT *owner = (GAMEOBJECT *)object->objptr;
    NUVEC ambient;
    NUVEC intensity[3];
    NUVEC direction[3];
    float red;
    float green;
    float blue;
    if (owner->dead != 0) {
        SetLights((NUVEC *)&owner->lighting_packet.cols[0], &owner->lighting_packet.dirs[0], (NUVEC *)&owner->lighting_packet.cols[1],
                  &owner->lighting_packet.dirs[1], (NUVEC *)&owner->lighting_packet.cols[2], &owner->lighting_packet.dirs[2],
                  (NUVEC *)&owner->lighting_packet.amb);
        return;
    }
    red = green = blue = 1.0f;
    ambient = owner->lighting_state.ambient;
    intensity[0] = owner->lighting_state.intensity[0];
    direction[0] = owner->lighting_state.direction[0];
    intensity[1] = owner->lighting_state.intensity[1];
    direction[1] = owner->lighting_state.direction[1];
    intensity[2] = owner->lighting_state.intensity[2];
    direction[2] = owner->lighting_state.direction[2];
    if (owner->vehicle_hit_timer > 0.0f) {
        float flash = owner->vehicle_hit_timer / 0.4f;
        red = (Lighting_RedFlashRed - 1.0f) * flash + 1.0f;
        green = (Lighting_RedFlashGreen - 1.0f) * flash + 1.0f;
        blue = (Lighting_RedFlashBlue - 1.0f) * flash + 1.0f;
    } else if (owner->player_controlled && owner->player.hud_icon_timer > 0.0f &&
               (owner->player.hud_icon_timer >= 2.0f || NuFmod(owner->player.hud_icon_timer, 0.4f) >= 0.2f)) {
        if (owner->player_slot == 1) {
            red = 1.7f;
            green = 2.0f;
            blue = 1.4f;
        } else {
            red = 1.4f;
            green = 1.85f;
            blue = 2.0f;
        }
    } else if ((owner->character_data->game_character->flags & CHARACTER_GAME_GHOST) &&
               (!owner->player_controlled || owner->player.hud_icon_timer <= 0.0f)) {
        red = 1.4f;
        green = 1.85f;
        blue = 2.0f;
    } else if ((owner->player.character_context == 0x1d && owner->player.force_target != NULL &&
                (owner->player.force_target->player.flags_e20 & 0x200)) ||
               owner->player.character_context == 0x44) {
        float flicker = qrand() < 0x8000 ? 1.0f : 0.25f;
        red = Lighting_BlueFlickerRed * flicker;
        green = Lighting_BlueFlickerGreen * flicker;
        blue = Lighting_BlueFlickerBlue * flicker;
    } else if (owner->player.arrow_blend > 0.0f) {
        float cycle = NuFmod(GameTimer.time_elapsed_mod_seconds, 0.5f) * 2.0f;
        int angle = (int)(cycle * 65536.0f);
        red = green = blue = NuTrigTable[(angle >> 1) & 0x7fff] * owner->player.arrow_blend * 0.5f + 1.0f;
    } else if (owner->spawn_protection_timer > 0.0f && owner->player_index != -1) {
        float cycle = NuFmod(2.5f - owner->spawn_protection_timer, 0.5f) * 2.0f;
        u16 angle = (u16)(int)(cycle * 65536.0f);
        red = green = blue = NuTrigTable[angle >> 1] + 1.0f;
    }
    if (owner->player.surface_flag8_scale > 0.0f) {
        float scale = owner->player.surface_flag8_scale * -0.334f;
        scale += 1.0f;
        red *= scale;
        green *= scale;
        blue *= scale;
    }
    if (owner->character_data->game_character->flags & CHARACTER_GAME_GHOST) {
        red *= GhostLightMul;
        if (red > 2.0f) {
            red = 2.0f;
        }
        green *= GhostLightMul;
        if (green > 2.0f) {
            green = 2.0f;
        }
        blue *= GhostLightMul;
        if (blue > 2.0f) {
            blue = 2.0f;
        }
    }
    if (red != 1.0f) {
        ambient.x *= red;
        intensity[0].x *= red;
        intensity[1].x *= red;
        intensity[2].x *= red;
    }
    if (green != 1.0f) {
        ambient.y *= green;
        intensity[0].y *= green;
        intensity[1].y *= green;
        intensity[2].y *= green;
    }
    if (blue != 1.0f) {
        ambient.z *= blue;
        intensity[0].z *= blue;
        intensity[1].z *= blue;
        intensity[2].z *= blue;
    }
    SetLights(&intensity[0], &direction[0], &intensity[1], &direction[1], &intensity[2], &direction[2], &ambient);
}

extern "C" void ResetLights(NUVEC *position, RTLDATA *packet) {
    rtlResetEx(packet, 1);
    if (position != NULL) {
        rtlApplySetScale(WORLD->rtl_set, packet, position, NULL, -1, 1.0f);
    }
}

extern "C" void FindAndSetLights(NUVEC *position, float scale) {
    RTLDATA lights;
    rtlResetEx(&lights, 1);
    rtlDynamicMasterEnable(0);
    rtlApplySetScale(WORLD->rtl_set, &lights, position, NULL, -1, scale);
    rtlDynamicMasterEnable(1);
    rtlSetLights(&lights);
}

extern "C" void LoadLights(WORLDINFO *world) {
    char filename[256];
    sprintf(filename, "%s.rtl", world->config_file);
    world->rtl_set = (RTLSET *)rtlLoadSet(filename, &world->giz_buffer, world->buffer_end);
    LightEverythingInEditor(world);
    sprintf(filename, "%s.bur", world->config_file);
    world->burnset = edrtlBurnoutLoad(filename, &world->giz_buffer, world->buffer_end);
}

extern "C" char *rtlGetEnvPath(void) {
    return "";
}

extern "C" char *rtlGetEnvSceneName(void) {
    return WORLD->config_file;
}

extern "C" void *rtlGetEnvSet(void) {
    return WORLD->rtl_set;
}

extern "C" void InitGameObjSabreLights(void) {
    GAMEOBJECT *object;
    int i;
    for (i = 0; i < 64; ++i) {
        Obj[i].player.dynamic_light_id = -1;
    }
    object = Obj;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        if ((object->flags_1fc_word & 1) && (object->flags_1fc_word & 0x1000)) {
            object->player.dynamic_light_id = rtlDynamicAlloc();
            if (object->player.dynamic_light_id != -1) {
                rtlDynamicSetType(object->player.dynamic_light_id, RTL_POINT);
                rtlDynamicEnable(object->player.dynamic_light_id, 0);
            }
        }
    }
}

extern "C" void FreeGameObjSabreLights(void) {
    GAMEOBJECT *object = Obj;
    int i;
    for (i = 0; i < HIGHGAMEOBJECT; ++i, ++object) {
        if ((object->flags_1fc_word & 1) && (object->flags_1fc_word & 0x1000) && object->player.dynamic_light_id != -1) {
            rtlDynamicFree(object->player.dynamic_light_id);
            object->player.dynamic_light_id = -1;
        }
    }
}
