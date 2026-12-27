// from saga-pc src/legogame/legoapi_status.cpp
extern "C" {
#include "legoapi/gamepads.h"
#include "legogame/game.h"
#include "legogame/status.h"
#include "nu2api/nucore/nupad.h"
}

extern "C" {

    void NewStatusRumbleBuzz(int player, float amount, float buzz, int priority) {
        int i;

        for (i = 0; i < 2; ++i) {
            if (StatusPacket.player_active[i] != 0 && (player == -1 || player == i)) {
                if (amount > 0.0f &&
                    (StatusPacket.rumble[i].amount <= 0.0f ||
                     amount > StatusPacket.rumble[i].intensity * (StatusPacket.rumble[i].amount / StatusPacket.rumble[i].decay_duration))) {
                    StatusPacket.rumble[i].intensity = amount;
                    StatusPacket.rumble[i].decay_duration = amount;
                    StatusPacket.rumble[i].amount = amount;
                }
                if (buzz > StatusPacket.rumble[i].duration) {
                    StatusPacket.rumble[i].duration = buzz;
                }
                if (priority > 0 && ++priority > StatusPacket.rumble[i].active) {
                    StatusPacket.rumble[i].active = priority;
                }
            }
        }
    }

    void StatusRumbleUpdate(void) {
        int motor;
        RUMBLE_PACKET_RESOURCE *rumble = StatusPacket.rumble;
        int i;

        for (i = 0; i < 2; ++i, ++rumble) {
            UpdateRumble(rumble);
            if ((&Game.options_save.rumble_1)[i] != 0 && StatusPacket.player_active[i] != 0) {
                if (rumble->amount > 0.0f) {
                    motor = ((rumble->amount * rumble->intensity) * 255.0f) / rumble->decay_duration;
                } else {
                    motor = 0;
                }
                NuPadSetMotors(GamePad[i].bound_pad, rumble->duration > 0.0f || rumble->active > 0, motor);
            } else {
                NuPadSetMotors(GamePad[i].bound_pad, 0, 0);
            }
        }
    }
}
