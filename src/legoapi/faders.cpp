// from saga-pc src/legoapi/faders.cpp
#include "legoapi/faders.h"

#include <string.h>

#include "legoapi/obstacles.h"

extern "C" {
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nustring.h"

    int ExtractConfigString(char *text, char *dest, int max, int spaces, int any, int slashes);
    int IntFromString(char *text, int *value);
    void CheckOverflow(WORLDINFO *world);
}

extern "C" int Faders_Configure(WORLDINFO *world, char *config) {
    char start_tag[0x20];
    char tag[0x40];
    char end_tag[0x20];
    char name[0x40];
    FADER *fader;
    char *body;
    char *next;
    char *end;
    int length;
    int value;
    char saved;

    if (config == NULL) {
        return 0;
    }
    world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3;
    fader = (FADER *)world->giz_buffer.intaddr;
    world->faders = fader;
    NuStrCpy(start_tag, "fader_start");
    NuStrCpy(end_tag, "fader_end");
    config = NuStrIStr(config, start_tag);
    while (config != NULL) {
        body = config + NuStrLen(start_tag);
        next = NuStrIStr(body, start_tag);
        end = NuStrIStr(body, end_tag);
        if (end != NULL && (next == NULL || next >= end)) {
            saved = *end;
            *end = 0;
            memset(&fader->special, 0, sizeof(fader->special));
            NuStrCpy(tag, "obj=\"");
            config = NuStrIStr(body, tag);
            if (config != NULL) {
                value = ExtractConfigString(config + NuStrLen(tag), name, 0x3f, 0, 0, 0);
                if (value > 0 && NuSpecialFind(world->current_gscn, &fader->special, name, 1)) {
                    fader->obstacle = NULL;
                    fader->anim_index = 0;
                    NuStrCpy(tag, "obstacle=\"");
                    body = NuStrIStr(body, tag);
                    if (body != NULL) {
                        length = NuStrLen(tag);
                        value = ExtractConfigString(body + length, name, 0x3f, 0, 0, 0);
                        if (value > 0) {
                            fader->obstacle = Obstacle_Find(world, name);
                            if (fader->obstacle != NULL) {
                                body += length + value + 1;
                                if (*body == ',') {
                                    body++;
                                    if (IntFromString(body, &value)) {
                                        value--;
                                        if (value >= 0 && value < fader->obstacle->anim_set->num_objects) {
                                            fader->anim_index = value;
                                        }
                                    }
                                }
                            }
                        }
                    }
                    world->fader_count++;
                    fader++;
                }
            }
            *end = saved;
            config = end + NuStrLen(end_tag);
        } else {
            config = body + NuStrLen(start_tag);
        }
        config = NuStrIStr(config, start_tag);
    }
    if (world->fader_count > 0) {
        world->giz_buffer.intaddr = ((unsigned int)fader + 3) & ~3;
    } else {
        world->faders = NULL;
    }
    CheckOverflow(world);
    return 1;
}

extern "C" void Faders_Reset(WORLDINFO *world) {
    int i;

    if (world->faders != NULL) {
        for (i = 0; i < world->fader_count; i++) {
            NuSpecialSetVisibility(&world->faders[i].special, 0);
        }
    }
}
