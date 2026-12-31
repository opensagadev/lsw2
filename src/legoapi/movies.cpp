// from saga-pc src/legoapi/movies.cpp
#include "legogame/game.h"

extern "C" {
#include "gameapi/gamelib/audio.h"
#include "nu2api/nucore/nustring.h"
#include "nu2api/nusound3/nusound.h"
}

#include "legoapi/gamepads.h"
#include "legoapi/screen.h"
#include "legoapi/timing.h"
#include "legoapi/world.h"
#include "nu2api/nufmv/nufmv.h"

extern "C" {
    extern int g_unk0066bed0; /* the console shows PAL pictures */
    extern float g_unk036f60b4;
    extern unsigned char PlayerActive[2];
    void ReadPads(void);
    int NuKeyboard_db(int key);
    void NudxInput_Clearflags_cdecl(void);
}

int movie_skipped;

extern "C" {
    /* the names of the movies */
    char *g_unk00643940[2] = {"demointro", "nvidia"};
}

/* Runs with each frame of a movie; a button or a key ends it. */
NUFMV_CMD cbPlayVideo(void) {
    int result;
    int pressed;

    result = 0;
    ReadPads();
    if (GameTimer.time_elapsed >= 0.2f) {
        pressed = 0;
        if (GamePad[0].buttons_pressed & 0x850) {
            pressed = 1;
            if (WORLD != NULL && WORLD->level_idx == 0xb1 && !GAMEDEMO) {
                PlayerActive[0] = 1;
            }
        } else if (GamePad[1].buttons_pressed & 0x850) {
            pressed = 1;
            if (WORLD != NULL && WORLD->level_idx == 0xb1 && !GAMEDEMO) {
                PlayerActive[1] = 1;
            }
        }
        NudxInput_Clearflags_cdecl();
        if (NuKeyboard_db(0x1c) || NuKeyboard_db(0x39) || NuKeyboard_db(1) || pressed) {
            result = 1;
            movie_skipped = 1;
        }
    }
    FRAMETIME = g_unk036f60b4;
    UpdateTimer(&GameTimer);
    return (NUFMV_CMD)result;
}

extern "C" void PlayFMV(int movie, VARIPTR *buffer, VARIPTR *buffer_end) {
    char path[256];
    float volume;

    movie_skipped = 0;
    NuStrCpy(path, "movies\\");
    if (g_unk0066bed0) {
        NuStrCat(path, "pal\\");
    } else {
        NuStrCat(path, "ntsc\\");
    }
    NuStrCat(path, g_unk00643940[movie]);
    NuStrCat(path, ".pss");
    if (!NOSOUND) {
        NuSoundKillAllAudio();
        NuSoundUpdate();
    }
    ResetTimer(&GameTimer, 0.0f);
    volume = Game.options_save.music_volume * 0.1f;
    if (buffer != NULL && buffer_end != NULL) {
        NuFmvPlayV(NUFMV_PLAYTOK_FILENAME, path, NUFMV_PLAYTOK_HASAUDIO, 4, GAMEDEMO ? 0 : 4, NUFMV_PLAYTOK_CALLBACK, cbPlayVideo,
                   NUFMV_PLAYTOK_DOUBLEBUFFER, 0, NUFMV_PLAYTOK_SETVOLUME, &volume, NUFMV_PLAYTOK_BUFFER, buffer, buffer_end->intaddr,
                   NUFMV_PLAYTOK_END);
    }
    FinishLoop(2);
}
