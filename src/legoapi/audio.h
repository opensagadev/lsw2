// from saga-pc src/legoapi/audio/audio.h
#ifndef LEGOAPI_AUDIO_H
#define LEGOAPI_AUDIO_H

#include "legoapi/world.h"
#include "nu2api/nusound3/nusound.h"

struct GameObject_s;
struct bolt_s;

/* A quiet track with its action track, and where that one can start. */
typedef struct ACTIONPAIR {
    i16 quiet_id;
    i16 action_id;
    int offset_count;
    float offsets[5];
} ACTIONPAIR;

/* A quiet track with the ambient sound that plays when the music is off. */
typedef struct AMBIENTPAIR {
    i16 quiet_id;
    i16 ambient_id;
} AMBIENTPAIR;

#ifdef __cplusplus
extern "C" {
#endif

    void ChatterSfx(struct GameObject_s *object, char *name, float wait);
    void LevChatterSfx(char *name, NUVEC *position);
    void ResetRepeatSfx(void);
    extern float ChatterWait;
    extern int LastChatterSfx;
    void PlayRepeatSfx(char *name, int sfx_id, float start_delay, char play_count, float repeat_delay, NUVEC *position);
    void UpdateRepeatSfx(void);
    void PlayJumpSfx(struct GameObject_s *object, int type);
    void PlayLandSfx(struct GameObject_s *object, int type);
    void PlayFootStepSfx(struct GameObject_s *object);
    void PlayDieSfx(struct GameObject_s *object);
    void PlayGruntSfx(struct GameObject_s *object);
    void PlayBoltHitSfx(struct bolt_s *bolt);
    void ResetLevelSfx(WORLDINFO *world);
    void AddLevelSfx(WORLDINFO *world, NUVEC *position, char *name, int sfx_id);
    void SetSpecialSfxBits(int *ids, int *count, WORLDINFO *world);
    void SetLevelSfxBits(WORLDINFO *world);
    void UpdateLevelSfx(void);
    int ActionFromQuiet(int quiet_index);
    int AmbientFromQuiet(int quiet_index);
    NUSOUND_FILENAME_INFO *ConfigureMusic(char *file, VARIPTR *buffer, VARIPTR *buffer_end);
    void PlayMusicPair(int quiet_index);
    void GamePlayMusic(int only_changes);
    void MusicClearAll(void);
    void SfxCheckMusicOnOff(void);
    void NewAreaMusicChanges(void);
    void EngineNoiseCode(struct GameObject_s *object);
    void SetSoundFadeDist(void);
    void ProcessMusicChanges(void);

#ifdef __cplusplus
}
#endif

#endif
