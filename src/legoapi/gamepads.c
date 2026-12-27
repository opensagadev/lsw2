// from saga-pc src/legoapi/gamepads.cpp
#include "legoapi/gamepads.h"

#include "legoapi/timing.h"
#include "nu2api/nucore/nutypes.h"

void UpdateRumble(struct RUMBLE_PACKET_RESOURCE *packet) {
    if (packet->duration > 0.0f) {
        packet->duration -= FRAMETIME;
    }
    if (packet->amount > 0.0f) {
        packet->amount -= FRAMETIME;
    }
    if (packet->active > 0) {
        --packet->active;
    }
}

void NuSound3AddRumble(void *pad, float strength, int duration, float priority, float buzz);

void NewBuzz(void *pad, float duration, int ignored) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, duration, 0, 0.0f, 0.0f);
    }
}

extern float DEFAULTFPS;

void NewBuzzFrames(void *pad, int frames, int ignored) {
    if (pad != NULL) {
        NuSound3AddRumble(pad, (float)frames / DEFAULTFPS, 0, 0.0f, 0.0f);
    }
}
