// from saga-pc src/legoapi/specialsfx.cpp
extern "C" {
#include <stdio.h>
#include <string.h>
#include "gameapi/edtools/edfile.h"
#include "gameapi/gamelib/audio.h"
#include "legoapi/gizmoblowups.h"
#include "legoapi/specialsfx.h"
#include "legoapi/world.h"
#include "nu2api/nu3d/nuanimv3.h"
#include "nu2api/nu3d/nuspecial.h"
#include "nu2api/nucore/nufile.h"
#include "nu2api/nucore/nustring.h"

    int GetAnimDirection(NUINSTANIM *animation);
}

extern "C" {

    int InitSpecialSfx(WORLDINFO *world) {
        if (world == NULL) {
            return 0;
        }
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 3) & ~3u;
        world->special_sfx = (SPECIAL_RESOURCE_ENTRY *)world->giz_buffer.intaddr;
        world->giz_buffer.intaddr += MAX_SPECIAL_SFX * sizeof(SPECIAL_RESOURCE_ENTRY);
        world->special_sfx_count = 0;
        memset(world->special_sfx, 0, MAX_SPECIAL_SFX * sizeof(SPECIAL_RESOURCE_ENTRY));
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + 15) & ~15u;
        world->special_sfx_events = (SPECIAL_RESOURCE_EVENT *)world->giz_buffer.intaddr;
        world->giz_buffer.intaddr = (world->giz_buffer.intaddr + MAX_SPECIAL_SFX * sizeof(SPECIAL_RESOURCE_EVENT) + 3) & ~3u;
        world->special_sfx_event_count = 0;
        memset(world->special_sfx_events, 0, MAX_SPECIAL_SFX * sizeof(SPECIAL_RESOURCE_EVENT));
        return 1;
    }

    void SetupBlowupSfx(WORLDINFO *world, SPECIAL_RESOURCE_ENTRY *entry) {
        int i;
        BLOWNUP **blownup = world->blownups;

        for (i = 0; i < world->blownup_count; i++, blownup++) {
            BLOWNUP *object = *blownup;
            if (object->blowup != NULL && NuStrCmp(NuSpecialGetName(&object->blowup->special), NuSpecialGetName(&entry->special)) == 0 &&
                entry->events != NULL) {
                object->sfx_id = entry->events->sfx_id;
            }
        }
    }

    int SpecialSfxLoad(char *path, WORLDINFO *world) {
        int version;
        int count;
        int i;
        int j;
        char name[64];
        int length;
        SPECIAL_RESOURCE_ENTRY *entry;
        SPECIAL_RESOURCE_EVENT *event;
        SPECIAL_RESOURCE_EVENT *previous;
        if (!world) {
            return 0;
        }
        EdFileSetMedia(1);
        if (!EdFileOpen(path, (NUFILEMODE)0)) {
            return 0;
        }
        version = EdFileReadInt();
        if (version > 2) {
            EdFileClose();
            return 0;
        }
        count = EdFileReadInt();
        if (count > 192) {
            count = 192;
        }
        EdFileReadInt();
        world->special_sfx_count = 0;
        for (i = 0; i < count; ++i) {
            entry = &world->special_sfx[i];
            length = EdFileReadShort();
            EdFileRead(name, length);
            name[length] = 0;
            NuSpecialFind(world->current_gscn, &entry->special, name, 1);
            entry->event_count = EdFileReadChar();
            if (version >= 2) {
                entry->type = EdFileReadChar();
            }
            ++world->special_sfx_count;
        }
        event = world->special_sfx_events;
        for (i = 0; i < count; ++i) {
            entry = &world->special_sfx[i];
            for (j = 0; j < entry->event_count; ++event, ++j) {
                length = EdFileReadShort();
                EdFileRead(name, length);
                name[length] = 0;
                event->sfx_id = GetSfxId(name);
                event->flags = EdFileReadChar();
                event->looping = IsSfxLooping(event->sfx_id);
                event->trigger_frame = EdFileReadFloat();
                event->previous_frame = EdFileReadFloat();
                ++world->special_sfx_event_count;
            }
        }
        event = world->special_sfx_events;
        for (i = 0; i < world->special_sfx_count; ++i) {
            entry = &world->special_sfx[i];
            entry->events = event;
            previous = event;
            if (event == world->special_sfx_events + world->special_sfx_event_count) {
                event = NULL;
            } else {
                ++event;
            }
            for (j = 0; j < entry->event_count - 1; ++j) {
                previous->next = event;
                previous = event;
                ++event;
            }
            if (previous) {
                previous->next = NULL;
            }
        }
        EdFileClose();
        return 1;
    }

    void UpdateSpecialSfx(WORLDINFO *world) {
        int i;
        int j;
        int direction;
        int play;
        SPECIAL_RESOURCE_ENTRY *entry;
        SPECIAL_RESOURCE_EVENT *event;
        NUINSTANIM *animation;
        NUVEC *position;
        float end_frame;
        float frame;
        unsigned char flags;
        for (i = 0; i < world->special_sfx_count; ++i) {
            entry = &world->special_sfx[i];
            event = entry->events;
            if (NuSpecialExistsFn(&entry->special) == 0 || NuSpecialGetVisibilityFn(&entry->special) == 0) {
                continue;
            }
            animation = NuSpecialGetInstAnim(&entry->special);
            if (animation == NULL) {
                continue;
            }
            end_frame = NuAnimEndFrameOld(entry->special.scene->instanimdata[animation->anim_ix]);
            frame = animation->ltime;
            if (!animation->playing && entry->animation_playing == 0) {
                for (j = 0; j < entry->event_count; ++j) {
                    if (event != NULL) {
                        event->unknown_flag = 0;
                        if ((event->flags & SPECIALSFX_EVENT_LOOPING) == 0 && frame < end_frame) {
                            event->previous_frame = 0.0f;
                        }
                    }
                    event = event->next;
                }
                entry->animation_playing = 0;
                continue;
            }
            position = NuSpecialGetDrawPos(&entry->special);
            direction = GetAnimDirection(animation);
            for (j = 0; j < entry->event_count; ++j) {
                if (event != NULL) {
                    play = 0;
                    flags = event->flags;
                    if ((flags & SPECIALSFX_EVENT_LOOPING) != 0) {
                        if ((direction == 0 && (flags & SPECIALSFX_EVENT_FORWARD) != 0) ||
                            (flags & SPECIALSFX_EVENT_FORWARD) != 0 && (flags & SPECIALSFX_EVENT_BACKWARD) != 0) {
                            if (frame >= event->trigger_frame && frame <= event->previous_frame) {
                                play = 1;
                            }
                        } else if (direction == 1 && (flags & SPECIALSFX_EVENT_BACKWARD) != 0 && frame <= event->trigger_frame &&
                                   frame >= event->previous_frame) {
                            play = 1;
                        }
                    } else if (((flags >> 2) & 1) != 0 && (flags & SPECIALSFX_EVENT_BACKWARD) != 0) {
                        if ((event->previous_frame < event->trigger_frame && frame >= event->trigger_frame) ||
                            (event->previous_frame > event->trigger_frame && frame <= event->trigger_frame)) {
                            play = 1;
                        }
                    } else if (((flags >> 2) & 1) != 0) {
                        if ((event->previous_frame < event->trigger_frame && frame >= event->trigger_frame) ||
                            (event->previous_frame == 0.0f && event->trigger_frame == 1.0f)) {
                            play = 1;
                        }
                    } else if ((flags & SPECIALSFX_EVENT_BACKWARD) != 0) {
                        if ((event->previous_frame > event->trigger_frame && frame <= event->trigger_frame) ||
                            (event->previous_frame == end_frame && event->trigger_frame == end_frame)) {
                            play = 1;
                        }
                    }
                    if (play != 0) {
                        PlaySfxById(event->sfx_id, position);
                    }
                    if ((event->flags & SPECIALSFX_EVENT_LOOPING) == 0) {
                        event->previous_frame = frame;
                    }
                }
                event = event->next;
            }
            entry->animation_playing = animation->playing;
        }
    }

    void LoadSpecialSfxFile(WORLDINFO *world) {
        char path[256];
        SPECIAL_RESOURCE_ENTRY *entry;
        int i;

        sprintf(path, "%s.sfx", world->config_file);
        if (NuFileExists(path) && SpecialSfxLoad(path, world)) {
            entry = world->special_sfx;
            for (i = 0; i < world->special_sfx_count; i++, entry++) {
                switch (entry->type) {
                    case 1:
                        SetupBlowupSfx(world, entry);
                        break;
                }
            }
        }
    }
}
