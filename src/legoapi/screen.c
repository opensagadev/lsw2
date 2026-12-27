// from saga-pc src/legoapi/screen.cpp

extern int GameFogSnap;
extern float GameFogDuration;
extern void *GameFogSet;
extern float GameFogTime;

void GameFog_Reset() {
    GameFogSnap = 1;
    GameFogDuration = 0.0f;
    GameFogSet = 0;
    GameFogTime = 0.0f;
}
